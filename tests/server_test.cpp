// ============================================================================
// BIBLIOTEKI QT I WŁASNE MODUŁY SIECIOWE
// ============================================================================

#include <QCoreApplication>
#include <QDebug>
#include <QJsonObject>

#include "../network/server.h"
#include "../network/networkmessage.h"
#include "../network/serverdiscovery.h"

// ============================================================================
// FUNKCJA GŁÓWNA TESTU SERWERA
// ============================================================================

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    Server server;
    ServerDiscovery discovery;

    // ------------------------------------------------------------------------
    // OBSŁUGA ZDARZEŃ SERWERA
    // ------------------------------------------------------------------------

    // 1. Nowy gracz połączył się z serwerem - logowanie informacji i wysłanie powitania
    QObject::connect(&server, &Server::playerConnected, [&server](Player player)
                     {
                         qDebug() << "PLAYER CONNECTED - wysylam welcome";
                         qDebug() << "Dolaczyl gracz:" << player.name << "ID:" << player.id;

                         QJsonObject object;
                         object["type"] = "welcome";
                         object["playerId"] = player.id;
                         object["message"] = "Witaj na serwerze!";

                         QByteArray message = NetworkMessage::serialize(object);

                         qDebug() << "Wysylam powitanie do gracza:" << player.id;
                         server.sendToPlayer(player.id, message);
                     });

    // 2. Odebranie wiadomości od podłączonego gracza
    QObject::connect(&server, &Server::messageReceived, [](int playerId, QByteArray message)
                     {
                         qDebug() << "Wiadomosc od gracza:" << playerId << message;
                     });

    // 3. Obsługa błędów połączenia po stronie serwera
    QObject::connect(&server, &Server::connectionError, [](QString error)
                     {
                         qDebug() << "Blad serwera:" << error;
                     });

    // ------------------------------------------------------------------------
    // URUCHOMIENIE SERWERA I ROZGŁASZANIA W SIECI LOKALNEJ
    // ------------------------------------------------------------------------

    // Start nasłuchiwania na porcie 12345
    if (!server.startServer(12345))
    {
        qDebug() << "Nie udalo sie uruchomic serwera.";
        return 1;
    }

    qDebug() << "Serwer uruchomiony na porcie 12345.";

    // Rozpoczęcie rozgłaszania pokoju w sieci lokalnej (wykrywanie przez klientów)
    if (!discovery.startHosting("Pokoj Quizlix", 12345))
    {
        qDebug() << "Nie udalo sie uruchomic wykrywania serwera.";
        return 1;
    }

    // Uruchomienie głównej pętli zdarzeń aplikacji konsolowej
    return app.exec();
}