#include "client.h"
#include <QDebug>

Client::Client(QObject *parent)
    : QObject(parent)
{
    tcpSocket = new QTcpSocket(this);

    connect(tcpSocket, &QTcpSocket::connected,
            this, &Client::connected);

    connect(tcpSocket, &QTcpSocket::disconnected,
            this, [this]()
            {
                buffer.clear();
                emit disconnected();
            });

    connect(tcpSocket, &QTcpSocket::readyRead,
            this, &Client::handleReadyRead);

    connect(tcpSocket, &QTcpSocket::errorOccurred,
            this, [this](QAbstractSocket::SocketError)
            {
                emit connectionError(tcpSocket->errorString());
            });
}

void Client::connectToServer(const QString& address,
                             quint16 port)
{
    tcpSocket->connectToHost(address, port);
}

void Client::disconnectFromServer()
{
    tcpSocket->disconnectFromHost();
}

void Client::sendMessage(const QByteArray& message)
{
    if (tcpSocket->state() != QTcpSocket::ConnectedState)
    {
        return;
    }

    tcpSocket->write(message);
}

void Client::handleReadyRead()
{
    QByteArray received = tcpSocket->readAll();

    qDebug() << "CLIENT OTRZYMAL:"
             << received;

    buffer.append(received);
    const int maxMessageSize = 64 * 1024;

    while (buffer.contains('\n'))
    {
        int position = buffer.indexOf('\n');

        if (position > maxMessageSize)
        {
            emit connectionError("Wiadomosc jest za duza.");
            buffer.clear();
            tcpSocket->abort();
            return;
        }

        QByteArray message =
            buffer.left(position).trimmed();

        buffer.remove(0, position + 1);

        if (!message.isEmpty())
        {
            emit messageReceived(message);
        }
    }
    if (buffer.size() > maxMessageSize)
    {
        emit connectionError("Wiadomosc jest za duza.");
        buffer.clear();
        tcpSocket->abort();
    }
}
