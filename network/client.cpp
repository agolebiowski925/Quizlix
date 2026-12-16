#include "client.h"
#include "networkmessage.h"

#include <QJsonObject>

Client::Client(QObject *parent)
    : QObject(parent),
    tcpSocket(new QTcpSocket(this))
{
    connect(tcpSocket, &QTcpSocket::connected,
            this, &Client::connected);

    connect(tcpSocket, &QTcpSocket::disconnected, this, [this]() {
        buffer.clear();
        emit disconnected();
    });

    connect(tcpSocket, &QTcpSocket::readyRead,
            this, &Client::handleReadyRead);

    connect(tcpSocket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        emit connectionError(tcpSocket->errorString());
    });
}

void Client::connectToServer(const QString& address, quint16 port)
{
    if (address.trimmed().isEmpty() || port == 0) {
        emit connectionError("Nieprawidłowy adres lub port wykrytego hosta.");
        return;
    }

    if (tcpSocket->state() != QAbstractSocket::UnconnectedState) {
        tcpSocket->abort();
    }

    buffer.clear();
    tcpSocket->setReadBufferSize(NetworkMessage::MaxMessageSize);
    tcpSocket->connectToHost(address, port);
}

void Client::disconnectFromServer()
{
    if (tcpSocket->state() == QAbstractSocket::UnconnectedState) {
        return;
    }

    tcpSocket->disconnectFromHost();
}

void Client::sendMessage(const QByteArray& message)
{
    if (!isConnected()) {
        emit connectionError("Klient nie jest połączony z hostem.");
        return;
    }

    if (message.size() > NetworkMessage::MaxMessageSize) {
        emit connectionError("Wiadomość przekracza limit 64 KB.");
        return;
    }

    QJsonObject object = NetworkMessage::deserialize(message);
    QString validationError;

    if (object.isEmpty() || !NetworkMessage::validate(object, &validationError)) {
        emit connectionError(QString("Nieprawidłowy komunikat klienta: %1").arg(validationError));
        return;
    }

    QByteArray frame = NetworkMessage::serialize(object);

    if (tcpSocket->write(frame) < 0) {
        emit connectionError(tcpSocket->errorString());
    }
}

bool Client::isConnected() const
{
    return tcpSocket->state() == QAbstractSocket::ConnectedState;
}

QString Client::peerAddress() const
{
    return tcpSocket->peerAddress().toString();
}

// odbieranie wiadomości od hosta
void Client::handleReadyRead()
{
    buffer.append(tcpSocket->readAll());

    while (true) {
        int newline = buffer.indexOf('\n');

        if (newline < 0) {
            break;
        }

        if (newline > NetworkMessage::MaxMessageSize) {
            emit connectionError("Wiadomość od hosta przekracza limit 64 KB.");
            buffer.clear();
            tcpSocket->abort();
            return;
        }

        QByteArray frame = buffer.left(newline).trimmed();
        buffer.remove(0, newline + 1);

        if (!frame.isEmpty()) {
            emit messageReceived(frame);
        }
    }

    if (buffer.size() > NetworkMessage::MaxMessageSize) {
        emit connectionError("Niekompletna wiadomość od hosta przekracza limit 64 KB.");
        buffer.clear();
        tcpSocket->abort();
    }
}
