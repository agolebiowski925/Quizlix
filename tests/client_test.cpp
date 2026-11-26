
#include <QCoreApplication>
#include <QDebug>
#include <QJsonObject>

#include "../network/Client.h"
#include "../network/NetworkMessage.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    Client client;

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

    QObject::connect(&client, &Client::connectionError,
                     [](QString error)
                     {
                         qDebug() << "Blad klienta:" << error;
                     });

    client.connectToServer("192.168.1.22", 12345);

    return app.exec();
}
