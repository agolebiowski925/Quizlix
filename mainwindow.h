#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include <QMap>
#include <QHash>
#include <QSet>
#include <QTimer>
#include <QElapsedTimer>
#include <QJsonObject>

// Okna aplikacji
#include "interface/createroom.h"
#include "interface/joinroom.h"
#include "interface/lobby.h"
#include "interface/game.h"
#include "interface/ranking.h"
#include "interface/categoryvote.h"
#include "interface/playselection.h"
#include "interface/opponentselection.h"
#include "interface/roundresults.h"

// Sieć
#include "network/server.h"
#include "network/client.h"
#include "network/serverdiscovery.h"

// Logika gry
#include "shared/Player.h"
#include "shared/Answer.h"
#include "gameplay/GameManager.h"
#include "gameplay/QuestionDatabase.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    // Menu i dołączanie do pokoju
    void onExitButtonClicked();
    void onCreateRoomButtonClicked();
    void onJoinRoomButtonClicked();
    void onJoinRequested(QString nick);
    void onServerFound(QHostAddress address, quint16 port, QString roomName);

private:
    // Pokój i komunikacja
    void updateLobby();
    void sendPlayersToClients();
    void sendToClients(const QJsonObject& object);
    void leaveRoom();

    // Przebieg gry
    void startGame();
    void startCategoryVote();
    void updateCategoryVoteDisplay();
    void resolveCategoryVote();
    void startTrickSelection();
    void finishTrickSelection();
    void startNextQuestion(const QString& category);
    void finishCurrentQuestion();
    void sendQuestionToPlayers(const Question& question);
    void updateRanking(bool finalRanking = false);

    // Okna
    Ui::MainWindow *ui;
    CreateRoom createRoomWindow;
    JoinRoom joinRoomWindow;
    Lobby lobbyWindow;
    Game gameWindow;
    Ranking rankingWindow;
    CategoryVote categoryVoteWindow;
    QMap<QString, QString> categoryIdByName;
    PlaySelection playSelectionWindow;
    OpponentSelection opponentSelectionWindow;
    RoundResults roundResultsWindow;

    // Obiekty sieciowe
    Server server;
    Client client;
    ServerDiscovery discovery;

    // Gracze i pokój
    QList<Player> players;
    QString playerName;
    int myPlayerId = 0;
    int questionCount = 5;
    bool isHost = false;
    bool isInRoom = false;
    bool questionActive = false;
    bool hasSubmittedAnswer = false;
    bool waitingForServer = false;

    // Dane gry
    GameManager gameManager;
    QList<Question> allQuestions;
    QStringList categories;
    QMap<QString, QString> categoryNames;
    QHash<int, QString> votes;
    QHash<int, bool> answeredCorrectly;
    QString currentCategory;
    int currentQuestionId = 0;

    // Timery
    int secondsRemaining = 20;
    QTimer questionTimer;
    QTimer voteTimer;
    QTimer voteDisplayTimer;
    QTimer trickTimer;
    QTimer trickDisplayTimer;
    QTimer resultsTimer;
    QTimer roundResultsSwitchTimer;
    QElapsedTimer answerElapsed;
    QList<Trick> offeredTricks;
    QString pendingTrickId;
};

#endif // MAINWINDOW_H
