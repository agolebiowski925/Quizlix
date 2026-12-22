// Nagłówki i biblioteki standardowe

#include "ScoreManager.h"

#include <algorithm>
#include <cmath>

// Zarządzanie listą graczy i resetowanie punktów

// Podmienia cały skład (nie zeruje punktów z przekazanych obiektów Player).
void ScoreManager::setPlayers(const QList<Player>& players) {
    m_players.clear();

    for (const Player& p : players)
    {
        m_players.insert(p.id, p);
    }
}

// Aktualizuje nazwę istniejącego gracza bez ruszania jego dorobku punktowego.
void ScoreManager::addOrUpdatePlayer(const Player& player) {
    if (m_players.contains(player.id)) {
        Player existing = m_players.value(player.id);
        existing.name = player.name;
        m_players.insert(player.id, existing);
    }
    else {
        m_players.insert(player.id, player);
    }
}

void ScoreManager::removePlayer(int playerId) {
    m_players.remove(playerId);
}

void ScoreManager::resetScores() {
    for (auto it = m_players.begin(); it != m_players.end(); ++it)
    {
        it.value().points = 0;
    }
}

// Sprawdzanie odpowiedzi i przyznawanie punktów

// Wymaga niezerowego ID pytania oraz poprawnego zakresu indeksu odpowiedzi.
bool ScoreManager::checkAnswer(const Answer& answer, const Question& question) const {
    if (question.id == 0 || answer.questionId != question.id) {
        return false;
    }

    if (answer.answerId < 0 || answer.answerId >= question.answers.size()) {
        return false;
    }

    return answer.answerId == question.correctAnswer;
}

// Bonus maleje liniowo od kMaxSpeedBonusPoints (0 ms) do 0 (kAnswerTimeLimitMs).
int ScoreManager::calculatePoints(const Answer& answer, const Question& question) const {
    if (!checkAnswer(answer, question)) {
        return 0;
    }

    // Ujemny czas (np. starsze testy bez pomiaru) traktujemy jak połowę limitu.
    const double effectiveTimeMs = (answer.responseTimeMs < 0)
                                       ? (static_cast<double>(kAnswerTimeLimitMs) / 2.0)
                                       : static_cast<double>(answer.responseTimeMs);

    const double clampedMs = std::clamp(effectiveTimeMs, 0.0, static_cast<double>(kAnswerTimeLimitMs));
    const double speedRatio = (static_cast<double>(kAnswerTimeLimitMs) - clampedMs) /
                              static_cast<double>(kAnswerTimeLimitMs);

    const int speedBonus = static_cast<int>(std::llround(static_cast<double>(kMaxSpeedBonusPoints) * speedRatio));
    return kBasePointsPerCorrectAnswer + speedBonus;
}

void ScoreManager::applyAnswer(const Answer& answer, const Question& question) {
    if (!m_players.contains(answer.playerId)) {
        return;
    }

    const int earned = calculatePoints(answer, question);
    m_players[answer.playerId].points += earned;
}

// Generowanie rankingu i metody pomocnicze

// Deterministyczny tie-breaker po ID zapewnia stabilną kolejność przy remisach.
QList<Player> ScoreManager::getRanking() const {
    QList<Player> list = m_players.values();

    std::sort(list.begin(), list.end(), [](const Player& a, const Player& b) {
                  if (a.points != b.points) {
                      return a.points > b.points;
                  }

                  return a.id < b.id;
              });

    return list;
}

bool ScoreManager::hasPlayer(int playerId) const {
    return m_players.contains(playerId);
}

int ScoreManager::playerCount() const {
    return m_players.size();
}