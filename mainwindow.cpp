#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "network/networkmessage.h"

#include <QDebug>
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonArray>
#include <QInputDialog>
#include <QRandomGenerator>
#include <algorithm>

// ============================================================================
// KONSTRUKTOR I DESTRUKTOR GŁÓWNEGO OKNA
// ============================================================================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // --- Nawigacja w menu głównym ---
    connect(ui->joinRoomButton, &QPushButton::clicked, this, &MainWindow::onJoinRoomButtonClicked);
    connect(ui->createRoomButton, &QPushButton::clicked, this, &MainWindow::onCreateRoomButtonClicked);
    connect(ui->exitButton, &QPushButton::clicked, this, &MainWindow::onExitButtonClicked);

    // --- Powroty z okien podrzędnych do menu głównego ---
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

    // --- Obsługa akcji z lobby i wyszukiwania pokoju ---
    connect(&lobbyWindow, &Lobby::leaveRequested, this, &MainWindow::leaveRoom);
    connect(&lobbyWindow, &Lobby::startRequested, this, &MainWindow::startGame);
    connect(&joinRoomWindow, &JoinRoom::joinRequested, this, &MainWindow::onJoinRequested);
    connect(&discovery, &ServerDiscovery::serverFound, this, &MainWindow::onServerFound);

    // --- Tworzenie nowego pokoju (tryb Hosta) ---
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
        lobbyWindow.show();
    });

    // ========================================================================
    // OBSŁUGA SIECI PO STRONIE KLIENTA (GRACZA)
    // ========================================================================

    // Połączono z serwerem - wysłanie powitania z nickiem
    connect(&client, &Client::connected, this, [this]() {
        QJsonObject join;
        join["type"] = "join";
        join["playerName"] = playerName;

        client.sendMessage(NetworkMessage::serialize(join));

        waitingForServer = false;
        joinRoomWindow.setSearching(false, "Połączono. Oczekiwanie na potwierdzenie hosta...");
    });

    // Odbieranie i interpretacja wiadomości JSON od hosta
    connect(&client, &Client::messageReceived, this, [this](QByteArray message) {
        const QJsonObject object = NetworkMessage::deserialize(message);
        const QString type = object.value("type").toString();

        // 1. Potwierdzenie wejścia do pokoju
        if (type == "welcome") {
            myPlayerId = object.value("playerId").toInt();
            isHost = false;
            isInRoom = true;

            lobbyWindow.setHost(false);
            joinRoomWindow.hide();
            lobbyWindow.show();
        }
        // 2. Aktualizacja listy graczy w lobby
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
        // 3. Prośba o zagłosowanie na kategorię pytania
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
            categoryVoteWindow.setCategories(displayNames);
            categoryVoteWindow.clearTime();

            lobbyWindow.hide();
            gameWindow.hide();
            rankingWindow.hide();

            categoryVoteWindow.show();
        }
        // 4. Otrzymanie nowego pytania i przejście do ekranu gry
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

            gameWindow.setQuestion(
                question,
                object.value("round").toInt(),
                object.value("totalQuestions").toInt()
                );

            gameWindow.setFeedback("Kategoria: " + object.value("categoryName").toString());
            lobbyWindow.hide();
            rankingWindow.hide();
            gameWindow.show();
        }
        // 5. Odświeżenie licznika czasu
        else if (type == "timer") {
            gameWindow.setTimeRemaining(object.value("seconds").toInt());
        }
        // 6. Koniec czasu na pytanie - pokazanie wyników rundy
        else if (type == "question_end") {
            questionActive = false;
            gameWindow.lockAnswers();

            const int correct = object.value("correctAnswer").toInt(-1);
            const QString result = hasSubmittedAnswer
                                       ? (object.value("lastAnswerCorrect").toBool() ? "Dobra odpowiedź!" : "Niepoprawna odpowiedź")
                                       : "Koniec czasu!";

            gameWindow.showResults(
                result,
                object.value("pointsGained").toInt(),
                object.value("totalPoints").toInt()
                );

            if (correct >= 0) {
                gameWindow.setFeedback("Poprawna odpowiedź: " + QString(QChar('A' + correct)));
            }
        }
        // 7. Aktualizacja tabeli wyników (rankingu)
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
                rankingWindow.show();
            }
        }
        // 8. Zakończenie całej gry
        else if (type == "game_over") {
            questionActive = false;
            categoryVoteWindow.lockVoting();
            categoryVoteWindow.hide();
            gameWindow.hide();
            lobbyWindow.hide();
            rankingWindow.show();
        }
        // 9. Zamknięcie pokoju przez hosta
        else if (type == "room_closed") {
            client.disconnectFromServer();
        }
    });

    // Błędy połączenia i rozłączenie klienta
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

    // ========================================================================
    // OBSŁUGA SIECI PO STRONIE SERWERA (HOSTA)
    // ========================================================================

    // Nowy gracz połączył się z hostem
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

    // Gracz opuścił pokój lub stracił połączenie
    connect(&server, &Server::playerDisconnected, this, [this](int playerId) {
        if (!isHost) {
            return;
        }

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

        // Jeśli wszyscy pozostali gracze już odpowiedzieli, kończymy rundę szybciej
        if (questionActive && gameManager.allPlayersAnswered()) {
            finishCurrentQuestion();
        }

        if (isHost && isInRoom && players.isEmpty()) {
            questionTimer.stop();
            voteTimer.stop();
            voteDisplayTimer.stop();
        }
    });

    // Odbieranie głosów i odpowiedzi od klientów
    connect(&server, &Server::messageReceived, this, [this](int playerId, QByteArray message) {
        if (!isHost) {
            return;
        }

        const QJsonObject object = NetworkMessage::deserialize(message);
        const QString type = object.value("type").toString();

        // Głos na kategorię
        if (type == "category_vote" && voteTimer.isActive()) {
            const QString category = object.value("category").toString();

            if (categories.contains(category) && gameManager.hasMoreRounds(category)) {
                votes[playerId] = category;

                updateCategoryVoteDisplay();
            }

            if (votes.size() >= players.size()) {
                resolveCategoryVote();
            }
        }
        // Odpowiedź na pytanie
        else if (type == "answer" && questionActive && questionTimer.isActive()) {
            Answer answer;
            answer.playerId = playerId;
            answer.questionId = object.value("questionId").toInt();
            answer.answerId = object.value("answerId").toInt(-1);

            if (gameManager.submitAnswer(answer)) {
                answeredCorrectly[playerId] = (answer.answerId == gameManager.currentQuestion().correctAnswer);

                if (gameManager.allPlayersAnswered()) {
                    finishCurrentQuestion();
                }
            }
        }
    });

    // ========================================================================
    // INTERFEJS GRY, TIMERY I RANKING
    // ========================================================================

    // Kliknięcie odpowiedzi przez gracza w oknie gry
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

    // Odliczanie czasu na odpowiedź (co 1 sekundę)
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

    // Timer limitu czasu na głosowanie na kategorię
    voteTimer.setSingleShot(true);
    connect(&voteTimer, &QTimer::timeout, this, &MainWindow::resolveCategoryVote);

    voteDisplayTimer.setInterval(100);

    connect(&voteDisplayTimer, &QTimer::timeout, this, [this]() {
        if (!voteTimer.isActive()) {
            voteDisplayTimer.stop();
            return;
        }

        int remaining = (voteTimer.remainingTime() + 999) / 1000;

        if (categoryVoteWindow.isVisible()) {
            categoryVoteWindow.setTimeRemaining(remaining);
        } else {
            gameWindow.setTimeRemaining(remaining);
        }
    });

    // Powrót z ekranu rankingu
    connect(&rankingWindow, &Ranking::backRequested, this, [this]() {
        rankingWindow.hide();
        rankingWindow.clearRanking();

        if (isInRoom) {
            lobbyWindow.show();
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
    connect(&playSelectionWindow, &PlaySelection::playSelected,
            this, [this](int playId)
            {
                QMap<int, QString> testPlayers = {
                    {1, "Kacper"},
                    {2, "Adam"},
                    {3, "Maks"},
                    {4, "Bartek"},
                    {5, "Jakub"}
                };

                opponentSelectionWindow.setOpponents(testPlayers, 1);
                opponentSelectionWindow.setSelectedPlay(playId);
                opponentSelectionWindow.setTimeRemaining(10);

                playSelectionWindow.hide();
                opponentSelectionWindow.show();
            });
    connect(&opponentSelectionWindow,
            &OpponentSelection::opponentSelected,
            this, [](int playerId)
            {
                qDebug() << "Wybrany przeciwnik:" << playerId;
            });
    playSelectionWindow.resetSelection();
    playSelectionWindow.setTimeRemaining(10);
    playSelectionWindow.show();
}

MainWindow::~MainWindow()
{
    questionTimer.stop();
    voteTimer.stop();
    voteDisplayTimer.stop();
    discovery.stop();
    server.stopServer();
    client.disconnectFromServer();
    delete ui;
}

// ============================================================================
// PRZYCISKI MENU I WYSZUKIWANIE POKOJU W SIECI LOKALNEJ
// ============================================================================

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
    joinRoomWindow.setSearching(false);
    joinRoomWindow.show();
}

// Rozpoczęcie szukania hosta po wpisaniu nicku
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

    // Timeout po 8 sekundach, jeśli nie znaleziono pokoju
    QTimer::singleShot(8000, this, [this]() {
        if (waitingForServer) {
            waitingForServer = false;
            discovery.stop();
            joinRoomWindow.setSearching(false, "Nie znaleziono pokoju. Upewnij się, że host jest w tej samej sieci Wi-Fi.");
        }
    });
}

