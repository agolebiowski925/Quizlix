
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "interface/responsiveui.h"
#include "network/networkmessage.h"

#include <QDebug>
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonArray>
#include <QInputDialog>
#include <QRandomGenerator>
#include <QElapsedTimer>
#include <algorithm>

// Konstruktor i destruktor

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ResponsiveUi::install(this);

    // Przyciski menu
    connect(ui->joinRoomButton, &QPushButton::clicked, this, &MainWindow::onJoinRoomButtonClicked);
    connect(ui->createRoomButton, &QPushButton::clicked, this, &MainWindow::onCreateRoomButtonClicked);
    connect(ui->exitButton, &QPushButton::clicked, this, &MainWindow::onExitButtonClicked);

    // Powrót do menu głównego
    connect(&createRoomWindow, &CreateRoom::backRequested, this, [this]() {
        createRoomWindow.hide();
        show();
    });

    connect(&joinRoomWindow, &JoinRoom::backRequested, this, [this]() {
        waitingForServer = false;
        discovery.stop();
        joinRoomWindow.hide();
        show();
    });

    // Lobby i wyszukiwanie pokoju
    connect(&lobbyWindow, &Lobby::leaveRequested, this, &MainWindow::leaveRoom);
    connect(&lobbyWindow, &Lobby::startRequested, this, &MainWindow::startGame);
    connect(&joinRoomWindow, &JoinRoom::joinRequested, this, &MainWindow::onJoinRequested);
    connect(&discovery, &ServerDiscovery::serverFound, this, &MainWindow::onServerFound);

    // Tworzenie pokoju
    connect(&createRoomWindow, &CreateRoom::createRequested, this, [this](int count) {
        if (isInRoom) {
            return;
        }

        questionCount = count;

        if (!server.startServer(12345)) {
            QMessageBox::critical(this, "Błąd serwera", "Nie udało się uruchomić serwera na porcie 12345.");
            return;
        }

        if (!discovery.startHosting("Pokój Quizlix", 12345)) {
            server.stopServer();
            QMessageBox::critical(this, "Błąd", "Nie udało się uruchomić wykrywania pokoju.");
            return;
        }

        isHost = true;
        isInRoom = true;
        myPlayerId = 0;

        players.clear();
        lobbyWindow.setHost(true);
        lobbyWindow.setPhoneJoinInfo(server.phoneJoinUrl(), server.phoneQrPng());
        updateLobby();

        createRoomWindow.hide();
        lobbyWindow.showMaximized();
    });

    // Obsługa klienta

    connect(&client, &Client::connected, this, [this]() {
        QJsonObject join;
        join["type"] = "join";
        join["playerName"] = playerName;

        client.sendMessage(NetworkMessage::serialize(join));

        waitingForServer = false;
        joinRoomWindow.setSearching(false, "Połączono. Oczekiwanie na potwierdzenie hosta...");
    });

    connect(&client, &Client::messageReceived, this, [this](QByteArray message) {
        const QJsonObject object = NetworkMessage::deserialize(message);
        const QString type = object.value("type").toString();

        if (type == "error") {
            const QString error = object.value("message").toString("Host odrzucił połączenie.");
            waitingForServer = false;
            joinRoomWindow.setSearching(false, error);
            QMessageBox::warning(this, "Nie można dołączyć", error);
            return;
        }

        // Dołączenie do pokoju
        if (type == "welcome") {
            myPlayerId = object.value("playerId").toInt();
            isHost = false;
            isInRoom = true;

            lobbyWindow.setHost(false);
            joinRoomWindow.hide();
            lobbyWindow.showMaximized();
        }
        // Aktualizacja listy graczy
        else if (type == "players") {
            players.clear();

            for (const QJsonValue& value : object.value("players").toArray()) {
                const QJsonObject item = value.toObject();

                Player player;
                player.id = item.value("id").toInt();
                player.name = item.value("name").toString();
                player.points = item.value("points").toInt();

                players.append(player);
            }

            updateLobby();
        }
        // Głosowanie na kategorię
        else if (type == "category_vote_request") {
            QStringList displayNames;
            categoryIdByName.clear();

            const QJsonArray options = object.value("categories").toArray();

            for (const QJsonValue& value : options) {
                const QJsonObject item = value.toObject();
                const QString id = item.value("id").toString();
                const QString name = item.value("name").toString();

                if (!id.isEmpty() && !name.isEmpty()) {
                    displayNames.append(name);
                    categoryIdByName.insert(name, id);
                }
            }

            if (displayNames.isEmpty()) {
                return;
            }

            if (displayNames.size() > 4) {
                bool ok = false;

                QString selected = QInputDialog::getItem(
                    nullptr,
                    "Wybór kategorii",
                    "Wybierz kategorię na tę rundę:",
                    displayNames,
                    0,
                    false,
                    &ok
                    );

                if (ok && categoryIdByName.contains(selected)) {
                    QJsonObject vote;
                    vote["type"] = "category_vote";
                    vote["category"] = categoryIdByName.value(selected);

                    client.sendMessage(NetworkMessage::serialize(vote));
                }

                return;
            }

            categoryVoteWindow.setHost(false);
            categoryVoteWindow.setCounterAvailable(object.value("counterAvailable").toBool(false));
            categoryVoteWindow.setCategories(displayNames);
            categoryVoteWindow.clearTime();

            lobbyWindow.hide();
            gameWindow.hide();
            rankingWindow.hide();

            categoryVoteWindow.showFullScreen();
        }
        else if (type == "counter_result") {
            if (object.value("accepted").toBool()) {
                categoryVoteWindow.confirmCounterUsed();
            } else {
                categoryVoteWindow.rejectCounter(object.value("reason").toString("Nie można użyć kontry."));
            }
        }
        // Dostępne zagrywki
        else if (type == "tactics_available") {
            offeredTricks.clear();

            QStringList names, descriptions;
            const QJsonArray trickArray = object.value("tactics").toArray();

            for (const QJsonValue& value : trickArray) {
                const QJsonObject item = value.toObject();

                Trick trick;
                trick.id = item.value("id").toString();
                trick.name = item.value("name").toString();
                trick.description = item.value("description").toString();

                if (!trick.id.isEmpty()) {
                    offeredTricks.append(trick);
                    names.append(trick.name);
                    descriptions.append(trick.description);
                }
            }

            playSelectionWindow.resetSelection();
            playSelectionWindow.setOptions(names, descriptions);

            lobbyWindow.hide();
            categoryVoteWindow.hide();
            gameWindow.hide();

            playSelectionWindow.showFullScreen();
        }
        // Nowe pytanie
        else if (type == "question") {
            categoryVoteWindow.lockVoting();
            categoryVoteWindow.hide();

            Question question;
            question.id = object.value("id").toInt();
            question.category = object.value("category").toString();
            question.text = object.value("text").toString();

            for (const QJsonValue& value : object.value("answers").toArray()) {
                question.answers.append(value.toString());
            }

            currentQuestionId = question.id;
            hasSubmittedAnswer = false;
            questionActive = true;
            gameWindow.setAnswerTextsVisible(true);

            gameWindow.setQuestion(
                question,
                object.value("round").toInt(),
                object.value("totalQuestions").toInt()
                );

            gameWindow.setQuestionTextVisible(false);
            gameWindow.setFeedback("Kategoria: " + object.value("categoryName").toString());
            gameWindow.resetPlayEffects();

            for (const QJsonValue& effectValue : object.value("effects").toArray()) {
                const QString effect = effectValue.toString();

                if (effect == "hidden_letters") {
                    gameWindow.applyEveryNthLetter(4);
                }
                else if (effect == "multi_click") {
                    gameWindow.applyMultipleClicks(3);
                }
                else if (effect == "cover_answer") {
                    gameWindow.applyCoveredAnswers(2);
                }
                else if (effect == "fake_delay") {
                    gameWindow.showDistraction(3000);
                }
            }

            playSelectionWindow.hide();
            opponentSelectionWindow.hide();
            lobbyWindow.hide();
            rankingWindow.hide();

            gameWindow.showFullScreen();
            gameWindow.showDistraction(3000);

        }
        // Aktualizacja czasu
        else if (type == "timer") {
            const int remaining = object.value("seconds").toInt();

            if (categoryVoteWindow.isVisible()) {
                categoryVoteWindow.setTimeRemaining(remaining);
            }
            else if (playSelectionWindow.isVisible()) {
                playSelectionWindow.setTimeRemaining(remaining);
            }
            else if (opponentSelectionWindow.isVisible()) {
                opponentSelectionWindow.setTimeRemaining(remaining);
            }
            else {
                gameWindow.setTimeRemaining(remaining);
            }
        }
        // Koniec pytania
        else if (type == "question_end") {
            questionActive = false;
            gameWindow.lockAnswers();

            const int correct = object.value("correctAnswer").toInt(-1);
            const bool isCorrect = object.value("lastAnswerCorrect").toBool();
            const bool hasAnswered = object.value("hasAnswered").toBool(hasSubmittedAnswer);

            QString result;

            if (!hasAnswered) {
                result = "Koniec czasu!";
            }
            else if (isCorrect) {
                result = "Poprawna odpowiedź!";
            }
            else {
                result = "Niepoprawna odpowiedź!";
            }

            gameWindow.showResults(
                result,
                object.value("pointsGained").toInt(),
                object.value("totalPoints").toInt()
                );

            if (correct >= 0) {
                gameWindow.setFeedback(
                    "Poprawna odpowiedź: " + QString(QChar('A' + correct))
                    );
            }
        }
        // Aktualizacja rankingu
        else if (type == "ranking") {
            rankingWindow.clearRanking();

            const QJsonArray array = object.value("players").toArray();
            int place = 1;

            for (const QJsonValue& value : array) {
                const QJsonObject item = value.toObject();

                rankingWindow.addPlayer(
                    place++,
                    item.value("name").toString(),
                    item.value("points").toInt()
                    );
            }

            if (object.value("final").toBool()) {
                categoryVoteWindow.lockVoting();
                categoryVoteWindow.hide();
                gameWindow.hide();
                lobbyWindow.hide();
                rankingWindow.showMaximized();
            }
        }
        // Koniec gry
        else if (type == "game_over") {
            questionActive = false;
            categoryVoteWindow.lockVoting();
            categoryVoteWindow.hide();
            gameWindow.hide();
            lobbyWindow.hide();
            rankingWindow.showMaximized();
        }
        // Zamknięcie pokoju
        else if (type == "room_closed") {
            client.disconnectFromServer();
        }
    });

    // Błędy i rozłączenie klienta
    connect(&client, &Client::connectionError, this, [this](QString error) {
        waitingForServer = false;
        joinRoomWindow.setSearching(false, "Nie udało się połączyć: " + error);
        QMessageBox::warning(this, "Błąd połączenia", error);
    });

    connect(&client, &Client::disconnected, this, [this]() {
        if (!isHost && isInRoom) {
            isInRoom = false;
            questionActive = false;

            lobbyWindow.hide();
            gameWindow.hide();
            rankingWindow.hide();
            categoryVoteWindow.lockVoting();
            categoryVoteWindow.hide();
            show();

            QMessageBox::information(this, "Rozłączono", "Połączenie z hostem zostało zakończone.");
        }
    });

    // Obsługa serwera

    connect(&server, &Server::playerConnected, this, [this](Player player) {
        if (!isHost) {
            return;
        }

        players.append(player);

        QJsonObject welcome;
        welcome["type"] = "welcome";
        welcome["playerId"] = player.id;

        server.sendToPlayer(player.id, NetworkMessage::serialize(welcome));

        updateLobby();
        sendPlayersToClients();
    });

    connect(&server, &Server::playerDisconnected, this, [this](int playerId) {
        if (!isHost) {
            return;
        }

        const bool gameWasRunning = gameManager.isGameRunning();

        for (int i = players.size() - 1; i >= 0; --i) {
            if (players.at(i).id == playerId) {
                players.removeAt(i);
            }
        }

        votes.remove(playerId);
        updateCategoryVoteDisplay();
        gameManager.removePlayer(playerId);

        updateLobby();
        sendPlayersToClients();

        // Sprawdzenie, czy można zakończyć etap gry
        if (questionActive && gameManager.allPlayersAnswered()) {
            finishCurrentQuestion();
        }

        if (trickTimer.isActive() && (players.isEmpty() || gameManager.allPlayersSubmittedTrick())) {
            finishTrickSelection();
        }

        if (isHost && isInRoom && players.isEmpty()) {
            questionTimer.stop();
            voteTimer.stop();
            voteDisplayTimer.stop();
            trickTimer.stop();
            trickDisplayTimer.stop();

            if (gameWasRunning || gameManager.roundNumber() > 0) {
                gameManager.endGame();

                QMessageBox::information(
                    &gameWindow,
                    "Koniec gry",
                    "Gracze opuścili grę. Brak graczy – koniec gry."
                    );

                updateRanking(true);
            }
        }
    });

    connect(&server, &Server::messageReceived, this, [this](int playerId, QByteArray message) {
        if (!isHost) {
            return;
        }

        const QJsonObject object = NetworkMessage::deserialize(message);
        const QString type = object.value("type").toString();

        // Głos na kategorię
        if (type == "category_vote" && voteTimer.isActive()) {
            const QString category = object.value("category").toString();

            if (gameManager.submitCategoryVote(playerId, category)) {
                votes[playerId] = category;
                updateCategoryVoteDisplay();
            }

            if (gameManager.allPlayersVotedCategory()) {
                resolveCategoryVote();
            }
        }
        else if (type == "counter_used" && voteTimer.isActive()) {
            const bool accepted = gameManager.submitCounter(playerId);

            QJsonObject result;
            result["type"] = "counter_result";
            result["accepted"] = accepted;
            result["reason"] = accepted
                                   ? "Kontra zaakceptowana!"
                                   : "Kontra jest niedostępna lub została już wykorzystana.";

            server.sendToPlayer(playerId, NetworkMessage::serialize(result));

            if (accepted) {
                resolveCategoryVote();
            }
        }
        else if (type == "tactic_selected" && trickTimer.isActive()) {
            const QString trickId = object.value("tacticId").toString();
            const int targetId = object.value("targetPlayerId").toInt(-1);

            if (gameManager.submitTrickChoice(playerId, trickId, targetId) &&
                gameManager.allPlayersSubmittedTrick()) {
                finishTrickSelection();
            }
        }
        // Odpowiedź na pytanie
        else if (type == "answer" && questionActive && questionTimer.isActive()) {
            Answer answer;
            answer.playerId = playerId;
            answer.questionId = object.value("questionId").toInt();
            answer.answerId = object.value("answerId").toInt(-1);
            answer.responseTimeMs = static_cast<int>(answerElapsed.elapsed());

            if (gameManager.submitAnswer(answer)) {
                answeredCorrectly[playerId] = (answer.answerId == gameManager.currentQuestion().correctAnswer);

                if (gameManager.allPlayersAnswered()) {
                    finishCurrentQuestion();
                }
            }
        }
    });

    // Interfejs gry i timery

    connect(&gameWindow, &Game::answerSelected, this, [this](int answerIndex) {
        if (isHost || !isInRoom || !questionActive || hasSubmittedAnswer) {
            return;
        }

        hasSubmittedAnswer = true;

        QJsonObject answer;
        answer["type"] = "answer";
        answer["questionId"] = currentQuestionId;
        answer["answerId"] = answerIndex;

        client.sendMessage(NetworkMessage::serialize(answer));
        gameWindow.setFeedback("Odpowiedź wysłana!");
    });

    // Wybór zagrywki i przeciwnika
    connect(&playSelectionWindow, &PlaySelection::playSelected, this, [this](int index) {
        if (isHost || !isInRoom || index < 0 || index >= offeredTricks.size()) {
            return;
        }

        pendingTrickId = offeredTricks.at(index).id;

        QMap<int, QString> opponents;

        for (const Player& player : players) {
            opponents.insert(player.id, player.name);
        }

        opponentSelectionWindow.setSelectedPlay(offeredTricks.at(index).name);
        opponentSelectionWindow.setOpponents(opponents, myPlayerId);

        playSelectionWindow.hide();
        opponentSelectionWindow.showFullScreen();
    });

    connect(&opponentSelectionWindow, &OpponentSelection::opponentSelected, this, [this](int targetId) {
        if (isHost || !isInRoom || pendingTrickId.isEmpty()) {
            return;
        }

        QJsonObject choice;
        choice["type"] = "tactic_selected";
        choice["tacticId"] = pendingTrickId;
        choice["targetPlayerId"] = targetId;

        client.sendMessage(NetworkMessage::serialize(choice));

        opponentSelectionWindow.hide();
        gameWindow.setFeedback("Zagrywka wysłana. Oczekiwanie na pozostałych graczy...");
        gameWindow.showFullScreen();

        pendingTrickId.clear();
    });

    connect(&categoryVoteWindow, &CategoryVote::counterRequested, this, [this]() {
        if (isHost || !isInRoom) {
            return;
        }

        QJsonObject counter;
        counter["type"] = "counter_used";

        client.sendMessage(NetworkMessage::serialize(counter));
    });

    trickTimer.setSingleShot(true);
    connect(&trickTimer, &QTimer::timeout, this, &MainWindow::finishTrickSelection);

    trickDisplayTimer.setInterval(1000);
    connect(&trickDisplayTimer, &QTimer::timeout, this, [this]() {
        if (!trickTimer.isActive()) {
            trickDisplayTimer.stop();
            return;
        }

        const int remaining = (trickTimer.remainingTime() + 999) / 1000;

        playSelectionWindow.setTimeRemaining(remaining);
        opponentSelectionWindow.setTimeRemaining(remaining);

        QJsonObject timer;
        timer["type"] = "timer";
        timer["seconds"] = remaining;

        sendToClients(timer);
    });

    // Odliczanie czasu na odpowiedź
    questionTimer.setInterval(1000);
    connect(&questionTimer, &QTimer::timeout, this, [this]() {
        --secondsRemaining;

        if (isHost) {
            QJsonObject timer;
            timer["type"] = "timer";
            timer["seconds"] = secondsRemaining;

            sendToClients(timer);
            gameWindow.setTimeRemaining(secondsRemaining);

            if (secondsRemaining <= 0) {
                finishCurrentQuestion();
            }
        }
    });

    // Czas na głosowanie
    voteTimer.setSingleShot(true);
    connect(&voteTimer, &QTimer::timeout, this, &MainWindow::resolveCategoryVote);

    voteDisplayTimer.setInterval(1000);
    connect(&voteDisplayTimer, &QTimer::timeout, this, [this]() {
        if (!voteTimer.isActive()) {
            voteDisplayTimer.stop();
            return;
        }

        int remaining = (voteTimer.remainingTime() + 999) / 1000;

        if (categoryVoteWindow.isVisible()) {
            categoryVoteWindow.setTimeRemaining(remaining);
        }

        QJsonObject timer;
        timer["type"] = "timer";
        timer["seconds"] = remaining;

        sendToClients(timer);
    });

    // Czas wyświetlania wyników pytania
    resultsTimer.setSingleShot(true);

    connect(&resultsTimer, &QTimer::timeout, this, [this]() {
        roundResultsWindow.hide();
        if (!gameManager.isGameRunning()) {
            updateRanking(true);
        } else {
            startCategoryVote();
        }
    });

    roundResultsSwitchTimer.setSingleShot(true);
    connect(&roundResultsSwitchTimer, &QTimer::timeout, this, [this]() {
        if (!isHost || !isInRoom) {
            return;
        }

        gameWindow.hide();
        roundResultsWindow.setTimeRemaining(5, 5);
        roundResultsWindow.showFullScreen();
    });

    // Powrót z rankingu
    connect(&rankingWindow, &Ranking::backRequested, this, [this]() {
        rankingWindow.hide();
        rankingWindow.clearRanking();

        if (isInRoom) {
            lobbyWindow.showMaximized();
        } else {
            show();
        }
    });

    connect(&categoryVoteWindow, &CategoryVote::categorySelected, this, [this](const QString &category) {
        if (isHost || !isInRoom) {
            return;
        }

        if (!categoryIdByName.contains(category)) {
            return;
        }

        QJsonObject vote;
        vote["type"] = "category_vote";
        vote["category"] = categoryIdByName.value(category);

        client.sendMessage(NetworkMessage::serialize(vote));
    });
}

