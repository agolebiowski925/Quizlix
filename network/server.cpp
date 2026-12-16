#include "server.h"

#include "networkmessage.h"
#include "phonegateway.h"
#include "qrcodegenerator.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkInterface>
#include <QNetworkAddressEntry>
#include <QHostAddress>
#include <QDateTime>
#include <QTimer>
#include <QUrlQuery>
#include <QUuid>
#include <algorithm>

namespace
{
constexpr qsizetype MaxTcpBufferSize = NetworkMessage::MaxMessageSize;

bool isHttpPrefix(const QByteArray& data)
{
    static const QList<QByteArray> methods = {
        QByteArrayLiteral("GET "), QByteArrayLiteral("POST ")
};

for (const QByteArray& method : methods) {
    if (data.startsWith(method) || method.startsWith(data)) {
        return true;
    }
}

return false;
}

QString normalizedNickname(const QString& input)
{
    return input.trimmed().left(20);
}
}

Server::Server(QObject *parent)
    : QObject(parent),
    tcpServer(new QTcpServer(this))
{
    connect(tcpServer, &QTcpServer::newConnection,
            this, &Server::handleNewConnection);

    phoneCleanupTimer = new QTimer(this);
    phoneCleanupTimer->setInterval(10000);

    connect(phoneCleanupTimer, &QTimer::timeout, this, [this]() {
        constexpr qint64 InactiveTimeoutMs = 180000;
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const QList<int> activePlayers = phonePlayers.values();

        for (int playerId : activePlayers) {
            if (now - phoneLastActivityMs.value(playerId, now) > InactiveTimeoutMs) {
                removePhonePeer(playerId);
            }
        }
    });

    phoneCleanupTimer->start();
}

Server::~Server()
{
    stopServer();
}

bool Server::startServer(quint16 port)
{
    if (tcpServer->isListening()) {
        return tcpServer->serverPort() == port;
    }

    acceptingConnections = true;

    if (phoneCleanupTimer && !phoneCleanupTimer->isActive()) {
        phoneCleanupTimer->start();
    }

    if (!tcpServer->listen(QHostAddress::AnyIPv4, port)) {
        emit connectionError(tcpServer->errorString());
        return false;
    }

    return true;
}

void Server::setAcceptingConnections(bool accepting)
{
    acceptingConnections = accepting;
}

void Server::stopServer()
{
    if (phoneCleanupTimer) {
        phoneCleanupTimer->stop();
    }

    if (tcpServer->isListening()) {
        tcpServer->close();
    }

    const QList<QTcpSocket*> sockets = buffers.keys();

    for (QTcpSocket* socket : sockets) {
        if (!socket) {
            continue;
        }

        socketToPlayer.remove(socket);
        buffers.remove(socket);
        classifiedSockets.remove(socket);
        httpSockets.remove(socket);
        socket->disconnect(this);
        socket->abort();
        socket->deleteLater();
    }

    socketToPlayer.clear();
    playerToSocket.clear();
    buffers.clear();
    classifiedSockets.clear();
    httpSockets.clear();

    const QList<int> activePhonePlayers = phonePlayers.values();

    for (int playerId : activePhonePlayers) {
        removePhonePeer(playerId);
    }

    players.clear();
    joinedPlayers.clear();
    receivedMessageIds.clear();
    acceptingConnections = true;
}

bool Server::isListening() const
{
    return tcpServer->isListening();
}

quint16 Server::serverPort() const
{
    return tcpServer->serverPort();
}

