#pragma once

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QSet>
#include <QTimer>
#include <QString>

#include "../shared/Player.h"
#include "phonegateway.h"

class Server : public QObject
{
    Q_OBJECT

public:
    explicit Server(QObject *parent = nullptr);
    ~Server() override;

    bool startServer(quint16 port);
    void stopServer();
    void setAcceptingConnections(bool accepting);

    void sendToAll(const QByteArray& message);
    void sendToPlayer(int playerId, const QByteArray& message);

    bool isListening() const;
    quint16 serverPort() const;
    QString phoneJoinUrl() const;
    QByteArray phoneQrPng() const;
    QByteArray phoneQrSvg() const;

signals:
    void playerConnected(Player player);
    void playerDisconnected(int playerId);
    void messageReceived(int playerId, QByteArray message);
    void connectionError(QString error);

private:
    struct PhoneEvent
    {
        quint64 sequence = 0;
        QJsonObject message;
    };

    QTcpServer *tcpServer = nullptr;

    // Połączenia TCP z aplikacji komputerowej.
    QHash<QTcpSocket*, int> socketToPlayer;
    QHash<int, QTcpSocket*> playerToSocket;
    QHash<QTcpSocket*, QByteArray> buffers;
    QSet<QTcpSocket*> classifiedSockets;
    QSet<QTcpSocket*> httpSockets;

    // Dane wszystkich graczy w pokoju.
    QHash<int, Player> players;
    QSet<int> joinedPlayers;
    QSet<int> phonePlayers;
    QHash<int, QString> phoneTokenByPlayer;
    QHash<QString, int> phonePlayerByToken;
    QHash<int, QList<PhoneEvent>> phoneOutbox;
    QHash<int, quint64> phoneLastSequence;
    QHash<int, qint64> phoneLastActivityMs;
    QTimer *phoneCleanupTimer = nullptr;
    QHash<int, QSet<QString>> receivedMessageIds;

    int nextPlayerId = 1;
    bool acceptingConnections = true;

    void handleNewConnection();
    void handleReadyRead(QTcpSocket *socket);
    void handleDisconnect(QTcpSocket *socket);

    // Rozpoznawanie i obsługa połączeń HTTP.
    bool classifyAsHttp(QTcpSocket *socket);
    void processTcpBuffer(QTcpSocket *socket);
    void processHttpRequest(QTcpSocket *socket);
    void handleHttpRequest(QTcpSocket *socket, const PhoneGateway::HttpRequest& request);

    // Dodawanie i usuwanie graczy.
    int registerTcpPeer(QTcpSocket *socket);
    int registerPhonePeer(const QString& playerName, QString& token, QString& error);
    void removePhonePeer(int playerId);

    // Wysyłanie danych do telefonów.
    void enqueuePhoneMessage(int playerId, const QByteArray& message);
    void sendHttpJson(QTcpSocket *socket, int statusCode, const QJsonObject& object);
    void sendHttpResponse(QTcpSocket *socket,
                          int statusCode,
                          const QByteArray& contentType,
                          const QByteArray& body);

    QString localIPv4Address() const;
    void rejectTcpPeer(QTcpSocket *socket, const QString& code, const QString& message);
};