MainWindow::~MainWindow()
{
    questionTimer.stop();
    voteTimer.stop();
    voteDisplayTimer.stop();
    trickTimer.stop();
    trickDisplayTimer.stop();
    resultsTimer.stop();

    discovery.stop();
    server.stopServer();
    client.disconnectFromServer();

    delete ui;
}

// Przyciski menu

void MainWindow::onExitButtonClicked()
{
    close();
}

void MainWindow::onCreateRoomButtonClicked()
{
    hide();
    createRoomWindow.showMaximized();
}

void MainWindow::onJoinRoomButtonClicked()
{
    hide();
    joinRoomWindow.setSearching(false);
    joinRoomWindow.showMaximized();
}

// Wyszukiwanie pokoju po wpisaniu nicku
void MainWindow::onJoinRequested(QString nick)
{
    playerName = nick;
    waitingForServer = true;
    joinRoomWindow.setSearching(true);

    if (!discovery.startSearching()) {
        waitingForServer = false;
        joinRoomWindow.setSearching(false, "Nie można rozpocząć wyszukiwania pokoju.");
        return;
    }

    // Limit czasu na znalezienie pokoju
    QTimer::singleShot(8000, this, [this]() {
        if (waitingForServer) {
            waitingForServer = false;
            discovery.stop();

            joinRoomWindow.setSearching(
                false,
                "Nie znaleziono pokoju. Upewnij się, że host jest w tej samej sieci Wi-Fi."
                );
        }
    });
}

