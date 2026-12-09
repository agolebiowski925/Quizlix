// ============================================================================
// NAGŁÓWKI I BIBLIOTEKI QT (OBSŁUGA SERWERA TCP I FORMATU JSON)
// ============================================================================

#include "server.h"
#include "networkmessage.h"

#include <QJsonObject>
#include <QHostAddress> // Potrzebne do adresu IP
#include <QDebug>

// ============================================================================
// KONSTRUKTOR I ZARZĄDZANIE PRACĄ SERWERA (START / STOP)
// ============================================================================

Server::Server(QObject *parent)
    : QObject(parent)
{
    tcpServer = new QTcpServer(this);
    nextPlayerId = 1;

    connect(tcpServer, &QTcpServer::newConnection,
            this, &Server::handleNewConnection);
}

// Uruchamia nasłuchiwanie na połączenia przychodzące na wskazanym porcie
bool Server::startServer(quint16 port)
{
    if (tcpServer->isListening())
    {
        return true;
    }

    if (!tcpServer->listen(QHostAddress::Any, port))
    {
        emit connectionError(tcpServer->errorString());
        return false;
    }

    return true;
}

// Włącza lub blokuje przyjmowanie nowych graczy (np. po starcie rozgrywki)
void Server::setAcceptingConnections(bool accepting)
{
    acceptingConnections = accepting;
}

// Zamyka serwer i rozłącza wszystkich aktywnych klientów
void Server::stopServer()
{
    if (tcpServer->isListening())
    {
        tcpServer->close();
    }

    QList<QTcpSocket*> sockets = socketToPlayer.keys();

    for (QTcpSocket *socket : sockets)
    {
        socket->disconnectFromHost();
    }
}

// ============================================================================
// OBSŁUGA POŁĄCZEŃ PRZYCHODZĄCYCH I ROZŁĄCZEŃ KLIENTÓW
// ============================================================================

// Rejestruje nowego klienta i podpina obsługę odbioru danych oraz rozłączenia
void Server::handleNewConnection()
{
    while (tcpServer->hasPendingConnections())
    {
        QTcpSocket *socket = tcpServer->nextPendingConnection();

        // Odrzucenie połączenia, jeśli pokój jest już zamknięty dla nowych graczy
        if (!acceptingConnections)
        {
            socket->disconnectFromHost();
            socket->deleteLater();
            continue;
        }

        int playerId = nextPlayerId;
        nextPlayerId++;

        Player player;
        player.id = playerId;
        player.name = "Gracz";
        player.points = 0;

        socketToPlayer[socket] = playerId;
        playerToSocket[playerId] = socket;
        buffers[socket] = QByteArray();
        players[playerId] = player;

        connect(socket, &QTcpSocket::readyRead, this, [this, socket]()
                {
                    handleReadyRead(socket);
                });

        connect(socket, &QTcpSocket::disconnected, this, [this, socket]()
                {
                    handleDisconnect(socket);
                });
    }
}

// Usuwa dane gracza i zwalnia zasoby po jego rozłączeniu
void Server::handleDisconnect(QTcpSocket *socket)
{
    if (!socketToPlayer.contains(socket))
    {
        socket->deleteLater();
        return;
    }

    int playerId = socketToPlayer[socket];

    socketToPlayer.remove(socket);
    playerToSocket.remove(playerId);
    buffers.remove(socket);
    players.remove(playerId);
    joinedPlayers.remove(playerId);

    emit playerDisconnected(playerId);

    socket->deleteLater();
}

// ============================================================================
// ODBIERANIE I PARSOWANIE WIADOMOŚCI OD GRACZY
// ============================================================================

void Server::handleReadyRead(QTcpSocket *socket)
{
    buffers[socket].append(socket->readAll());
    const int maxMessageSize = 64 * 1024;

    // Dzielenie strumienia danych na komunikaty zakończone znakiem nowej linii ('\n')
    while (buffers[socket].contains('\n'))
    {
        int position = buffers[socket].indexOf('\n');

        // Zabezpieczenie przed przepełnieniem bufora zbyt dużą wiadomością
        if (position > maxMessageSize)
        {
            emit connectionError("Wiadomosc jest za duza.");
            buffers[socket].clear();
            socket->abort();
            return;
        }

        QByteArray message = buffers[socket].left(position).trimmed();
        buffers[socket].remove(0, position + 1);

        if (message.isEmpty())
        {
            continue;
        }

        if (!socketToPlayer.contains(socket))
        {
            continue;
        }

        int playerId = socketToPlayer.value(socket);
        QJsonObject object = NetworkMessage::deserialize(message);

        if (object.isEmpty())
        {
            continue;
        }

        QString type = object["type"].toString();

        // Obsługa komunikatu powitalnego z nickiem gracza
        if (type == "join")
        {
            QString playerName = object["playerName"].toString();

            if (!playerName.trimmed().isEmpty() && !joinedPlayers.contains(playerId))
            {
                players[playerId].name = playerName.trimmed().left(20);
                joinedPlayers.insert(playerId);
                emit playerConnected(players[playerId]);
            }
        }

        emit messageReceived(playerId, message);
    }

    // Sprawdzenie, czy niekompletna wiadomość w buforze nie przekracza limitu 64 KB
    if (buffers[socket].size() > maxMessageSize)
    {
        emit connectionError("Wiadomosc jest za duza.");
        buffers.clear();
        socket->abort();
    }
}

// ============================================================================
// WYSYŁANIE WIADOMOŚCI DO GRACZY (BROADCAST I INDYWIDUALNIE)
// ============================================================================

// Wysyła wiadomość do wszystkich aktualnie połączonych graczy
void Server::sendToAll(const QByteArray& message)
{
    for (QTcpSocket *socket : socketToPlayer.keys())
    {
        if (socket->state() == QTcpSocket::ConnectedState)
        {
            qDebug() << "Serwer wysyla wiadomosc do gracza:"
                     << socketToPlayer.value(socket)
                     << message;

            qint64 bytes = socket->write(message);

            qDebug() << "Wynik socket->write():" << bytes;

            socket->flush();
        }
    }
}

// Wysyła wiadomość tylko do jednego, wybranego gracza (po jego ID)
void Server::sendToPlayer(int playerId, const QByteArray& message)
{
    QTcpSocket *socket = playerToSocket.value(playerId);

    if (socket == nullptr)
    {
        qDebug() << "Nie znaleziono gracza o ID:" << playerId;
        return;
    }

    if (socket->state() != QTcpSocket::ConnectedState)
    {
        qDebug() << "Socket gracza nie jest polaczony:" << playerId;
        return;
    }

    qDebug() << "Serwer wysyla do gracza:" << playerId << message;

    qint64 bytes = socket->write(message);

    qDebug() << "Wynik socket->write():" << bytes;

    socket->flush();
}