// Automatyczne połączenie po wykryciu serwera w sieci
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

// ============================================================================
// ZARZĄDZANIE LOBBY I KOMUNIKACJA Z KLIENTAMI
// ============================================================================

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

// Wyjście z pokoju (zamyka serwer jeśli wychodzi host, lub rozłącza klienta)
void MainWindow::leaveRoom()
{
    questionTimer.stop();
    voteTimer.stop();
    voteDisplayTimer.stop();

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

// ============================================================================
// LOGIKA PRZEBIEGU GRY (TYLKO HOST)
// ============================================================================

// Inicjalizacja rozgrywki i wczytanie bazy pytań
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

    server.setAcceptingConnections(false);
    gameManager.setQuestions(allQuestions);
    gameManager.startGame(players);

    // Nie nadpisujemy wartości wybranej w oknie tworzenia pokoju.
    lobbyWindow.hide();
    gameWindow.show();
    startCategoryVote();
}

// Wysłanie listy dostępnych kategorii do głosowania
void MainWindow::startCategoryVote()
{
    if (!isHost || !gameManager.isGameRunning()) {
        return;
    }

    QStringList available;
    for (const QString& category : categories) {
        if (gameManager.hasMoreRounds(category)) {
            available.append(category);
        }
    }

    // Zakończenie gry, jeśli wyczerpano pytania lub osiągnięto limit rund
    if (available.isEmpty() || gameManager.roundNumber() >= questionCount) {
        gameManager.endGame();
        updateRanking(true);
        return;
    }

    votes.clear();

    QJsonObject request;
    request["type"] = "category_vote_request";

    QJsonArray options;
    QStringList displayNames;
    for (const QString& id : available) {
        QJsonObject item;
        item["id"] = id;
        item["name"] = categoryNames.value(id, id);
        options.append(item);
        displayNames.append(categoryNames.value(id, id));
    }

    request["categories"] = options;
    sendToClients(request);

    voteTimer.start(20000);
    voteDisplayTimer.start();

    gameWindow.clearQuestion();
    gameWindow.lockAnswers();

    if (displayNames.size() <= 4) {
        categoryVoteWindow.setHost(true);
        categoryVoteWindow.setCategories(displayNames);
        categoryVoteWindow.setTimeRemaining(20);
        updateCategoryVoteDisplay();

        lobbyWindow.hide();
        gameWindow.hide();
        rankingWindow.hide();

        categoryVoteWindow.show();
    } else {
        categoryVoteWindow.hide();

        gameWindow.setFeedback("Gracze wybierają kategorię następnego pytania...");

        gameWindow.setTimeRemaining(20);
        gameWindow.show();
    }
}