QString Server::localIPv4Address() const
{
    struct Candidate {
        int score = 0;
        QString address;
    };

    QList<Candidate> candidates;

    const auto interfaces = QNetworkInterface::allInterfaces();

    for (const QNetworkInterface& interface : interfaces) {
        const QNetworkInterface::InterfaceFlags flags = interface.flags();

        if (!(flags & QNetworkInterface::IsUp) ||
            !(flags & QNetworkInterface::IsRunning) ||
            (flags & QNetworkInterface::IsLoopBack)) {
            continue;
        }

        const QString name = interface.humanReadableName().toLower() + QLatin1Char(' ') +
                             interface.name().toLower();

        const QStringList virtualTokens = {
            QStringLiteral("virtual"), QStringLiteral("vmware"), QStringLiteral("virtualbox"),
            QStringLiteral("vbox"), QStringLiteral("docker"), QStringLiteral("bridge"),
            QStringLiteral("tunnel"), QStringLiteral("vpn"), QStringLiteral("hyper-v"),
            QStringLiteral("wsl"), QStringLiteral("tailscale"), QStringLiteral("zerotier"),
            QStringLiteral("vethernet"), QStringLiteral("host-only"), QStringLiteral("wireguard")
        };

        bool virtualInterface = false;

        for (const QString& token : virtualTokens) {
            if (name.contains(token)) {
                virtualInterface = true;
                break;
            }
        }

        if (virtualInterface) {
            continue;
        }

        int interfaceScore = 2;

        if (name.contains(QStringLiteral("wifi")) ||
            name.contains(QStringLiteral("wi-fi")) ||
            name.contains(QStringLiteral("wlan")) ||
            name.contains(QStringLiteral("wireless"))) {
            interfaceScore = 0;
        } else if (name.contains(QStringLiteral("ethernet")) ||
                   name.contains(QStringLiteral("eth"))) {
            interfaceScore = 1;
        }

        for (const QNetworkAddressEntry& entry : interface.addressEntries()) {
            const QHostAddress address = entry.ip();

            if (address.protocol() != QAbstractSocket::IPv4Protocol ||
                address.isLoopback() || address.isNull()) {
                continue;
            }

            const quint32 ipv4 = address.toIPv4Address();

            const bool privateAddress =
                (ipv4 >> 24) == 10 ||
                (ipv4 >> 20) == 0xAC1 ||
                (ipv4 >> 16) == 0xC0A8;

            const QString text = address.toString();

            if (text.startsWith(QStringLiteral("169.254."))) {
                continue;
            }

            candidates.append({interfaceScore + (privateAddress ? 0 : 10), text});
        }
    }

    if (candidates.isEmpty()) {
        return {};
    }

    std::stable_sort(candidates.begin(), candidates.end(),
                     [](const Candidate& a, const Candidate& b) {
                         return a.score < b.score;
                     });

    return candidates.first().address;
}

QString Server::phoneJoinUrl() const
{
    if (!tcpServer->isListening()) {
        return {};
    }

    const QString address = localIPv4Address();

    if (address.isEmpty()) {
        return {};
    }

    return QStringLiteral("http://%1:%2/").arg(address).arg(tcpServer->serverPort());
}

QByteArray Server::phoneQrPng() const
{
    const QString url = phoneJoinUrl();
    return url.isEmpty() ? QByteArray() : QrCodeGenerator::toPng(url);
}

QByteArray Server::phoneQrSvg() const
{
    const QString url = phoneJoinUrl();
    return url.isEmpty() ? QByteArray() : QrCodeGenerator::toSvg(url);
}

void Server::handleNewConnection()
{
    while (tcpServer->hasPendingConnections()) {
        QTcpSocket* socket = tcpServer->nextPendingConnection();

        if (!socket) {
            continue;
        }

        if (buffers.size() >= 64) {
            socket->disconnectFromHost();
            socket->deleteLater();
            continue;
        }

        socket->setReadBufferSize(static_cast<qint64>(
            MaxTcpBufferSize + PhoneGateway::MaxHeaderSize + 4));

        socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
        buffers.insert(socket, QByteArray());

        connect(socket, &QTcpSocket::readyRead, this,
                [this, socket]() {
                    handleReadyRead(socket);
                });

        connect(socket, &QTcpSocket::disconnected, this,
                [this, socket]() {
                    handleDisconnect(socket);
                });

        connect(socket, &QTcpSocket::errorOccurred, this,
                [this, socket](QAbstractSocket::SocketError) {
                    if (socket && socket->state() != QAbstractSocket::ConnectedState) {
                        emit connectionError(socket->errorString());
                    }
                });

        // dane mogły przyjść razem z połączeniem
        if (socket->bytesAvailable() > 0) {
            handleReadyRead(socket);
        }
    }
}

