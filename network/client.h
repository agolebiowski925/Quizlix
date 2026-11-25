#pragma once

#include <QObject>
#include <QTcpSocket>
#include <QByteArray>

class Client : public QObject
{
    Q_OBJECT

public:
    explicit Client(QObject *parent = nullptr);

    void connectToServer(const QString& address,
                         quint16 port);

    void disconnectFromServer();

    void sendMessage(const QByteArray& message);

signals:
    void connected();
    void disconnected();

    void messageReceived(QByteArray message);
    void connectionError(QString error);

private:
    QTcpSocket *tcpSocket;
    QByteArray buffer;

    void handleReadyRead();
};
