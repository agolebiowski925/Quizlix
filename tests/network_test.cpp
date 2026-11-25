
#include <QCoreApplication>
#include <QDebug>
#include <QTimer>
#include <QJsonObject>

#include "../network/Server.h"
#include "../network/Client.h"
#include "../network/NetworkMessage.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    Server server;
    Client client;

    // Informacja, że klient dołączył.
    QObject::connect(&server, &Server::playerConnected,
                     [](Player player)
                     {
                         qDebug() << "Dolaczyl gracz:"
                                  << player.name
                                  << "ID:"
                                  << player.id;
                     });

    // Informacja o odebranej wiadomości.
    QObject::connect(&server, &Server::messageReceived,
                     [](int playerId, QByteArray message)
                     {
                         qDebug() << "Wiadomosc od gracza:"
                                  << playerId
                                  << message;
                     });

    // Informacja o błędzie serwera.
    QObject::connect(&server, &Server::connectionError,
                     [](QString error)
                     {
                         qDebug() << "Blad serwera:" << error;
                     });

    // Uruchamiamy serwer.
    if (!server.startServer(12345))
    {
        qDebug() << "Nie udalo sie uruchomic serwera.";
        return 1;
    }

    qDebug() << "Serwer uruchomiony na porcie 12345.";

    // Po połączeniu klient wysyła wiadomość join.
    QObject::connect(&client, &Client::connected,
                     [&client]()
                     {
                         qDebug() << "Klient polaczony.";

                         QJsonObject object;
                         object["type"] = "join";
                         object["playerName"] = "Adam";

                         QByteArray message =
                             NetworkMessage::serialize(object);

                         client.sendMessage(message);
                     });

    // Informacja o błędzie klienta.
    QObject::connect(&client, &Client::connectionError,
                     [](QString error)
                     {
                         qDebug() << "Blad klienta:" << error;
                     });

    // Łączymy klienta z lokalnym serwerem.
    client.connectToServer("127.0.0.1", 12345);

    // Po kilku sekundach kończymy test.
    QTimer::singleShot(5000, &app, &QCoreApplication::quit);

    return app.exec();
}