int Server::registerTcpPeer(QTcpSocket *socket)
{
    if (socketToPlayer.contains(socket)) {
        return socketToPlayer.value(socket);
    }

    if (players.size() >= 64) {
        return -1;
    }

    const int playerId = nextPlayerId++;

    Player player;
    player.id = playerId;
    player.name = QStringLiteral("Gracz");
    player.points = 0;

    socketToPlayer.insert(socket, playerId);
    playerToSocket.insert(playerId, socket);
    players.insert(playerId, player);
    receivedMessageIds.insert(playerId, QSet<QString>());

    return playerId;
}

bool Server::classifyAsHttp(QTcpSocket *socket)
{
    if (classifiedSockets.contains(socket)) {
        return true;
    }

    const QByteArray data = buffers.value(socket);

    if (data.isEmpty()) {
        return false;
    }

    if (isHttpPrefix(data)) {
        if (data == "G" || data == "GE" || data == "GET" ||
            data == "P" || data == "PO" || data == "POS" || data == "POST") {
            return false;
        }

        classifiedSockets.insert(socket);
        httpSockets.insert(socket);
        return true;
    }

    classifiedSockets.insert(socket);

    if (!acceptingConnections) {
        rejectTcpPeer(socket, QStringLiteral("ROOM_LOCKED"),
                      QStringLiteral("Pokój nie przyjmuje nowych połączeń."));
        return true;
    }

    if (registerTcpPeer(socket) < 0) {
        rejectTcpPeer(socket, QStringLiteral("ROOM_FULL"),
                      QStringLiteral("Pokój osiągnął limit graczy."));
    }

    return true;
}

void Server::handleReadyRead(QTcpSocket *socket)
{
    if (!socket || !buffers.contains(socket)) {
        return;
    }

    buffers[socket].append(socket->readAll());

    if (!classifiedSockets.contains(socket)) {
        if (!classifyAsHttp(socket)) {
            if (buffers.value(socket).size() > PhoneGateway::MaxHeaderSize) {
                sendHttpResponse(socket, 400, "text/plain; charset=utf-8",
                                 "Nieprawidłowe żądanie.");
            }

            return;
        }
    }

    if (httpSockets.contains(socket)) {
        processHttpRequest(socket);
    } else {
        processTcpBuffer(socket);
    }
}

