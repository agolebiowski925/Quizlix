#include "server.h"

#include "networkmessage.h"

#include <QJsonObject>
#include <QHostAddress> //potrzebne do adresu IP
#include <QDebug>

Server::Server(QObject *parent)
    : QObject(parent)
{
    tcpServer = new QTcpServer(this);

    nextPlayerId = 1;

    connect(tcpServer, &QTcpServer::newConnection,
            this, &Server::handleNewConnection);
}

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

void Server::handleNewConnection()
{
    while (tcpServer->hasPendingConnections())
    {
        QTcpSocket *socket = tcpServer->nextPendingConnection();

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

        connect(socket, &QTcpSocket::readyRead,
                this, [this, socket]()
                {
                    handleReadyRead(socket);
                });

        connect(socket, &QTcpSocket::disconnected,
                this, [this, socket]()
                {
                    handleDisconnect(socket);
                });
    }
}

void Server::handleReadyRead(QTcpSocket *socket)
{
    buffers[socket].append(socket->readAll());
    const int maxMessageSize = 64 * 1024;

    while (buffers[socket].contains('\n'))
    {
        int position = buffers[socket].indexOf('\n');

        if (position > maxMessageSize)
        {
            emit connectionError("Wiadomosc jest za duza.");
            buffers[socket].clear();
            socket->abort();
            return;
        }

        QByteArray message =
            buffers[socket].left(position).trimmed();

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

        QJsonObject object =
            NetworkMessage::deserialize(message);

        if (object.isEmpty())
        {
            continue;
        }

        QString type = object["type"].toString();

        if (type == "join")
        {
            QString playerName =
                object["playerName"].toString();

            if (!playerName.isEmpty())
            {
                players[playerId].name = playerName;

                emit playerConnected(players[playerId]);
            }
        }

        emit messageReceived(playerId, message);
    }
    if (buffers[socket].size() > maxMessageSize)
    {
        emit connectionError("Wiadomosc jest za duza.");
        buffers[socket].clear();
        socket->abort();
    }
}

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

    emit playerDisconnected(playerId);

    socket->deleteLater();
}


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

            qDebug() << "Wynik socket->write():"
                     << bytes;

            socket->flush();
        }
    }
}


void Server::sendToPlayer(int playerId,
                          const QByteArray& message)
{
    QTcpSocket *socket = playerToSocket.value(playerId);

    if (socket == nullptr)
    {
        qDebug() << "Nie znaleziono gracza o ID:"
                 << playerId;
        return;
    }

    if (socket->state() != QTcpSocket::ConnectedState)
    {
        qDebug() << "Socket gracza nie jest polaczony:"
                 << playerId;
        return;
    }

    qDebug() << "Serwer wysyla do gracza:"
             << playerId
             << message;

    qint64 bytes = socket->write(message);

    qDebug() << "Wynik socket->write():"
             << bytes;

    socket->flush();
}