void MainWindow::updateCategoryVoteDisplay() {
    if (!isHost || !voteTimer.isActive()) {
        return;
    }

    QMap<QString, int> counts;

    for (auto it = votes.cbegin(); it != votes.cend(); ++it) {
        QString categoryId = it.value();
        QString categoryName = categoryNames.value(categoryId, categoryId);

        counts[categoryName]++;
    }

    categoryVoteWindow.setVoteCounts(counts,votes.size(),players.size());
}

// Zliczenie głosów na kategorię (z losowaniem przy remisie lub braku głosów)
void MainWindow::resolveCategoryVote()
{
    if (!isHost || !gameManager.isGameRunning()) {
        return;
    }

    voteTimer.stop();
    voteDisplayTimer.stop();
    categoryVoteWindow.setTimeRemaining(0);
    categoryVoteWindow.lockVoting();

    QHash<QString, int> counts;
    for (auto it = votes.cbegin(); it != votes.cend(); ++it) {
        counts[it.value()]++;
    }

    int maxVotes = 0;
    QStringList tied;

    for (auto it = counts.cbegin(); it != counts.cend(); ++it) {
        if (it.value() > maxVotes) {
            maxVotes = it.value();
            tied = {it.key()};
        } else if (it.value() == maxVotes) {
            tied.append(it.key());
        }
    }

    // Jeśli nikt nie zagłosował, bierzemy pod uwagę wszystkie dostępne kategorie
    if (tied.isEmpty()) {
        for (const QString& category : categories) {
            if (gameManager.hasMoreRounds(category)) {
                tied.append(category);
            }
        }
    }

    if (tied.isEmpty()) {
        gameManager.endGame();
        updateRanking(true);
        return;
    }

    const QString selected = tied.at(QRandomGenerator::global()->bounded(tied.size()));
    startNextQuestion(selected);
}

