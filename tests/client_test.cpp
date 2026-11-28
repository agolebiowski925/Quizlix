
#include <QCoreApplication>
#include <QDebug>
#include <QJsonObject>
#include <QHostAddress>

#include "../network/client.h"
#include "../network/networkmessage.h"
#include "../network/serverdiscovery.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    Client client;
    ServerDiscovery discovery;

    bool connecting = false;

    QObject::connect(&discovery, &ServerDiscovery::serverFound,
                     [&client, &connecting]
                     (QHostAddress address,
                      quint16 port,
                      QString roomName)
                     {
                         if (connecting)
                         {
                             return;
                         }

                         connecting = true;

                         qDebug() << "Laczenie z pokojem:"
                                  << roomName;

                         qDebug() << "Adres hosta:"
                                  << address.toString();

                         client.connectToServer(
                             address.toString(),
                             port
                             );
                     });

    QObject::connect(&client, &Client::connected,
                     [&client]()
                     {
                         qDebug() << "Klient polaczony z serwerem.";

                         QJsonObject object;

                         object["type"] = "join";
                         object["playerName"] = "Adam";

                         QByteArray message =
                             NetworkMessage::serialize(object);

                         client.sendMessage(message);
                     });

    QObject::connect(&client, &Client::messageReceived,
                     [](QByteArray message)
                     {
                         QJsonObject object =
                             NetworkMessage::deserialize(message);

                         qDebug() << "Wiadomosc od serwera:"
                                  << object;
                     });

    QObject::connect(&client, &Client::connectionError,
                     [&connecting](QString error)
                     {
                         qDebug() << "Blad klienta:"
                                  << error;

                         connecting = false;
                     });

    QObject::connect(&client, &Client::disconnected,
                     [&connecting]()
                     {
                         connecting = false;
                     });

    QObject::connect(&discovery, &ServerDiscovery::discoveryError,
                     [](QString error)
                     {
                         qDebug() << "Blad wykrywania hosta:"
                                  << error;
                     });

    if (!discovery.startSearching())
    {
        qDebug() << "Nie udalo sie rozpoczac wyszukiwania.";
        return 1;
    }

    return app.exec();
}
