// ============================================================================
// NAGŁÓWKI I KONSTRUKTOR
// ============================================================================

#include "GameManager.h"

GameManager::GameManager() = default;

// ============================================================================
// KONFIGURACJA PYTAŃ I ZARZĄDZANIE GRACZAMI
// ============================================================================

void GameManager::setQuestions(const QList<Question>& questions)
{
    m_questionManager.loadQuestions(questions);
}

void GameManager::addPlayer(const Player& player)
{
    m_scoreManager.addOrUpdatePlayer(player);
}

void GameManager::removePlayer(int playerId)
{
    m_scoreManager.removePlayer(playerId);
    m_answeredPlayers.remove(playerId);
}

// ============================================================================
// PRZEBIEG ROZGRYWKI I OBSŁUGA RUND
// ============================================================================

// Rozpoczęcie nowej gry - resetuje pytania, wyniki i stan rund
void GameManager::startGame(const QList<Player>& players)
{
    m_questionManager.reset();
    m_scoreManager.setPlayers(players);
    m_scoreManager.resetScores();

    m_running = true;
    m_roundNumber = 0;
    m_currentQuestion = Question{};
    m_answeredPlayers.clear();
}

void GameManager::endGame()
{
    m_running = false;
}

bool GameManager::isGameRunning() const
{
    return m_running;
}

// Uruchomienie kolejnej rundy bez narzucania konkretnej kategorii
Question GameManager::startNextRound()
{
    return startNextRound(QString());
}

// Pobranie nowego pytania z wybranej kategorii i inkrementacja numeru rundy
Question GameManager::startNextRound(const QString& category)
{
    if (!m_running || !m_questionManager.hasMoreQuestions())
    {
        m_currentQuestion = Question{};
        m_running = false;
        return m_currentQuestion;
    }

    m_currentQuestion = m_questionManager.getNextQuestion(category);

    if (m_currentQuestion.id != 0)
    {
        ++m_roundNumber;
        m_answeredPlayers.clear();
    }

    return m_currentQuestion;
}

// ============================================================================
// WALIDACJA ODPOWIEDZI I PUNKTACJA
// ============================================================================

// Sprawdzenie poprawności zgłoszonej odpowiedzi i przyznanie punktów
bool GameManager::submitAnswer(const Answer& answer)
{
    // 1. Gra musi trwać i pytanie musi być aktywne
    if (!m_running || m_currentQuestion.id == 0)
    {
        return false;
    }

    // 2. Odpowiedź musi dotyczyć bieżącego pytania
    if (answer.questionId != m_currentQuestion.id)
    {
        return false;
    }

    // 3. Gracz nie może odpowiedzieć dwa razy na to samo pytanie
    if (m_answeredPlayers.contains(answer.playerId))
    {
        return false;
    }

    // 4. Indeks odpowiedzi musi mieścić się w zakresie dostępnych opcji
    if (answer.answerId < 0 || answer.answerId >= m_currentQuestion.answers.size())
    {
        return false;
    }

    // 5. Gracz musi znajdować się na liście uczestników
    if (!m_scoreManager.hasPlayer(answer.playerId))
    {
        return false;
    }

    m_answeredPlayers.insert(answer.playerId);
    m_scoreManager.applyAnswer(answer, m_currentQuestion);

    return true;
}

QList<Player> GameManager::finishRound()
{
    return m_scoreManager.getRanking();
}

// ============================================================================
// METODY POMOCNICZE (GETTERY STANU GRY I RANKINGU)
// ============================================================================

QList<Player> GameManager::getRanking() const
{
    return m_scoreManager.getRanking();
}

const Question& GameManager::currentQuestion() const
{
    return m_currentQuestion;
}

int GameManager::roundNumber() const
{
    return m_roundNumber;
}

bool GameManager::hasMoreRounds() const
{
    return m_questionManager.hasMoreQuestions();
}

bool GameManager::hasMoreRounds(const QString& category) const
{
    return m_questionManager.hasMoreQuestions(category);
}

bool GameManager::allPlayersAnswered() const
{
    const int total = m_scoreManager.playerCount();
    return total > 0 && m_answeredPlayers.size() >= total;
}

int GameManager::playerCount() const
{
    return m_scoreManager.playerCount();
}