void Server::processTcpBuffer(QTcpSocket *socket)
{
    if (!socketToPlayer.contains(socket)) {
        return;
    }

    QByteArray& buffer = buffers[socket];

    while (true) {
        const qsizetype newline = buffer.indexOf('\n');

        if (newline < 0) {
            break;
        }

        if (newline > MaxTcpBufferSize) {
            rejectTcpPeer(socket, QStringLiteral("MESSAGE_TOO_LARGE"),
                          QStringLiteral("Wiadomość przekracza limit 64 KB."));
            return;
        }

        const QByteArray frame = buffer.left(newline).trimmed();
        buffer.remove(0, newline + 1);

        if (frame.isEmpty()) {
            continue;
        }

        const int playerId = socketToPlayer.value(socket, -1);
        const bool joined = joinedPlayers.contains(playerId);

        QJsonObject object = NetworkMessage::deserialize(frame);
        QString validationError;

        if (object.isEmpty()) {
            rejectTcpPeer(socket, QStringLiteral("INVALID_JSON"),
                          QStringLiteral("Nie udało się odczytać komunikatu JSON."));
            return;
        }

        // te pola są ustawiane przez hosta
        object.remove(QStringLiteral("playerId"));
        object.remove(QStringLiteral("roomId"));
        object.remove(QStringLiteral("points"));
        object.remove(QStringLiteral("correctAnswer"));
        object.remove(QStringLiteral("isCorrect"));
        object.remove(QStringLiteral("pointsGained"));
        object.remove(QStringLiteral("totalPoints"));
        object.remove(QStringLiteral("lastAnswerCorrect"));

        if (!NetworkMessage::validateClientMessage(object, joined, &validationError)) {
            rejectTcpPeer(socket, QStringLiteral("INVALID_MESSAGE"), validationError);
            return;
        }

        const QString messageId = object.value(QStringLiteral("messageId")).toString();

        if (!messageId.isEmpty()) {
            QSet<QString>& seen = receivedMessageIds[playerId];

            if (seen.contains(messageId)) {
                continue;
            }

            seen.insert(messageId);

            if (seen.size() > 256) {
                seen.remove(*seen.constBegin());
            }
        }

        const QString type = object.value(QStringLiteral("type")).toString();

        if (type == QStringLiteral("join")) {
            const QString nickname = normalizedNickname(
                object.value(QStringLiteral("playerName")).toString());

            if (nickname.isEmpty()) {
                rejectTcpPeer(socket, QStringLiteral("INVALID_NICK"),
                              QStringLiteral("Nick nie może być pusty."));
                return;
            }

            for (auto it = players.cbegin(); it != players.cend(); ++it) {
                if (it.key() != playerId &&
                    !it.value().name.isEmpty() &&
                    it.value().name.trimmed().compare(nickname, Qt::CaseInsensitive) == 0) {
                    rejectTcpPeer(socket, QStringLiteral("DUPLICATE_NICK"),
                                  QStringLiteral("Ten nick jest już zajęty. Wybierz inną nazwę."));
                    return;
                }
            }

            players[playerId].name = nickname;
            joinedPlayers.insert(playerId);
            emit playerConnected(players.value(playerId));
        }

        object.insert(QStringLiteral("playerId"), playerId);
        emit messageReceived(playerId, NetworkMessage::serialize(object));

        if (type == QStringLiteral("leave")) {
            socket->disconnectFromHost();
            return;
        }
    }

    if (buffer.size() > MaxTcpBufferSize) {
        rejectTcpPeer(socket, QStringLiteral("MESSAGE_TOO_LARGE"),
                      QStringLiteral("Wiadomość przekracza limit 64 KB."));
    }
}

void Server::processHttpRequest(QTcpSocket *socket)
{
    if (!socket || !buffers.contains(socket)) {
        return;
    }

    PhoneGateway::HttpRequest request;
    QString error;

    const PhoneGateway::ParseResult result =
        PhoneGateway::takeRequest(buffers[socket], request, error);

    if (result == PhoneGateway::ParseResult::Incomplete) {
        return;
    }

    if (result == PhoneGateway::ParseResult::Invalid) {
        sendHttpResponse(socket, 400, "text/plain; charset=utf-8", error.toUtf8());
        return;
    }

    handleHttpRequest(socket, request);
}

