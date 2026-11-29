#pragma once //zapobiega wielokrotnemu dołączeniu nagłówka

#include <QObject>
#include <QTcpSocket> //klasa obsługująca połączenie TCP
#include <QByteArray> //klasa przechowująca dane w bajtach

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
