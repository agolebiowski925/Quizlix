#include "GameManager.h"

GameManager::GameManager() = default;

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

Question GameManager::startNextRound()
{
    if (!m_running || !m_questionManager.hasMoreQuestions()) {
        m_currentQuestion = Question{};
        return m_currentQuestion;
    }

    m_currentQuestion = m_questionManager.getNextQuestion();
    if (m_currentQuestion.id != 0) {
        ++m_roundNumber;
        m_answeredPlayers.clear();
    }
    return m_currentQuestion;
}

bool GameManager::submitAnswer(const Answer& answer)
{
    if (!m_running || m_currentQuestion.id == 0) {
        return false;
    }
    if (answer.questionId != m_currentQuestion.id) {
        return false;
    }
    if (m_answeredPlayers.contains(answer.playerId)) {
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