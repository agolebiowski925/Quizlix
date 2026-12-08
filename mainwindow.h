
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include <QString>

#include "interface/createroom.h"
#include "interface/joinroom.h"
#include "interface/lobby.h"
#include "interface/game.h"
#include "interface/ranking.h"

#include "network/server.h"
#include "network/client.h"
#include "network/serverdiscovery.h"

#include "shared/Player.h"

#include "gameplay/GameManager.h"
#include "gameplay/QuestionDatabase.h"

#include "shared/Answer.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onExitButtonClicked();
    void onCreateRoomButtonClicked();
    void onJoinRoomButtonClicked();

    void onJoinRequested(QString nick, QString ip, quint16 port);

private:
    void updateLobby();
    void sendPlayersToClients();
    void leaveRoom();

    void startGame();
    void startNextQuestion();
    void finishCurrentQuestion();
    void sendQuestionToPlayers(const Question& question);
    void updateRanking();

    Ui::MainWindow *ui;

    CreateRoom createRoomWindow;
    JoinRoom joinRoomWindow;
    Lobby lobbyWindow;
    Game gameWindow;
    Ranking rankingWindow;

    Server server;
    Client client;
    ServerDiscovery discovery;

    QList<Player> players;

    QString playerName;

    int myPlayerId = 0;
    int questionCount = 5;

    bool isHost = false;
    bool isInRoom = false;

    GameManager gameManager;

    int currentQuestionId = 0;
};

#endif // MAINWINDOW_H
