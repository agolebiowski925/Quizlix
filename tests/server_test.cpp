
#include <QCoreApplication>
#include <QDebug>

#include "../network/Server.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    Server server;

    QObject::connect(&server, &Server::playerConnected,
                     [](Player player)
                     {
                         qDebug() << "Dolaczyl gracz:"
                                  << player.name
                                  << "ID:"
                                  << player.id;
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

    return app.exec();
}
