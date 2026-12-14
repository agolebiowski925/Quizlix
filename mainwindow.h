#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// ============================================================================
// BIBLIOTEKI QT I WŁASNE NAGŁÓWKI
// ============================================================================

#include <QMainWindow>
#include <QList>
#include <QMap>
#include <QHash>
#include <QSet>
#include <QTimer>
#include <QJsonObject>

// Okna interfejsu użytkownika
#include "interface/createroom.h"
#include "interface/joinroom.h"
#include "interface/lobby.h"
#include "interface/game.h"
#include "interface/ranking.h"
#include "categoryvote.h"
#include "playselection.h"
#include "opponentselection.h"
#include "roundresults.h"

// Moduły sieciowe (serwer, klient, wykrywanie w sieci lokalnej)
#include "network/server.h"
#include "network/client.h"
#include "network/serverdiscovery.h"

// Logika rozgrywki i struktury danych
#include "shared/Player.h"
#include "shared/Answer.h"
#include "gameplay/GameManager.h"
#include "gameplay/QuestionDatabase.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// ============================================================================
// KLASA GŁÓWNEGO OKNA APLIKACJI (ZARZĄDZA NAWIGACJĄ, SIECIĄ I STANEM GRY)
// ============================================================================

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    // --- Obsługa przycisków menu głównego i łączenia z pokojem ---
    void onExitButtonClicked();
    void onCreateRoomButtonClicked();
    void onJoinRoomButtonClicked();
    void onJoinRequested(QString nick);
    void onServerFound(QHostAddress address, quint16 port, QString roomName);

private:
    // --- Zarządzanie pokojem i komunikacją sieciową ---
    void updateLobby();
    void sendPlayersToClients();
    void sendToClients(const QJsonObject& object);
    void leaveRoom();

    // --- Przebieg rozgrywki (wykonywane po stronie hosta) ---
    void startGame();
    void startCategoryVote();
    void updateCategoryVoteDisplay();
    void resolveCategoryVote();
    void startNextQuestion(const QString& category);
    void finishCurrentQuestion();
    void sendQuestionToPlayers(const Question& question);
    void updateRanking(bool finalRanking = false);

    // ========================================================================
    // POLA KLASY (ZMIENNE STANU I OBIEKTY)
    // ========================================================================

    // --- Interfejs użytkownika (widoki) ---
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

    // --- Komunikacja sieciowa ---
    Server server;
    Client client;
    ServerDiscovery discovery;

    // --- Dane graczy i status w pokoju ---
    QList<Player> players;
    QString playerName;
    int myPlayerId = 0;
    int questionCount = 5;
    bool isHost = false;
    bool isInRoom = false;
    bool questionActive = false;
    bool hasSubmittedAnswer = false;
    bool waitingForServer = false;

    // --- Logika gry, baza pytań i głosowanie ---
    GameManager gameManager;
    QList<Question> allQuestions;
    QStringList categories;
    QMap<QString, QString> categoryNames;
    QHash<int, QString> votes;
    QHash<int, bool> answeredCorrectly;
    QString currentCategory;
    int currentQuestionId = 0;

    // --- Timery odliczające czas rundy i głosowania ---
    int secondsRemaining = 20;
    QTimer questionTimer;
    QTimer voteTimer;
    QTimer voteDisplayTimer;
};

#endif // MAINWINDOW_H