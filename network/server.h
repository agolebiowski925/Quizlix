#pragma once

#include <QObject>
#include <QTcpServer> //nasłuchiwanie połączeń przychodzących
#include <QTcpSocket>
#include <QHash>
#include <QByteArray>

#include "../shared/Player.h" //struktoura opisująca gracza

class Server : public QObject
{
    Q_OBJECT

public:
    explicit Server(QObject *parent = nullptr);

    bool startServer(quint16 port);
    void stopServer();

    void sendToAll(const QByteArray& message);
    void sendToPlayer(int playerId, const QByteArray& message);

signals:
    void playerConnected(Player player);
    void playerDisconnected(int playerId);

    void messageReceived(int playerId, QByteArray message);
    void connectionError(QString error);

private:
    QTcpServer *tcpServer;

    QHash<QTcpSocket*, int> socketToPlayer;
    QHash<int, QTcpSocket*> playerToSocket;
    QHash<QTcpSocket*, QByteArray> buffers;

    QHash<int, Player> players;

    int nextPlayerId;

    void handleNewConnection();
    void handleReadyRead(QTcpSocket *socket);
    void handleDisconnect(QTcpSocket *socket);
};