// Połączenie z wykrytym serwerem
void MainWindow::onServerFound(QHostAddress address, quint16 port, QString roomName)
{
    Q_UNUSED(roomName);

    if (!waitingForServer || isInRoom) {
        return;
    }

    waitingForServer = false;
    discovery.stop();

    client.connectToServer(address.toString(), port);
}

// Lobby i komunikacja z klientami

void MainWindow::updateLobby()
{
    lobbyWindow.setPlayers(players);
}

void MainWindow::sendToClients(const QJsonObject& object)
{
    server.sendToAll(NetworkMessage::serialize(object));
}

void MainWindow::sendPlayersToClients()
{
    QJsonObject object;
    object["type"] = "players";

    QJsonArray array;

    for (const Player& player : players) {
        QJsonObject item;
        item["id"] = player.id;
        item["name"] = player.name;
        item["points"] = player.points;

        array.append(item);
    }

    object["players"] = array;
    sendToClients(object);
}

// Opuszczenie pokoju
void MainWindow::leaveRoom()
{
    questionTimer.stop();
    voteTimer.stop();
    voteDisplayTimer.stop();
    trickTimer.stop();
    trickDisplayTimer.stop();
    resultsTimer.stop();

    if (isHost) {
        server.setAcceptingConnections(true);

        QJsonObject closed;
        closed["type"] = "room_closed";

        sendToClients(closed);

        discovery.stop();
        server.stopServer();
    } else {
        client.disconnectFromServer();
    }

    isHost = false;
    isInRoom = false;
    questionActive = false;
    myPlayerId = 0;

    players.clear();

    lobbyWindow.hide();
    gameWindow.hide();
    rankingWindow.hide();
    categoryVoteWindow.lockVoting();
    categoryVoteWindow.hide();

    show();
}

