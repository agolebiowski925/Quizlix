
#include <QCoreApplication>
#include <QDebug>
#include <QJsonObject>

#include "../network/server.h"
#include "../network/networkmessage.h"
#include "../network/serverdiscovery.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    Server server;
    ServerDiscovery discovery;

    QObject::connect(&server, &Server::playerConnected,
                     [&server](Player player)
                     {
                         qDebug() << "PLAYER CONNECTED - wysylam welcome";
                         qDebug() << "Dolaczyl gracz:"
                                  << player.name
                                  << "ID:"
                                  << player.id;

                         QJsonObject object;
                         object["type"] = "welcome";
                         object["playerId"] = player.id;
                         object["message"] = "Witaj na serwerze!";

                         QByteArray message =
                             NetworkMessage::serialize(object);

                         qDebug() << "Wysylam powitanie do gracza:"
                                  << player.id;

                         server.sendToPlayer(player.id, message);
                     });

    QObject::connect(&server, &Server::messageReceived,
                     [](int playerId, QByteArray message)
                     {
                         qDebug() << "Wiadomosc od gracza:"
                                  << playerId
                                  << message;
                     });

    QObject::connect(&server, &Server::connectionError,
                     [](QString error)
                     {
                         qDebug() << "Blad serwera:" << error;
                     });

    if (!server.startServer(12345))
    {
        qDebug() << "Nie udalo sie uruchomic serwera.";
        return 1;
    }

    qDebug() << "Serwer uruchomiony na porcie 12345.";

    if (!discovery.startHosting("Pokoj Quizlix", 12345))
    {
        qDebug() << "Nie udalo sie uruchomic wykrywania serwera.";
        return 1;
    }

    return app.exec();
}
