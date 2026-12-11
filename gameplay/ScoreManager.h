#pragma once

#include <QList>
#include <QMap>
#include "../shared/Answer.h"
#include "../shared/Player.h"
#include "../shared/Question.h"

class ScoreManager {
public:
    static constexpr int kBasePointsPerCorrectAnswer = 50;
    static constexpr int kMaxSpeedBonusPoints = 150;
    static constexpr int kAnswerTimeLimitMs = 20000;

    void setPlayers(const QList<Player>& players);
    void addOrUpdatePlayer(const Player& player);
    void removePlayer(int playerId);
    void resetScores();
    bool hasPlayer(int playerId) const;
    int playerCount() const;
    bool checkAnswer(const Answer& answer, const Question& question) const;
    int calculatePoints(const Answer& answer, const Question& question) const;
    void applyAnswer(const Answer& answer, const Question& question);

    QList<Player> getRanking() const;

private:
    QMap<int, Player> m_players;
};