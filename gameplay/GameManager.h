#pragma once

// ============================================================================
// BIBLIOTEKI QT I WŁASNE NAGŁÓWKI
// ============================================================================

#include <QList>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include "QuestionManager.h"
#include "ScoreManager.h"

// Współdzielone struktury danych
#include "../shared/Answer.h"
#include "../shared/Player.h"
#include "../shared/Question.h"
#include "../shared/Trick.h"

// ============================================================================
// KLASA GAMEMANAGER (ZARZĄDZA LOGIKĄ ROZGRYWKI, RUNDAMI I ODPOWIEDZIAMI)
// ============================================================================

class GameManager {
public:
    enum class RoundPhase {
        Idle,
        CategoryVoting,
        TrickSelection,
        QuestionActive,
        RoundFinished,
        GameFinished
    };

    struct RoundSummary {
        int roundNumber = 0;
        int questionId = 0;
        QString category;
        QList<int> correctPlayerIds;
        QList<int> wrongPlayerIds;
        QList<int> missingPlayerIds;
        QList<Player> ranking;
    };

    struct GameSummary {
        int roundsPlayed = 0;
        int totalQuestionsConfigured = 0;
        QList<Player> finalRanking;
        QList<Player> winners;
        bool isTie = false;
        QMap<int, int> correctAnswersByPlayer;
        QMap<int, int> wrongAnswersByPlayer;
    };

    static constexpr int CATEGORY_VOTE_POOL_SIZE = 4;
    static constexpr int CATEGORY_VOTING_SECONDS = 15;
    static constexpr int ANSWER_TIME_SECONDS = 20;
    static constexpr int TRICK_POOL_SIZE = 3;

    GameManager();

    // totalQuestions <= 0 oznacza brak sztywnego limitu pytań/rund
    void startGame(const QList<Player>& players, int totalQuestions = 0);
    void restartGame(int totalQuestions = -1);
    void endGame();
    void setQuestions(const QList<Question>& questions);
    void addPlayer(const Player& player);
    void removePlayer(int playerId);
    bool isGameRunning() const;
    RoundPhase roundPhase() const;
    bool isGameFinished() const;

    // --- Głosowanie na kategorię (losowane max 4 kategorie, limit 15s) ---
    bool startCategoryVoting(const QStringList& candidateCategories);
    bool submitCategoryVote(int playerId, const QString& category);
    QString resolveCategoryVoting();
    bool isCategoryVotingActive() const;
    QStringList votingCategories() const;
    int categoryVotingTimeSeconds() const;
    bool allPlayersVotedCategory() const;
    QString selectedCategory() const;

    // --- Kontra (max 1 na grę, po oddaniu głosu, przed końcem głosowania) ---
    bool canUseCounter(int playerId) const;
    bool isCounterValid(int playerId, const QString& category = QString()) const;
    bool submitCounter(int playerId, const QString& category = QString());
    bool acceptCounter(int playerId, const QString& category = QString());
    bool hasUsedCounter(int playerId) const;
    bool isCounterAcceptedInRound() const;
    int counterPlayerId() const;
    QString counterCategory() const;
    void resetCounters();

    // --- Zagrywki i cele ---
    bool startTrickSelection();
    bool isTrickSelectionActive() const;
    QList<Trick> availableTricks() const;
    bool submitTrickChoice(int playerId, const QString& trickId, int targetPlayerId);
    bool hasPlayerSubmittedTrick(int playerId) const;
    bool allPlayersSubmittedTrick() const;
    QList<Trick> activeTricksForTarget(int targetPlayerId) const;
    QList<Trick> allActiveTricks() const;
    void clearRoundTricks();

    // --- Cykl rundy i odpowiedzi (limit 20s na odpowiedź) ---
    Question startNextRound();
    Question startNextRound(const QString& category);
    bool submitAnswer(const Answer& answer);
    bool hasPlayerAnswered(int playerId) const;
    Answer playerAnswerInRound(int playerId) const;
    QList<int> playersWithoutAnswer() const;
    QList<Player> finishRound();
    const RoundSummary& lastRoundSummary() const;

    // --- Ranking końcowy i obsługa całej gry ---
    QList<Player> getRanking() const;
    QList<Player> finalRanking() const;
    QList<Player> winners() const;
    const GameSummary& lastGameSummary() const;

    // --- Metody pomocnicze (gettery stanu gry) ---
    const Question& currentQuestion() const;
    int roundNumber() const;
    int totalQuestions() const;
    int answerTimeSeconds() const;
    bool hasMoreRounds() const;
    bool hasMoreRounds(const QString& category) const;
    bool allPlayersAnswered() const;
    int playerCount() const;

private:
    bool canStartAnotherRound() const;
    QList<Trick> buildTrickCatalog() const;
    void beginQuestionPhase(const Question& question, const QString& chosenCategory = QString());
    void finalizeGameSummary();

    QuestionManager m_questionManager;
    ScoreManager m_scoreManager;

    // --- Zmienne stanu aktualnej rozgrywki ---
    bool m_running = false;
    RoundPhase m_phase = RoundPhase::Idle;
    int m_roundNumber = 0;
    int m_totalQuestions = 0;
    Question m_currentQuestion;
    QSet<int> m_answeredPlayers;
    QMap<int, Answer> m_roundAnswers;
    QSet<int> m_disconnectedInRound;
    RoundSummary m_lastRoundSummary;

    QMap<int, int> m_gameCorrectCounts;
    QMap<int, int> m_gameWrongCounts;
    GameSummary m_lastGameSummary;

    bool m_votingActive = false;
    QStringList m_votingCategories;
    QMap<int, QString> m_categoryVotes;
    QString m_selectedCategory;

    QSet<int> m_usedCounterPlayers;
    bool m_counterAcceptedInRound = false;
    int m_counterPlayerId = 0;
    QString m_counterCategory;

    bool m_trickSelectionActive = false;
    QList<Trick> m_availableTricks;
    QMap<int, Trick> m_chosenTricksBySource;
};