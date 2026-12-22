#pragma once

// Kontenery Qt i współdzielone modele odpowiedzi, gracza oraz pytania
#include <QList>
#include <QMap>

#include "../shared/Answer.h"
#include "../shared/Player.h"
#include "../shared/Question.h"

// Liczy punkty za odpowiedzi (bazowe + bonus za szybkość) i utrzymuje bieżący ranking graczy.
class ScoreManager {
public:
    static constexpr int kBasePointsPerCorrectAnswer = 50;
    static constexpr int kMaxSpeedBonusPoints = 150;
    static constexpr int kAnswerTimeLimitMs = 20000;

    // --- Zarządzanie listą graczy i stanem punktów ---
    // Podmienia skład meczu; brakujące punkty startowe są normalizowane w implementacji.
    void setPlayers(const QList<Player>& players);
    void addOrUpdatePlayer(const Player& player);
    void removePlayer(int playerId);
    // Zeruje punkty wszystkich graczy bez usuwania ich z meczu.
    void resetScores();
    bool hasPlayer(int playerId) const;
    int playerCount() const;

    // --- Weryfikacja odpowiedzi i naliczanie punktów ---
    bool checkAnswer(const Answer& answer, const Question& question) const;
    // Zwraca 0 przy błędnej odpowiedzi, przekroczonym limicie czasu lub dopasowaniu po ID pytania.
    int calculatePoints(const Answer& answer, const Question& question) const;
    // Dopisuje wyliczone punkty graczowi, jeśli istnieje w m_players.
    void applyAnswer(const Answer& answer, const Question& question);

    // --- Generowanie tabeli wyników ---
    // Zwraca graczy posortowanych malejąco po punktach (z deterministycznym tie-breakerem).
    QList<Player> getRanking() const;

private:
    // Klucz: ID gracza; wartość: aktualny stan uczestnika wraz z punktami.
    QMap<int, Player> m_players;
};