// Rozgrywka po stronie hosta

void MainWindow::startGame()
{
    if (!isHost) {
        return;
    }

    if (players.isEmpty()) {
        QMessageBox::warning(&lobbyWindow, "Brak graczy", "Do pokoju musi dołączyć przynajmniej jeden gracz.");
        return;
    }

    QString error;

    if (!QuestionDatabase::loadQuestions(allQuestions, categories, categoryNames, error)) {
        QMessageBox::warning(this, "Błąd", "Nie udało się wczytać pytań: " + error);
        return;
    }

    if (questionCount > allQuestions.size()) {
        questionCount = allQuestions.size();

        QMessageBox::information(
            this,
            "Limit pytań",
            QString("Baza zawiera %1 pytań. Liczba rund została ustawiona na %1.").arg(questionCount)
            );
    }

    server.setAcceptingConnections(false);
    gameManager.setQuestions(allQuestions);
    gameManager.startGame(players, questionCount);

    lobbyWindow.hide();
    gameWindow.showFullScreen();

    startCategoryVote();
}

// Rozpoczęcie głosowania na kategorię
void MainWindow::startCategoryVote()
{
    if (!isHost || !gameManager.isGameRunning()) {
        return;
    }

    roundResultsSwitchTimer.stop();
    roundResultsWindow.hide();

    if (gameManager.roundNumber() >= questionCount ||
        !gameManager.startCategoryVoting(categories)) {
        gameManager.endGame();
        updateRanking(true);
        return;
    }

    votes.clear();

    const QStringList available = gameManager.votingCategories();
    QJsonArray options;
    QStringList displayNames;

    for (const QString& id : available) {
        QJsonObject item;
        item["id"] = id;
        item["name"] = categoryNames.value(id, id);

        options.append(item);
        displayNames.append(categoryNames.value(id, id));
    }

    for (const Player& player : players) {
        QJsonObject request;
        request["type"] = "category_vote_request";
        request["categories"] = options;
        request["counterAvailable"] = !gameManager.hasUsedCounter(player.id);

        server.sendToPlayer(player.id, NetworkMessage::serialize(request));
    }

    voteTimer.start(gameManager.categoryVotingTimeSeconds() * 1000);
    voteDisplayTimer.start();

    gameWindow.clearQuestion();
    gameWindow.lockAnswers();

    categoryVoteWindow.setHost(true);
    categoryVoteWindow.setCategories(displayNames);
    categoryVoteWindow.setTimeRemaining(gameManager.categoryVotingTimeSeconds());

    updateCategoryVoteDisplay();

    lobbyWindow.hide();
    gameWindow.hide();
    rankingWindow.hide();
    playSelectionWindow.hide();
    opponentSelectionWindow.hide();

    categoryVoteWindow.showFullScreen();
}

