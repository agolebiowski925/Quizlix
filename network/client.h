#pragma once

#include <QObject>
#include <QTcpSocket>
#include <QByteArray>
#include <QString>

class Client : public QObject
{
    Q_OBJECT

public:
    explicit Client(QObject *parent = nullptr);

    void connectToServer(const QString& address, quint16 port);
    void disconnectFromServer();
    void sendMessage(const QByteArray& message);

    bool isConnected() const;
    QString peerAddress() const;

signals:
    void connected();
    void disconnected();
    void messageReceived(QByteArray message);
    void connectionError(QString error);

private:
    QTcpSocket *tcpSocket = nullptr;
    QByteArray buffer;

    void handleReadyRead();
};
