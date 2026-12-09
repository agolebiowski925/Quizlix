#pragma once

// ============================================================================
// BIBLIOTEKI QT I WŁASNE STRUKTURY DANYCH
// ============================================================================

#include <QObject>
#include <QTcpServer> // Nasłuchiwanie połączeń przychodzących
#include <QTcpSocket>
#include <QHash>
#include <QByteArray>
#include <QSet>

#include "../shared/Player.h" // Struktura opisująca gracza

// ============================================================================
// KLASA SERVER (ZARZĄDZA POŁĄCZENIAMI GRACZY I ROZSYŁANIEM WIADOMOŚCI TCP)
// ============================================================================

class Server : public QObject
{
    Q_OBJECT

public:
    explicit Server(QObject *parent = nullptr);

    // --- Kontrola pracy serwera i przyjmowania graczy ---
    bool startServer(quint16 port);
    void stopServer();
    void setAcceptingConnections(bool accepting);

    // --- Wysyłanie komunikatów do klientów ---
    void sendToAll(const QByteArray& message);
    void sendToPlayer(int playerId, const QByteArray& message);

signals:
    // --- Sygnały informujące o zdarzeniach w pokoju ---
    void playerConnected(Player player);
    void playerDisconnected(int playerId);
    void messageReceived(int playerId, QByteArray message);
    void connectionError(QString error);

private:
    // --- Główne gniazdo nasłuchujące serwera ---
    QTcpServer *tcpServer;

    // --- Mapowanie gniazd sieciowych na graczy oraz bufory danych ---
    QHash<QTcpSocket*, int> socketToPlayer;
    QHash<int, QTcpSocket*> playerToSocket;
    QHash<QTcpSocket*, QByteArray> buffers;

    // --- Lista aktywnych graczy i stan pokoju ---
    QHash<int, Player> players;
    QSet<int> joinedPlayers;
    int nextPlayerId;
    bool acceptingConnections = true;

    // --- Wewnętrzne metody obsługi zdarzeń sieciowych ---
    void handleNewConnection();
    void handleReadyRead(QTcpSocket *socket);
    void handleDisconnect(QTcpSocket *socket);
};