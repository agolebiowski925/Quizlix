
#include <QCoreApplication> //aplikacja bez okna
#include <QDebug> //potrzbne do wypisywania informacji w konsoli
#include <QJsonObject>

#include "../network/client.h"
#include "../network/networkmessage.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv); //uruchomienie środowiksa dla aplikacji konsolowej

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

    QObject::connect(&client, &Client::messageReceived,
                     [](QByteArray message)
                     {
                         QJsonObject object =
                             NetworkMessage::deserialize(message);

                         qDebug() << "Wiadomosc od serwera:"
                                  << object;
                     });

    client.connectToServer("192.168.1.22", 12345);

    return app.exec(); //uruchomienie pęli zdarzeń, żeby program się  nie zakończył
}
