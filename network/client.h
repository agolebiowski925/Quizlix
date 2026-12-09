#pragma once // Zapobiega wielokrotnemu dołączeniu nagłówka

// ============================================================================
// BIBLIOTEKI QT (OBSŁUGA OBIEKTÓW I POŁĄCZEŃ TCP)
// ============================================================================

#include <QObject>
#include <QTcpSocket> // Klasa obsługująca połączenie TCP
#include <QByteArray> // Klasa przechowująca dane w bajtach

// ============================================================================
// KLASA CLIENT (ZARZĄDZA POŁĄCZENIEM SIECIOWYM PO STRONIE GRACZA)
// ============================================================================

class Client : public QObject
{
    Q_OBJECT

public:
    explicit Client(QObject *parent = nullptr);

    // --- Zarządzanie połączeniem i wysyłaniem danych ---
    void connectToServer(const QString& address, quint16 port);
    void disconnectFromServer();
    void sendMessage(const QByteArray& message);

signals:
    // --- Sygnały informujące o stanie połączenia i odebranych wiadomościach ---
    void connected();
    void disconnected();
    void messageReceived(QByteArray message);
    void connectionError(QString error);

private:
    // --- Pola wewnętrzne i obsługa odbioru danych ---
    QTcpSocket *tcpSocket;
    QByteArray buffer;

    void handleReadyRead();
};