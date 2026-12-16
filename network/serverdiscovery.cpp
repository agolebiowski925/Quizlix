#include "serverdiscovery.h"

#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QDebug>

ServerDiscovery::ServerDiscovery(QObject *parent)
    : QObject(parent)
{
    udpSocket = new QUdpSocket(this);
    broadcastTimer = new QTimer(this);

    hosting = false;
    tcpPort = 0;
    roomId = QUuid::createUuid().toString(QUuid::WithoutBraces);

    connect(udpSocket, &QUdpSocket::readyRead,
            this, &ServerDiscovery::readPendingDatagrams);

    connect(broadcastTimer, &QTimer::timeout,
            this, &ServerDiscovery::broadcastRoom);
}

bool ServerDiscovery::bindSocket()
{
    if (udpSocket->state() != QAbstractSocket::UnconnectedState) {
        udpSocket->close();
    }

    const bool result = udpSocket->bind(
        QHostAddress::AnyIPv4,
        DiscoveryPort,
        QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint
        );

    if (!result) {
        emit discoveryError(udpSocket->errorString());
        return false;
    }

    return true;
}

bool ServerDiscovery::startHosting(const QString& name, quint16 port)
{
    stop();

    hosting = true;
    roomName = name;
    tcpPort = port;
    roomId = QUuid::createUuid().toString(QUuid::WithoutBraces);

    if (!bindSocket()) {
        hosting = false;
        return false;
    }

    broadcastTimer->start(1000);

    // wysłanie pierwszej informacji o pokoju
    broadcastRoom();

    qDebug() << "Rozpoczeto rozglaszanie pokoju:" << roomName;

    return true;
}

bool ServerDiscovery::startSearching()
{
    stop();

    hosting = false;

    if (!bindSocket()) {
        return false;
    }

    qDebug() << "Wyszukiwanie hostow w sieci lokalnej...";

    return true;
}

void ServerDiscovery::stop()
{
    broadcastTimer->stop();

    if (udpSocket->state() != QAbstractSocket::UnconnectedState) {
        udpSocket->close();
    }

    hosting = false;
}

void ServerDiscovery::broadcastRoom()
{
    if (!hosting) {
        return;
    }

    QJsonObject object;
    object["type"] = "quizlix_discovery";
    object["protocolVersion"] = 1;
    object["roomId"] = roomId;
    object["roomName"] = roomName;
    object["tcpPort"] = static_cast<int>(tcpPort);
    object["phoneEnabled"] = true;

    QJsonDocument document(object);
    QByteArray datagram = document.toJson(QJsonDocument::Compact);

    const qint64 result = udpSocket->writeDatagram(
        datagram,
        QHostAddress::Broadcast,
        DiscoveryPort
        );

    if (result == -1) {
        emit discoveryError(udpSocket->errorString());
    }
}

void ServerDiscovery::readPendingDatagrams()
{
    while (udpSocket->hasPendingDatagrams()) {
        QByteArray datagram;
        const qint64 datagramSize = udpSocket->pendingDatagramSize();

        if (datagramSize <= 0 || datagramSize > 4096) {
            char discard = 0;
            udpSocket->readDatagram(&discard, 1);
            continue;
        }

        datagram.resize(static_cast<int>(datagramSize));

        QHostAddress sender;
        udpSocket->readDatagram(datagram.data(), datagram.size(), &sender);

        // host nie musi wykrywać własnego pokoju
        if (hosting) {
            continue;
        }

        QJsonParseError parseError;
        QJsonDocument document = QJsonDocument::fromJson(datagram, &parseError);

        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            continue;
        }

        QJsonObject object = document.object();

        if (object["type"].toString() != "quizlix_discovery") {
            continue;
        }

        const int protocolVersion = object.value("protocolVersion").toInt(1);

        if (protocolVersion != 1) {
            continue;
        }

        const int port = object["tcpPort"].toInt();

        if (port <= 0 || port > 65535) {
            continue;
        }

        const QString name = object["roomName"].toString().trimmed();

        if (name.isEmpty() || sender.isNull()) {
            continue;
        }

        emit serverFound(sender, static_cast<quint16>(port), name);
    }
}