void MainWindow::updateCategoryVoteDisplay()
{
    if (!isHost || !voteTimer.isActive()) {
        return;
    }

    QMap<QString, int> counts;

    for (auto it = votes.cbegin(); it != votes.cend(); ++it) {
        const QString name = categoryNames.value(it.value(), it.value());
        counts[name]++;
    }

    categoryVoteWindow.setVoteCounts(counts, votes.size(), players.size());
}

// Rozstrzygnięcie głosowania
void MainWindow::resolveCategoryVote()
{
    if (!isHost || !gameManager.isGameRunning() || !gameManager.isCategoryVotingActive()) {
        return;
    }

    voteTimer.stop();
    voteDisplayTimer.stop();

    categoryVoteWindow.setTimeRemaining(0);
    categoryVoteWindow.lockVoting();

    const QString selected = gameManager.resolveCategoryVoting();

    if (selected.isEmpty()) {
        gameManager.endGame();
        updateRanking(true);
        return;
    }

    QJsonObject result;
    result["type"] = "category_vote_result";
    result["category"] = selected;
    result["categoryName"] = categoryNames.value(selected, selected);

    sendToClients(result);
    startTrickSelection();
}

// Wybór zagrywki i przeciwnika
void MainWindow::startTrickSelection()
{
    if (!isHost || !gameManager.isGameRunning()) {
        return;
    }

    if (players.size() < 2 || !gameManager.startTrickSelection()) {
        startNextQuestion(gameManager.selectedCategory());
        return;
    }

    offeredTricks = gameManager.availableTricks();

    QJsonArray tactics;

    for (const Trick& trick : offeredTricks) {
        QJsonObject item;
        item["id"] = trick.id;
        item["name"] = trick.name;
        item["description"] = trick.description;

        tactics.append(item);
    }

    QJsonArray playerArray;

    for (const Player& player : players) {
        QJsonObject item;
        item["id"] = player.id;
        item["name"] = player.name;
        item["points"] = player.points;

        playerArray.append(item);
    }

    QJsonObject message;
    message["type"] = "tactics_available";
    message["tactics"] = tactics;
    message["players"] = playerArray;

    sendToClients(message);

    playSelectionWindow.hide();
    opponentSelectionWindow.hide();
    categoryVoteWindow.hide();

    gameWindow.clearQuestion();
    gameWindow.setFeedback("Gracze wybierają zagrywki i cele...");
    gameWindow.showFullScreen();

    trickTimer.start(15000);
    trickDisplayTimer.start();
}

