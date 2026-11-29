
#pragma once

#include <QObject>
#include <QUdpSocket>
#include <QTimer>
#include <QHostAddress>
#include <QString>

class ServerDiscovery : public QObject
{
    Q_OBJECT

public:
    explicit ServerDiscovery(QObject *parent = nullptr);

    bool startHosting(const QString& roomName, quint16 tcpPort);
    bool startSearching();

    void stop();

signals:
    void serverFound(QHostAddress address,
                     quint16 tcpPort,
                     QString roomName);

    void discoveryError(QString error);

private:
    static constexpr quint16 DiscoveryPort = 45454;

    QUdpSocket *udpSocket;
    QTimer *broadcastTimer;

    bool hosting;

    QString roomName;
    quint16 tcpPort;

    bool bindSocket();

    void broadcastRoom();
    void readPendingDatagrams();
};