void Server::handleHttpRequest(QTcpSocket *socket, const PhoneGateway::HttpRequest& request)
{
    const QString path = request.url.path();
    const QUrlQuery query(request.url);

    if (request.method == "GET" &&
        (path == QStringLiteral("/") || path == QStringLiteral("/index.html") ||
         path == QStringLiteral("/app.js") || path == QStringLiteral("/style.css"))) {
        QByteArray contentType;
        const QByteArray resource = PhoneGateway::staticResource(path, &contentType);

        if (resource.isEmpty()) {
            sendHttpResponse(socket, 500, "text/plain; charset=utf-8",
                             "Nie udało się załadować lokalnego interfejsu telefonu.");
        } else {
            sendHttpResponse(socket, 200, contentType, resource);
        }

        return;
    }

    if (request.method == "GET" && path == QStringLiteral("/api/info")) {
        QJsonObject info;
        info.insert(QStringLiteral("ok"), true);
        info.insert(QStringLiteral("roomName"), QStringLiteral("Pokój Quizlix"));
        info.insert(QStringLiteral("phoneUrl"), phoneJoinUrl());
        info.insert(QStringLiteral("protocolVersion"), NetworkMessage::ProtocolVersion);

        sendHttpJson(socket, 200, info);
        return;
    }

    if (request.method == "POST" && path == QStringLiteral("/api/join")) {
        if (!acceptingConnections) {
            sendHttpJson(socket, 409, {
                                          {QStringLiteral("ok"), false},
                                          {QStringLiteral("error"), QStringLiteral("Pokój nie przyjmuje nowych graczy.")}
                                      });
            return;
        }

        QJsonObject body;
        QString error;

        if (!PhoneGateway::parseJsonObject(request.body, body, error)) {
            sendHttpJson(socket, 400, {
                                          {QStringLiteral("ok"), false},
                                          {QStringLiteral("error"), error}
                                      });
            return;
        }

        const QString rawNickname =
            body.value(QStringLiteral("playerName")).toString().trimmed();

        if (rawNickname.isEmpty() || rawNickname.size() > 20) {
            sendHttpJson(socket, 400, {
                                          {QStringLiteral("ok"), false},
                                          {QStringLiteral("error"),
                                           QStringLiteral("Podaj nick o długości od 1 do 20 znaków.")}
                                      });
            return;
        }

        const QString nickname = normalizedNickname(rawNickname);
        QString token;
        const int playerId = registerPhonePeer(nickname, token, error);

        if (playerId < 0) {
            sendHttpJson(socket, 409, {
                                          {QStringLiteral("ok"), false},
                                          {QStringLiteral("error"), error}
                                      });
            return;
        }

        QJsonObject result;
        result.insert(QStringLiteral("ok"), true);
        result.insert(QStringLiteral("playerId"), playerId);
        result.insert(QStringLiteral("playerName"), nickname);
        result.insert(QStringLiteral("token"), token);

        sendHttpJson(socket, 201, result);
        return;
    }

    const QString token = PhoneGateway::bearerToken(request.headers);
    const int playerId = phonePlayerByToken.value(token, -1);

    if (request.method == "GET" && path == QStringLiteral("/api/events")) {
        if (playerId < 0 || !phonePlayers.contains(playerId)) {
            sendHttpJson(socket, 401, {
                                          {QStringLiteral("ok"), false},
                                          {QStringLiteral("error"), QStringLiteral("Sesja telefonu wygasła.")}
                                      });
            return;
        }

        bool afterOk = false;
        const qulonglong afterValue =
            query.queryItemValue(QStringLiteral("after")).toULongLong(&afterOk);

        const quint64 after = afterOk ? static_cast<quint64>(afterValue) : 0;

        QJsonArray events;
        phoneLastActivityMs[playerId] = QDateTime::currentMSecsSinceEpoch();

        const QList<PhoneEvent> queued = phoneOutbox.value(playerId);
        quint64 latest = after;

        for (const PhoneEvent& event : queued) {
            if (event.sequence <= after) {
                continue;
            }

            QJsonObject item;
            item.insert(QStringLiteral("sequence"), static_cast<qint64>(event.sequence));
            item.insert(QStringLiteral("message"), event.message);
            events.append(item);

            latest = qMax(latest, event.sequence);
        }

        QJsonObject response;
        response.insert(QStringLiteral("ok"), true);
        response.insert(QStringLiteral("events"), events);
        response.insert(QStringLiteral("latestSequence"), static_cast<qint64>(latest));

        sendHttpJson(socket, 200, response);
        return;
    }

    if (request.method == "POST" && path == QStringLiteral("/api/command")) {
        if (playerId < 0 || !phonePlayers.contains(playerId)) {
            sendHttpJson(socket, 401, {
                                          {QStringLiteral("ok"), false},
                                          {QStringLiteral("error"), QStringLiteral("Sesja telefonu wygasła.")}
                                      });
            return;
        }

        QJsonObject command;
        QString error;

        if (!PhoneGateway::parseJsonObject(request.body, command, error)) {
            sendHttpJson(socket, 400, {
                                          {QStringLiteral("ok"), false},
                                          {QStringLiteral("error"), error}
                                      });
            return;
        }

        // ID i punkty gracza ustawia host
        command.remove(QStringLiteral("playerId"));
        command.remove(QStringLiteral("roomId"));
        command.remove(QStringLiteral("points"));
        command.remove(QStringLiteral("correctAnswer"));
        command.remove(QStringLiteral("isCorrect"));
        command.remove(QStringLiteral("pointsGained"));
        command.remove(QStringLiteral("totalPoints"));
        command.remove(QStringLiteral("lastAnswerCorrect"));

        if (!NetworkMessage::validateClientMessage(command, true, &error)) {
            sendHttpJson(socket, 400, {
                                          {QStringLiteral("ok"), false},
                                          {QStringLiteral("error"), error}
                                      });
            return;
        }

        phoneLastActivityMs[playerId] = QDateTime::currentMSecsSinceEpoch();

        const QString messageId = command.value(QStringLiteral("messageId")).toString();

        if (!messageId.isEmpty()) {
            QSet<QString>& seen = receivedMessageIds[playerId];

            if (seen.contains(messageId)) {
                sendHttpJson(socket, 200, {
                                              {QStringLiteral("ok"), true},
                                              {QStringLiteral("duplicate"), true}
                                          });
                return;
            }

            seen.insert(messageId);

            if (seen.size() > 256) {
                seen.remove(*seen.constBegin());
            }
        }

        const QString type = command.value(QStringLiteral("type")).toString();

        command.insert(QStringLiteral("v"), NetworkMessage::ProtocolVersion);
        command.insert(QStringLiteral("playerId"), playerId);

        emit messageReceived(playerId, NetworkMessage::serialize(command));

        if (type == QStringLiteral("leave")) {
            removePhonePeer(playerId);
        }

        sendHttpJson(socket, 200, {
                                      {QStringLiteral("ok"), true}
                                  });
        return;
    }

    sendHttpJson(socket, 404, {
                                  {QStringLiteral("ok"), false},
                                  {QStringLiteral("error"), QStringLiteral("Nie znaleziono endpointu.")}
                              });
}

