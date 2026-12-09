// ============================================================================
// NAGŁÓWKI I KONSTRUKTOR KLIENTA TCP
// ============================================================================

#include "client.h"

#include <QDebug>

Client::Client(QObject *parent)
    : QObject(parent)
{
    tcpSocket = new QTcpSocket(this);

    // ------------------------------------------------------------------------
    // PODPIĘCIE SYGNAŁÓW GNIAZDA SIECIOWEGO (QTcpSocket)
    // ------------------------------------------------------------------------

    // 1. Nawiązano połączenie z serwerem
    connect(tcpSocket, &QTcpSocket::connected, this, &Client::connected);

    // 2. Zakończono połączenie - czyszczenie bufora danych
    connect(tcpSocket, &QTcpSocket::disconnected, this, [this]()
            {
                buffer.clear();
                emit disconnected();
            });

    // 3. Pojawiły się nowe dane do odczytania z sieci
    connect(tcpSocket, &QTcpSocket::readyRead, this, &Client::handleReadyRead);

    // 4. Wystąpił błąd połączenia sieciowego
    connect(tcpSocket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError)
            {
                emit connectionError(tcpSocket->errorString());
            });
}

// ============================================================================
// ZARZĄDZANIE POŁĄCZENIEM I WYSYŁANIE WIADOMOŚCI
// ============================================================================

void Client::connectToServer(const QString& address, quint16 port)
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

// ============================================================================
// ODBIERANIE I BUFOROWANIE DANYCH PRZYCHODZĄCYCH OD SERWERA
// ============================================================================

void Client::handleReadyRead()
{
    QByteArray received = tcpSocket->readAll();

    qDebug() << "CLIENT OTRZYMAL:" << received;

    buffer.append(received);
    const int maxMessageSize = 64 * 1024;

    // Dzielenie strumienia bajtów na pojedyncze komunikaty zakończone znakiem nowej linii ('\n')
    while (buffer.contains('\n'))
    {
        int position = buffer.indexOf('\n');

        // Zabezpieczenie przed przepełnieniem bufora zbyt dużą wiadomością
        if (position > maxMessageSize)
        {
            emit connectionError("Wiadomosc jest za duza.");
            buffer.clear();
            tcpSocket->abort();
            return;
        }

        QByteArray message = buffer.left(position).trimmed();
        buffer.remove(0, position + 1);

        if (!message.isEmpty())
        {
            emit messageReceived(message);
        }
    }

    // Sprawdzenie, czy niekompletna wiadomość w buforze nie przekracza limitu 64 KB
    if (buffer.size() > maxMessageSize)
    {
        emit connectionError("Wiadomosc jest za duza.");
        buffer.clear();
        tcpSocket->abort();
    }
}