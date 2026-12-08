
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "network/networkmessage.h"

#include <QDebug>
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonArray>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Przyciski menu głównego
    connect(ui->joinRoomButton, &QPushButton::clicked,
            this, &MainWindow::onJoinRoomButtonClicked);

    connect(ui->createRoomButton, &QPushButton::clicked,
            this, &MainWindow::onCreateRoomButtonClicked);

    connect(ui->exitButton, &QPushButton::clicked,
            this, &MainWindow::onExitButtonClicked);


    // Powrót z okien
    connect(&createRoomWindow, &CreateRoom::backRequested,
            this, [this]()
            {
                createRoomWindow.hide();
                show();
            });

    connect(&joinRoomWindow, &JoinRoom::backRequested,
            this, [this]()
            {
                joinRoomWindow.hide();
                show();
            });

    connect(&lobbyWindow, &Lobby::leaveRequested,
            this, &MainWindow::leaveRoom);


    // Tworzenie pokoju
    connect(&createRoomWindow, &CreateRoom::createRequested,
            this, [this](int count)
            {
                questionCount = count;

                // Uruchomienie serwera
                if (!server.startServer(12345))
                {
                    QMessageBox::critical(
                        this,
                        "Błąd serwera",
                        "Nie udało się uruchomić serwera."
                        );

                    return;
                }

                // Rozgłaszanie informacji o pokoju w sieci
                if (!discovery.startHosting("Pokoj Quizlix", 12345))
                {
                    server.stopServer();

                    QMessageBox::critical(
                        this,
                        "Błąd",
                        "Nie udało się uruchomić wykrywania pokoju."
                        );

                    return;
                }

                isHost = true;
                isInRoom = true;
                myPlayerId = 0;

                players.clear();

                Player host;
                host.id = 0;
                host.name = "Host";
                host.points = 0;

                players.append(host);

                lobbyWindow.setHost(true);
                updateLobby();

                createRoomWindow.hide();
                lobbyWindow.show();

                qDebug() << "Utworzono pokoj.";
                qDebug() << "Liczba pytan:" << questionCount;
            });


    // Dołączanie do pokoju
    connect(&joinRoomWindow, &JoinRoom::joinRequested,
            this, &MainWindow::onJoinRequested);


    // Połączenie klienta z serwerem
    connect(&client, &Client::connected,
            this, [this]()
            {
                qDebug() << "Polaczono z serwerem.";

                QJsonObject object;

                object["type"] = "join";
                object["playerName"] = playerName;

                client.sendMessage(
                    NetworkMessage::serialize(object)
                    );
            });


    // Odbieranie komunikatów od serwera
    connect(&client, &Client::messageReceived,
            this, [this](QByteArray message)
            {
                QJsonObject object =
                    NetworkMessage::deserialize(message);

                QString type = object["type"].toString();


                // Powitanie i przydzielenie ID
                if (type == "welcome")
                {
                    myPlayerId = object["playerId"].toInt();

                    isHost = false;
                    isInRoom = true;

                    lobbyWindow.setHost(false);

                    joinRoomWindow.hide();
                    lobbyWindow.show();

                    qDebug() << "Moje ID:" << myPlayerId;
                }


                // Aktualizacja listy graczy
                else if (type == "players")
                {
                    QJsonArray array = object["players"].toArray();

                    players.clear();

                    for (const QJsonValue& value : array)
                    {
                        QJsonObject playerObject = value.toObject();

                        Player player;

                        player.id = playerObject["id"].toInt();
                        player.name = playerObject["name"].toString();
                        player.points = playerObject["points"].toInt();

                        players.append(player);
                    }

                    updateLobby();
                }
            });


    // Błędy klienta
    connect(&client, &Client::connectionError,
            this, [this](QString error)
            {
                QMessageBox::warning(
                    this,
                    "Błąd połączenia",
                    error
                    );
            });


    // Rozłączenie klienta
    connect(&client, &Client::disconnected,
            this, [this]()
            {
                if (!isHost && isInRoom)
                {
                    isInRoom = false;

                    lobbyWindow.hide();
                    show();

                    QMessageBox::information(
                        this,
                        "Rozłączono",
                        "Połączenie z hostem zostało zakończone."
                        );
                }
            });


    // Nowy gracz dołączył do serwera
    connect(&server, &Server::playerConnected,
            this, [this](Player player)
            {
                if (!isHost)
                {
                    return;
                }

                qDebug() << "Dolaczyl gracz:"
                         << player.name
                         << player.id;


                // Powitanie i przekazanie ID
                QJsonObject welcome;

                welcome["type"] = "welcome";
                welcome["playerId"] = player.id;

                server.sendToPlayer(
                    player.id,
                    NetworkMessage::serialize(welcome)
                    );


                players.append(player);

                updateLobby();
                sendPlayersToClients();
            });


    // Gracz opuścił serwer
    connect(&server, &Server::playerDisconnected,
            this, [this](int playerId)
            {
                if (!isHost)
                {
                    return;
                }

                for (int i = 0; i < players.size(); i++)
                {
                    if (players[i].id == playerId)
                    {
                        players.removeAt(i);
                        break;
                    }
                }

                updateLobby();
                sendPlayersToClients();
            });


    // Obsługa błędów serwera
    connect(&server, &Server::connectionError,
            this, [](QString error)
            {
                qDebug() << "Blad serwera:" << error;
            });


    // Na tym etapie przycisk rozpoczęcia gry
    // jeszcze nie uruchamia rozgrywki.
    connect(&lobbyWindow, &Lobby::startRequested,
            this, [this]()
            {
                QMessageBox::information(
                    &lobbyWindow,
                    "Informacja",
                    "Mechanizm rozgrywki zostanie podłączony w kolejnym etapie."
                    );
            });


    // Ranking
    connect(&rankingWindow, &Ranking::backRequested,
            this, [this]()
            {
                rankingWindow.hide();
                rankingWindow.clearRanking();
                gameWindow.clearQuestion();
                show();
            });
}


MainWindow::~MainWindow()
{
    discovery.stop();
    server.stopServer();
    client.disconnectFromServer();

    delete ui;
}


void MainWindow::onExitButtonClicked()
{
    close();
}


void MainWindow::onCreateRoomButtonClicked()
{
    hide();
    createRoomWindow.show();
}


void MainWindow::onJoinRoomButtonClicked()
{
    hide();
    joinRoomWindow.show();
}


void MainWindow::onJoinRequested(
    QString nick,
    QString ip,
    quint16 port)
{
    playerName = nick;

    qDebug() << "Laczenie z:"
             << ip
             << port;

    client.connectToServer(ip, port);
}


void MainWindow::updateLobby()
{
    lobbyWindow.setPlayers(players);
}


void MainWindow::sendPlayersToClients()
{
    QJsonObject object;
    QJsonArray array;

    object["type"] = "players";

    for (const Player& player : players)
    {
        QJsonObject playerObject;

        playerObject["id"] = player.id;
        playerObject["name"] = player.name;
        playerObject["points"] = player.points;

        array.append(playerObject);
    }

    object["players"] = array;

    QByteArray message =
        NetworkMessage::serialize(object);

    server.sendToAll(message);
}


void MainWindow::leaveRoom()
{
    if (isHost)
    {
        discovery.stop();
        server.stopServer();
    }
    else
    {
        client.disconnectFromServer();
    }

    isHost = false;
    isInRoom = false;
    myPlayerId = 0;

    players.clear();

    lobbyWindow.hide();
    show();
}