int Server::registerPhonePeer(const QString& playerName, QString& token, QString& error)
{
    if (!acceptingConnections) {
        error = QStringLiteral("Pokój nie przyjmuje nowych graczy.");
        return -1;
    }

    if (players.size() >= 64) {
        error = QStringLiteral("Pokój osiągnął limit 64 graczy.");
        return -1;
    }

    for (auto it = players.cbegin(); it != players.cend(); ++it) {
        if (!it.value().name.isEmpty() &&
            it.value().name.trimmed().compare(playerName, Qt::CaseInsensitive) == 0) {
            error = QStringLiteral("Ten nick jest już zajęty. Wybierz inną nazwę.");
            return -1;
        }
    }

    const int playerId = nextPlayerId++;
    token = QUuid::createUuid().toString(QUuid::WithoutBraces);

    Player player;
    player.id = playerId;
    player.name = playerName;
    player.points = 0;

    players.insert(playerId, player);
    joinedPlayers.insert(playerId);
    phonePlayers.insert(playerId);
    receivedMessageIds.insert(playerId, QSet<QString>());
    phoneTokenByPlayer.insert(playerId, token);
    phonePlayerByToken.insert(token, playerId);
    phoneOutbox.insert(playerId, QList<PhoneEvent>());
    phoneLastSequence.insert(playerId, 0);
    phoneLastActivityMs.insert(playerId, QDateTime::currentMSecsSinceEpoch());

    emit playerConnected(player);

    return playerId;
}

void Server::removePhonePeer(int playerId)
{
    if (!phonePlayers.contains(playerId)) {
        return;
    }

    const QString token = phoneTokenByPlayer.take(playerId);

    phonePlayerByToken.remove(token);
    phonePlayers.remove(playerId);
    phoneOutbox.remove(playerId);
    phoneLastSequence.remove(playerId);
    phoneLastActivityMs.remove(playerId);
    players.remove(playerId);
    joinedPlayers.remove(playerId);
    receivedMessageIds.remove(playerId);

    emit playerDisconnected(playerId);
}

