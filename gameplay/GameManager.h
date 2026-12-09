#pragma once

// ============================================================================
// BIBLIOTEKI QT I WŁASNE NAGŁÓWKI
// ============================================================================

#include <QList>
#include <QSet>

// Menedżery podrzędne (pytań i punktacji)
#include "QuestionManager.h"
#include "ScoreManager.h"

// Współdzielone struktury danych
#include "../shared/Answer.h"
#include "../shared/Player.h"
#include "../shared/Question.h"

// ============================================================================
// KLASA GAMEMANAGER (ZARZĄDZA LOGIKĄ ROZGRYWKI, RUNDAMI I ODPOWIEDZIAMI)
// ============================================================================

class GameManager {
public:
    GameManager();

    // --- Konfiguracja gry i zarządzanie graczami ---
    void startGame(const QList<Player>& players);
    void endGame();
    void setQuestions(const QList<Question>& questions);
    void addPlayer(const Player& player);
    void removePlayer(int playerId);
    bool isGameRunning() const;

    // --- Obsługa rund, odpowiedzi i rankingu ---
    Question startNextRound();
    Question startNextRound(const QString& category);
    bool hasMoreRounds(const QString& category) const;
    bool submitAnswer(const Answer& answer);
    QList<Player> finishRound();
    QList<Player> getRanking() const;

    // --- Metody pomocnicze (gettery stanu gry) ---
    const Question& currentQuestion() const;
    int roundNumber() const;
    bool hasMoreRounds() const;
    bool allPlayersAnswered() const;
    int playerCount() const;

private:
    // --- Menedżery wewnętrzne ---
    QuestionManager m_questionManager;
    ScoreManager m_scoreManager;

    // --- Zmienne stanu aktualnej rozgrywki ---
    bool m_running = false;
    int m_roundNumber = 0;
    Question m_currentQuestion;
    QSet<int> m_answeredPlayers;
};