#pragma once

// ============================================================================
// BIBLIOTEKI QT I WSPÓŁDZIELONE STRUKTURY DANYCH
// ============================================================================

#include <QList>
#include <QMap>

#include "../shared/Answer.h"
#include "../shared/Player.h"
#include "../shared/Question.h"

// ============================================================================
// KLASA SCOREMANAGER (ZARZĄDZA PUNKTACJĄ GRACZY, WERYFIKACJĄ I RANKINGIEM)
// ============================================================================

class ScoreManager {
public:
    static constexpr int kBasePointsPerCorrectAnswer = 50;
    static constexpr int kMaxSpeedBonusPoints = 150;
    static constexpr int kAnswerTimeLimitMs = 20000;

    // --- Zarządzanie listą graczy i stanem punktów ---
    void setPlayers(const QList<Player>& players);
    void addOrUpdatePlayer(const Player& player);
    void removePlayer(int playerId);
    void resetScores();
    bool hasPlayer(int playerId) const;
    int playerCount() const;

    // --- Weryfikacja odpowiedzi i naliczanie punktów ---
    bool checkAnswer(const Answer& answer, const Question& question) const;
    int calculatePoints(const Answer& answer, const Question& question) const;
    void applyAnswer(const Answer& answer, const Question& question);

    // --- Generowanie tabeli wyników ---
    QList<Player> getRanking() const;

private:
    // Mapa przechowująca dane i punkty graczy (klucz: ID gracza, wartość: obiekt Player)
    QMap<int, Player> m_players;
};