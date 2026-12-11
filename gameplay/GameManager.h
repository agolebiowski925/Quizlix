#pragma once

#include <QList>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include "QuestionManager.h"
#include "ScoreManager.h"
#include "../shared/Answer.h"
#include "../shared/Player.h"
#include "../shared/Question.h"

class GameManager {
public:
    static constexpr int CATEGORY_VOTE_POOL_SIZE = 4;
    static constexpr int CATEGORY_VOTING_SECONDS = 15;
    static constexpr int ANSWER_TIME_SECONDS = 20;

    GameManager();

    // totalQuestions <= 0 oznacza brak sztywnego limitu pytań/rund
    void startGame(const QList<Player>& players, int totalQuestions = 0);
    void endGame();
    void setQuestions(const QList<Question>& questions);
    void addPlayer(const Player& player);
    void removePlayer(int playerId);
    bool isGameRunning() const;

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

    // --- Cykl rundy i odpowiedzi (limit 20s na odpowiedź) ---
    Question startNextRound();
    Question startNextRound(const QString& category);
    bool submitAnswer(const Answer& answer);
    QList<Player> finishRound();
    QList<Player> getRanking() const;

    const Question& currentQuestion() const;
    int roundNumber() const;
    int totalQuestions() const;
    int answerTimeSeconds() const;
    bool hasMoreRounds() const;
    bool allPlayersAnswered() const;
    int playerCount() const;

private:
    bool canStartAnotherRound() const;

    QuestionManager m_questionManager;
    ScoreManager m_scoreManager;

    bool m_running = false;
    int m_roundNumber = 0;
    int m_totalQuestions = 0;
    Question m_currentQuestion;
    QSet<int> m_answeredPlayers;

    bool m_votingActive = false;
    QStringList m_votingCategories;
    QMap<int, QString> m_categoryVotes;
    QString m_selectedCategory;

    QSet<int> m_usedCounterPlayers;
    bool m_counterAcceptedInRound = false;
    int m_counterPlayerId = 0;
    QString m_counterCategory;
};