void Server::enqueuePhoneMessage(int playerId, const QByteArray& message)
{
    if (!phonePlayers.contains(playerId)) {
        return;
    }

    const QJsonObject object = NetworkMessage::deserialize(message);

    if (object.isEmpty()) {
        return;
    }

    QList<PhoneEvent>& events = phoneOutbox[playerId];

    PhoneEvent event;
    event.sequence = ++phoneLastSequence[playerId];
    event.message = object;

    events.append(event);

    constexpr int MaxQueuedEvents = 256;

    while (events.size() > MaxQueuedEvents) {
        events.removeFirst();
    }
}

void Server::sendHttpJson(QTcpSocket *socket, int statusCode, const QJsonObject& object)
{
    sendHttpResponse(socket, statusCode, "application/json; charset=utf-8",
                     QJsonDocument(object).toJson(QJsonDocument::Compact));
}

void Server::sendHttpResponse(QTcpSocket *socket,
                              int statusCode,
                              const QByteArray& contentType,
                              const QByteArray& body)
{
    if (!socket) {
        return;
    }

    const QByteArray response = PhoneGateway::makeResponse(statusCode, contentType, body);

    socket->write(response);
    socket->disconnectFromHost();
}

void Server::rejectTcpPeer(QTcpSocket *socket, const QString& code, const QString& message)
{
    if (!socket) {
        return;
    }

    const QByteArray response =
        NetworkMessage::serialize(NetworkMessage::createError(code, message));

    socket->write(response);
    socket->disconnectFromHost();
}

void Server::handleDisconnect(QTcpSocket *socket)
{
    if (!socket) {
        return;
    }

    const bool hadPlayer = socketToPlayer.contains(socket);
    const int playerId = socketToPlayer.take(socket);

    if (hadPlayer) {
        playerToSocket.remove(playerId);
        players.remove(playerId);
        receivedMessageIds.remove(playerId);

        const bool wasJoined = joinedPlayers.remove(playerId) > 0;

        if (wasJoined) {
            emit playerDisconnected(playerId);
        }
    }

    buffers.remove(socket);
    classifiedSockets.remove(socket);
    httpSockets.remove(socket);

    socket->deleteLater();
}

void Server::sendToAll(const QByteArray& message)
{
    const QJsonObject object = NetworkMessage::deserialize(message);
    QString validationError;

    if (object.isEmpty() || !NetworkMessage::validate(object, &validationError)) {
        emit connectionError(QStringLiteral("Odrzucono nieprawidłowy komunikat hosta: %1")
                                 .arg(validationError));
        return;
    }

    const QByteArray frame = NetworkMessage::serialize(object);
    const QList<QTcpSocket*> sockets = socketToPlayer.keys();

    for (QTcpSocket* socket : sockets) {
        if (socket && socket->state() == QAbstractSocket::ConnectedState) {
            socket->write(frame);
        }
    }

    const QList<int> mobileIds = phonePlayers.values();

    for (int playerId : mobileIds) {
        enqueuePhoneMessage(playerId, frame);
    }
}

void Server::sendToPlayer(int playerId, const QByteArray& message)
{
    const QJsonObject object = NetworkMessage::deserialize(message);
    QString validationError;

    if (object.isEmpty() || !NetworkMessage::validate(object, &validationError)) {
        emit connectionError(QStringLiteral("Odrzucono nieprawidłowy komunikat hosta: %1")
                                 .arg(validationError));
        return;
    }

    const QByteArray frame = NetworkMessage::serialize(object);

    if (phonePlayers.contains(playerId)) {
        enqueuePhoneMessage(playerId, frame);
        return;
    }

    QTcpSocket* socket = playerToSocket.value(playerId, nullptr);

    if (!socket || socket->state() != QAbstractSocket::ConnectedState) {
        return;
    }

    socket->write(frame);
}