void MainWindow::finishTrickSelection()
{
    if (!isHost || !gameManager.isGameRunning()) {
        return;
    }

    trickTimer.stop();
    trickDisplayTimer.stop();

    playSelectionWindow.hide();
    opponentSelectionWindow.hide();

    startNextQuestion(gameManager.selectedCategory());
}

// Rozpoczęcie pytania
void MainWindow::startNextQuestion(const QString& category)
{
    if (!isHost || !gameManager.isGameRunning()) {
        return;
    }

    Question question = gameManager.startNextRound(category);

    if (question.id == 0) {
        startCategoryVote();
        return;
    }

    currentCategory = category;
    questionActive = true;
    answeredCorrectly.clear();

    secondsRemaining = GameManager::ANSWER_TIME_SECONDS;
    answerElapsed.restart();

    categoryVoteWindow.hide();
    trickTimer.stop();
    trickDisplayTimer.stop();
    playSelectionWindow.hide();
    opponentSelectionWindow.hide();

    gameWindow.setQuestion(question, gameManager.roundNumber(), questionCount);
    gameWindow.setAnswerTextsVisible(false);
    gameWindow.setFeedback("Kategoria: " + categoryNames.value(category, category));
    gameWindow.setTimeRemaining(secondsRemaining);
    gameWindow.lockAnswers();
    gameWindow.showFullScreen();

    sendQuestionToPlayers(question);
    questionTimer.start();
}

