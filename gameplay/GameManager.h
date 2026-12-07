#pragma once

#include <QList>
#include <QSet>
#include "QuestionManager.h"
#include "ScoreManager.h"
#include "../shared/Answer.h"
#include "../shared/Player.h"
#include "../shared/Question.h"

class GameManager {
public:
    GameManager();

    void startGame(const QList<Player>& players);
    void endGame();
    void setQuestions(const QList<Question>& questions);
    void addPlayer(const Player& player);
    void removePlayer(int playerId);
    bool isGameRunning() const;

    Question startNextRound();
    bool submitAnswer(const Answer& answer);
    QList<Player> finishRound();
    QList<Player> getRanking() const;

    const Question& currentQuestion() const;
    int roundNumber() const;
    bool hasMoreRounds() const;
    bool allPlayersAnswered() const;
    int playerCount() const;

private:
    QuestionManager m_questionManager;
    ScoreManager m_scoreManager;

    bool m_running = false;
    int m_roundNumber = 0;
    Question m_currentQuestion;
    QSet<int> m_answeredPlayers;
};