// Rozpoczęcie rundy z wylosowanym pytaniem z wybranej kategorii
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
    secondsRemaining = 20;

    categoryVoteWindow.hide();

    gameWindow.setQuestion(question, gameManager.roundNumber(), questionCount);
    gameWindow.setFeedback("Kategoria: " + categoryNames.value(category, category));
    gameWindow.setTimeRemaining(secondsRemaining);
    gameWindow.lockAnswers();

    gameWindow.show();

    sendQuestionToPlayers(question);
    questionTimer.start();
}

// Podsumowanie rundy, przyznanie punktów i przejście dalej
void MainWindow::finishCurrentQuestion()
{
    if (!isHost || !questionActive) {
        return;
    }

    questionActive = false;
    questionTimer.stop();

    const Question question = gameManager.currentQuestion();
    gameWindow.setFeedback(
        "Poprawna odpowiedź: " + QString(QChar('A' + question.correctAnswer))
        );

    // Aktualizacja punktów graczy
    QList<Player> ranking = gameManager.finishRound();
    QHash<int, int> newPoints;

    for (const Player& player : ranking) {
        newPoints.insert(player.id, player.points);
    }

    for (Player& player : players) {
        player.points = newPoints.value(player.id, player.points);
    }

    sendPlayersToClients();

    // Wysłanie spersonalizowanych wyników rundy do każdego gracza
    QJsonObject end;
    end["type"] = "question_end";
    end["correctAnswer"] = question.correctAnswer;

    for (const Player& player : players) {
        QJsonObject personal = end;
        const int gained = answeredCorrectly.value(player.id, false) ? 100 : 0;

        personal["pointsGained"] = gained;
        personal["totalPoints"] = newPoints.value(player.id);
        // Klient dostaje osobny wynik, bez ujawniania odpowiedzi przed końcem rundy.
        personal["lastAnswerCorrect"] = gained > 0;

        server.sendToPlayer(player.id, NetworkMessage::serialize(personal));
    }

    // Wysłanie aktualnego rankingu cząstkowego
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

    // Sprawdzenie czy to było ostatnie pytanie
    if (gameManager.roundNumber() >= questionCount) {
        gameManager.endGame();
        updateRanking(true);
    } else {
        startCategoryVote();
    }
}

// ============================================================================
// FUNKCJE POMOCNICZE WYSYŁANIA DANYCH I RANKINGU
// ============================================================================

void MainWindow::sendQuestionToPlayers(const Question& question)
{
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
    sendToClients(object);
}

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
        rankingWindow.show();
    }
}