// Zakończenie pytania i przyznanie punktów
void MainWindow::finishCurrentQuestion()
{
    if (!isHost || !questionActive) {
        return;
    }

    questionActive = false;
    questionTimer.stop();

    const Question question = gameManager.currentQuestion();

    gameWindow.revealCorrectAnswer(question.correctAnswer);
    roundResultsSwitchTimer.start(5000);

    gameWindow.setFeedback(
        "Poprawna odpowiedź: " + QString(QChar('A' + question.correctAnswer))
        );

    // Zapisanie punktów przed zakończeniem rundy
    QHash<int, int> oldPoints;

    for (const Player& player : players) {
        oldPoints.insert(player.id, player.points);
    }

    QList<Player> ranking = gameManager.finishRound();
    QHash<int, int> newPoints;

    for (const Player& player : ranking) {
        newPoints.insert(player.id, player.points);
    }

    for (Player& player : players) {
        player.points = newPoints.value(player.id, player.points);
    }

    QList<RoundResultRow> roundRows;
    QHash<int, int> positions;

    for (int i = 0; i < ranking.size(); ++i) {
        positions.insert(ranking.at(i).id, i + 1);
    }

    for (const Player& player : ranking) {
        const Answer answer = gameManager.playerAnswerInRound(player.id);
        RoundResultRow row;
        row.playerId = player.id;
        row.playerName = player.name;
        row.answered = answer.answerId >= 0;
        row.correct = row.answered && answer.answerId == question.correctAnswer;
        row.answer = row.answered
                         ? question.answers.value(answer.answerId)
                         : QString();
        row.responseTimeMs = answer.responseTimeMs;
        row.roundPoints = newPoints.value(player.id) - oldPoints.value(player.id);
        row.totalPoints = newPoints.value(player.id);
        row.position = positions.value(player.id);
        roundRows.append(row);
    }

    roundResultsWindow.resetResults();
    roundResultsWindow.setRoundInfo(gameManager.roundNumber(), questionCount);
    roundResultsWindow.setCorrectAnswer(question.answers.value(question.correctAnswer));
    roundResultsWindow.setResults(roundRows);

    sendPlayersToClients();

    // Wysłanie wyników do każdego gracza
    QJsonObject end;
    end["type"] = "question_end";
    end["correctAnswer"] = question.correctAnswer;

    for (const Player& player : players) {
        QJsonObject personal = end;
        const int gained = newPoints.value(player.id) - oldPoints.value(player.id);

        personal["pointsGained"] = gained;
        personal["totalPoints"] = newPoints.value(player.id);
        personal["lastAnswerCorrect"] = answeredCorrectly.value(player.id, false);
        personal["hasAnswered"] = gameManager.playerAnswerInRound(player.id).answerId >= 0;

        server.sendToPlayer(player.id, NetworkMessage::serialize(personal));
    }

    // Aktualizacja rankingu
    QJsonObject rankingMessage;
    rankingMessage["type"] = "ranking";

    QJsonArray array;

    for (const Player& player : ranking) {
        QJsonObject item;
        item["id"] = player.id;
        item["name"] = player.name;
        item["points"] = player.points;

        array.append(item);
    }

    rankingMessage["players"] = array;
    rankingMessage["final"] = false;

    sendToClients(rankingMessage);

    resultsTimer.start(10000);
}

