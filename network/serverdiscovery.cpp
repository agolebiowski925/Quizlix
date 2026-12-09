// ============================================================================
// NAGŁÓWKI I BIBLIOTEKI QT (OBSŁUGA UDP, JSON I TIMERÓW)
// ============================================================================

#include "serverdiscovery.h"

#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QDebug>

// ============================================================================
// KONSTRUKTOR I KONFIGURACJA GNIAZDA UDP
// ============================================================================

ServerDiscovery::ServerDiscovery(QObject *parent)
    : QObject(parent)
{
    udpSocket = new QUdpSocket(this);
    broadcastTimer = new QTimer(this);

    hosting = false;
    tcpPort = 0;

    connect(udpSocket, &QUdpSocket::readyRead,
            this, &ServerDiscovery::readPendingDatagrams);

    connect(broadcastTimer, &QTimer::timeout,
            this, &ServerDiscovery::broadcastRoom);
}

// Przypisuje gniazdo UDP do portu rozgłoszeniowego z możliwością współdzielenia adresu
bool ServerDiscovery::bindSocket()
{
    bool result = udpSocket->bind(
        QHostAddress::AnyIPv4,
        DiscoveryPort,
        QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint
        );

    if (!result)
    {
        emit discoveryError(udpSocket->errorString());
        return false;
    }

    return true;
}

// ============================================================================
// STEROWANIE TRYBEM PRACY (ROZGŁASZANIE HOSTA / WYSZUKIWANIE POKOI)
// ============================================================================

// Uruchamia cykliczne rozgłaszanie informacji o pokoju w sieci lokalnej (LAN)
bool ServerDiscovery::startHosting(const QString& name, quint16 port)
{
    stop();

    hosting = true;
    roomName = name;
    tcpPort = port;

    if (!bindSocket())
    {
        hosting = false;
        return false;
    }

    broadcastTimer->start(1000);

    // Wyślij pierwszą informację od razu
    broadcastRoom();

    qDebug() << "Rozpoczeto rozglaszanie pokoju:" << roomName;

    return true;
}

// Uruchamia nasłuchiwanie pakietów rozgłoszeniowych od dostępnych serwerów
bool ServerDiscovery::startSearching()
{
    stop();

    hosting = false;

    if (!bindSocket())
    {
        return false;
    }

    qDebug() << "Wyszukiwanie hostow w sieci lokalnej...";

    return true;
}

// Zatrzymuje timer rozgłaszania i zamyka gniazdo UDP
void ServerDiscovery::stop()
{
    broadcastTimer->stop();

    if (udpSocket->state() != QAbstractSocket::UnconnectedState)
    {
        udpSocket->close();
    }

    hosting = false;
}

// ============================================================================
// WYSYŁANIE I ODBIERANIE DATAGRAMÓW UDP (PROTOKÓŁ DISCOVERY)
// ============================================================================

// Wysyła pakiet broadcast z nazwą pokoju oraz portem TCP serwera
void ServerDiscovery::broadcastRoom()
{
    if (!hosting)
    {
        return;
    }

    QJsonObject object;
    object["type"] = "quizlix_discovery";
    object["roomName"] = roomName;
    object["tcpPort"] = static_cast<int>(tcpPort);

    QJsonDocument document(object);
    QByteArray datagram = document.toJson(QJsonDocument::Compact);

    qint64 result = udpSocket->writeDatagram(
        datagram,
        QHostAddress::Broadcast,
        DiscoveryPort
        );

    if (result == -1)
    {
        emit discoveryError(udpSocket->errorString());
    }
}

// Odbiera nadchodzące datagramy UDP i zgłasza wykryte serwery gry
void ServerDiscovery::readPendingDatagrams()
{
    while (udpSocket->hasPendingDatagrams())
    {
        QByteArray datagram;
        datagram.resize(static_cast<int>(udpSocket->pendingDatagramSize()));

        QHostAddress sender;
        udpSocket->readDatagram(datagram.data(), datagram.size(), &sender);

        // Host nie musi wykrywać własnego pokoju
        if (hosting)
        {
            continue;
        }

        QJsonParseError parseError;
        QJsonDocument document = QJsonDocument::fromJson(datagram, &parseError);

        if (parseError.error != QJsonParseError::NoError || !document.isObject())
        {
            continue;
        }

        QJsonObject object = document.object();

        if (object["type"].toString() != "quizlix_discovery")
        {
            continue;
        }

        int port = object["tcpPort"].toInt();

        if (port <= 0 || port > 65535)
        {
            continue;
        }

        QString name = object["roomName"].toString();

        emit serverFound(sender, static_cast<quint16>(port), name);
    }
}