// ============================================================================
// BIBLIOTEKI QT I WŁASNE MODUŁY SIECIOWE
// ============================================================================

#include <QCoreApplication>
#include <QDebug>
#include <QJsonObject>
#include <QHostAddress>

#include "../network/client.h"
#include "../network/networkmessage.h"
#include "../network/serverdiscovery.h"

// ============================================================================
// FUNKCJA GŁÓWNA TESTU KLIENTA
// ============================================================================

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    Client client;
    ServerDiscovery discovery;

    bool connecting = false;

    // ------------------------------------------------------------------------
    // OBSŁUGA ZDARZEŃ WYKRYWANIA SERWERA I POŁĄCZENIA KLIENTA
    // ------------------------------------------------------------------------

    // 1. Wykrycie pokoju w sieci lokalnej i nawiązanie połączenia z hostem
    QObject::connect(&discovery, &ServerDiscovery::serverFound,
                     [&client, &connecting](QHostAddress address, quint16 port, QString roomName)
                     {
                         if (connecting)
                         {
                             return;
                         }

                         connecting = true;

                         qDebug() << "Laczenie z pokojem:" << roomName;
                         qDebug() << "Adres hosta:" << address.toString();

                         client.connectToServer(address.toString(), port);
                     });

    // 2. Połączono z serwerem - wysłanie komunikatu dołączenia (join) z nickiem
    QObject::connect(&client, &Client::connected, [&client]()
                     {
                         qDebug() << "Klient polaczony z serwerem.";

                         QJsonObject object;
                         object["type"] = "join";
                         object["playerName"] = "Adam";

                         QByteArray message = NetworkMessage::serialize(object);

                         client.sendMessage(message);
                     });

    // 3. Odebranie i wyświetlenie wiadomości JSON od serwera
    QObject::connect(&client, &Client::messageReceived, [](QByteArray message)
                     {
                         QJsonObject object = NetworkMessage::deserialize(message);

                         qDebug() << "Wiadomosc od serwera:" << object;
                     });

    // 4. Obsługa błędów połączenia oraz rozłączenia z serwerem
    QObject::connect(&client, &Client::connectionError, [&connecting](QString error)
                     {
                         qDebug() << "Blad klienta:" << error;
                     });

    QObject::connect(&client, &Client::disconnected, [&connecting]()
                     {
                         connecting = false;
                     });

    // 5. Obsługa błędów wyszukiwania hosta w sieci lokalnej
    QObject::connect(&discovery, &ServerDiscovery::discoveryError, [](QString error)
                     {
                         qDebug() << "Blad wykrywania hosta:" << error;
                     });

    // ------------------------------------------------------------------------
    // START WYSZUKIWANIA POKOJU I PĘTLA ZDARZEŃ
    // ------------------------------------------------------------------------

    if (!discovery.startSearching())
    {
        qDebug() << "Nie udalo sie rozpoczac wyszukiwania.";
        return 1;
    }

    return app.exec();
}