// Wysyłanie pytania i efektów zagrywek

void MainWindow::sendQuestionToPlayers(const Question& question)
{
    for (const Player& player : players) {
        QJsonObject object;
        object["type"] = "question";
        object["id"] = question.id;
        object["round"] = gameManager.roundNumber();
        object["totalQuestions"] = questionCount;
        object["category"] = question.category;
        object["categoryName"] = categoryNames.value(question.category, question.category);
        object["text"] = question.text;

        QJsonArray answers;

        for (const QString& answer : question.answers) {
            answers.append(answer);
        }

        object["answers"] = answers;

        QJsonArray effects;

        for (const Trick& trick : gameManager.activeTricksForTarget(player.id)) {
            switch (trick.effectType) {
            case TrickEffectType::RemoveEveryFourthLetter:
                effects.append("hidden_letters");
                break;

            case TrickEffectType::MultiClickReveal:
                effects.append("multi_click");
                break;

            case TrickEffectType::CoverAnswer:
                effects.append("cover_answer");
                break;

            case TrickEffectType::FakeDelayBanner:
                effects.append("fake_delay");
                break;
            }
        }

        object["effects"] = effects;

        server.sendToPlayer(player.id, NetworkMessage::serialize(object));
    }
}

// Aktualizacja rankingu

void MainWindow::updateRanking(bool finalRanking)
{
    const QList<Player> ranking = gameManager.getRanking();

    rankingWindow.clearRanking();

    QJsonObject message;
    message["type"] = "ranking";
    message["final"] = finalRanking;

    QJsonArray array;
    int place = 1;

    for (const Player& player : ranking) {
        rankingWindow.addPlayer(place++, player.name, player.points);

        QJsonObject item;
        item["id"] = player.id;
        item["name"] = player.name;
        item["points"] = player.points;

        array.append(item);
    }

    message["players"] = array;
    sendToClients(message);

    if (finalRanking) {
        QJsonObject over;
        over["type"] = "game_over";

        sendToClients(over);

        categoryVoteWindow.lockVoting();
        categoryVoteWindow.hide();

        gameWindow.hide();
        lobbyWindow.hide();
        rankingWindow.showMaximized();
    }
}
