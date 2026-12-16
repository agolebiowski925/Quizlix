#pragma once

#include <QObject>
#include <QUdpSocket>
#include <QTimer>
#include <QHostAddress>
#include <QString>
#include <QUuid>

// Klasa odpowiada za wyszukiwanie pokoi gry w sieci lokalnej.
class ServerDiscovery : public QObject
{
    Q_OBJECT

public:
    explicit ServerDiscovery(QObject *parent = nullptr);

    // Uruchamia udostępnianie pokoju.
    bool startHosting(const QString& roomName, quint16 tcpPort);

    // Rozpoczyna wyszukiwanie dostępnych pokoi.
    bool startSearching();

    // Zatrzymuje działanie.
    void stop();

signals:
    // Informuje o znalezieniu pokoju lub błędzie.
    void serverFound(QHostAddress address, quint16 tcpPort, QString roomName);
    void discoveryError(QString error);

private:
    // Port UDP używany do wyszukiwania pokoi.
    static constexpr quint16 DiscoveryPort = 45454;

    QUdpSocket *udpSocket;
    QTimer *broadcastTimer;

    bool hosting;
    QString roomName;
    quint16 tcpPort;
    QString roomId;

    // Metody obsługujące połączenie i wysyłanie danych.
    bool bindSocket();
    void broadcastRoom();
    void readPendingDatagrams();
};
