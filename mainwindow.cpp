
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
                else if (type == "question")
                {
                    qDebug() << "CLIENT: Otrzymano pytanie!";
                    Question question;

                    question.id = object["id"].toInt();
                    question.category = object["category"].toString();
                    question.text = object["text"].toString();

                    QJsonArray answers = object["answers"].toArray();

                    for (const QJsonValue& value : answers)
                    {
                        question.answers.append(value.toString());
                    }

                    currentQuestionId = question.id;

                    gameWindow.setQuestion(
                        question,
                        object["round"].toInt(),
                        object["totalQuestions"].toInt()
                        );

                    lobbyWindow.hide();
                    rankingWindow.hide();
                    gameWindow.show();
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

    connect(&server, &Server::messageReceived,
            this, [this](int playerId, QByteArray message)
            {
                if (!isHost || !gameManager.isGameRunning())
                {
                    return;
                }

                QJsonObject object =
                    NetworkMessage::deserialize(message);

                if (object["type"].toString() != "answer")
                {
                    return;
                }

                Answer answer;

                answer.playerId = playerId;
                answer.questionId = object["questionId"].toInt();
                answer.answerId = object["answerId"].toInt();

                if (!gameManager.submitAnswer(answer))
                {
                    return;
                }

                if (gameManager.allPlayersAnswered())
                {
                    finishCurrentQuestion();
                }
            });

    connect(&gameWindow, &Game::answerSelected,
            this, [this](int answerIndex)
            {
                if (isHost || !isInRoom)
                {
                    return;
                }

                QJsonObject object;

                object["type"] = "answer";
                object["questionId"] = currentQuestionId;
                object["answerId"] = answerIndex;

                client.sendMessage(
                    NetworkMessage::serialize(object)
                    );

                gameWindow.setFeedback("Odpowiedź wysłana!");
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
            this, &MainWindow::startGame);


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

void MainWindow::startGame()
{
    if (!isHost)
    {
        return;
    }

    if (players.isEmpty())
    {
        QMessageBox::warning(
            &lobbyWindow,
            "Brak graczy",
            "Do pokoju musi dołączyć przynajmniej jeden gracz."
            );
        return;
    }

    gameManager.setQuestions(QuestionDatabase::defaultQuestions());
    gameManager.startGame(players);

    questionCount = 5;

    lobbyWindow.hide();
    gameWindow.show();

    startNextQuestion();
}


void MainWindow::startNextQuestion()
{
    if (!gameManager.isGameRunning())
    {
        return;
    }

    Question question = gameManager.startNextRound();

    if (question.id == 0)
    {
        gameManager.endGame();
        updateRanking();
        return;
    }

    gameWindow.setQuestion(
        question,
        gameManager.roundNumber(),
        questionCount
        );

    gameWindow.lockAnswers();

    sendQuestionToPlayers(question);
}


void MainWindow::finishCurrentQuestion()
{
    QList<Player> ranking = gameManager.finishRound();

    for (Player& player : players)
    {
        for (const Player& rankedPlayer : ranking)
        {
            if (player.id == rankedPlayer.id)
            {
                player.points = rankedPlayer.points;
                break;
            }
        }
    }

    sendPlayersToClients();

    startNextQuestion();
}


void MainWindow::sendQuestionToPlayers(const Question& question)
{
    QJsonObject object;

    object["type"] = "question";
    object["id"] = question.id;
    object["round"] = gameManager.roundNumber();
    object["totalQuestions"] = questionCount;
    object["category"] = question.category;
    object["text"] = question.text;

    QJsonArray answers;

    for (const QString& answer : question.answers)
    {
        answers.append(answer);
    }

    object["answers"] = answers;

    server.sendToAll(
        NetworkMessage::serialize(object)
        );
    qDebug() << "HOST: Wysylam pytanie:"
             << question.text;
}

void MainWindow::updateRanking()
{
    rankingWindow.clearRanking();

    QList<Player> ranking = gameManager.getRanking();

    for (int i = 0; i < ranking.size(); i++)
    {
        rankingWindow.addPlayer(
            i + 1,
            ranking[i].name,
            ranking[i].points
            );
    }

    gameWindow.hide();
    rankingWindow.show();
}