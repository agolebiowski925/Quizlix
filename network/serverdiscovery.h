#pragma once

// ============================================================================
// BIBLIOTEKI QT (OBSŁUGA PROTOKOŁU UDP, TIMERÓW I ADRESÓW SIECIOWYCH)
// ============================================================================

#include <QObject>
#include <QUdpSocket>
#include <QTimer>
#include <QHostAddress>
#include <QString>
#include <QUuid>

// ============================================================================
// KLASA SERVERDISCOVERY (WYKRYWANIE POKOI GRY W SIECI LOKALNEJ PRZEZ UDP)
// ============================================================================

class ServerDiscovery : public QObject
{
    Q_OBJECT

public:
    explicit ServerDiscovery(QObject *parent = nullptr);

    // --- Sterowanie trybem pracy (hostowanie lub wyszukiwanie) ---
    bool startHosting(const QString& roomName, quint16 tcpPort);
    bool startSearching();
    void stop();

signals:
    // --- Sygnały informujące o wykryciu pokoju lub błędzie sieciowym ---
    void serverFound(QHostAddress address, quint16 tcpPort, QString roomName);
    void discoveryError(QString error);

private:
    // Stały port UDP używany do rozgłaszania pakietów w sieci lokalnej (LAN)
    static constexpr quint16 DiscoveryPort = 45454;

    // --- Zasoby sieciowe i timery ---
    QUdpSocket *udpSocket;
    QTimer *broadcastTimer;

    // --- Stan aktualnego rozgłaszania ---
    bool hosting;
    QString roomName;
    quint16 tcpPort;
    QString roomId;

    // --- Wewnętrzne metody obsługi gniazda i datagramów ---
    bool bindSocket();
    void broadcastRoom();
    void readPendingDatagrams();
};