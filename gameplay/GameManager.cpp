#include "GameManager.h"
#include <QRandomGenerator>

GameManager::GameManager() = default;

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
    m_categoryVotes.remove(playerId);
}

void GameManager::startGame(const QList<Player>& players, int totalQuestions) {
    m_questionManager.reset();
    m_scoreManager.setPlayers(players);
    m_scoreManager.resetScores();

    m_running = true;
    m_roundNumber = 0;
    m_totalQuestions = (totalQuestions > 0) ? totalQuestions : 0;
    m_currentQuestion = Question{};
    m_answeredPlayers.clear();

    m_votingActive = false;
    m_votingCategories.clear();
    m_categoryVotes.clear();
    m_selectedCategory.clear();
}

void GameManager::endGame() {
    m_running = false;
    m_votingActive = false;
    m_categoryVotes.clear();
}

bool GameManager::isGameRunning() const {
    return m_running;
}

bool GameManager::canStartAnotherRound() const {
    if (!m_running || !m_questionManager.hasMoreQuestions()) {
        return false;
    }
    if (m_totalQuestions > 0 && m_roundNumber >= m_totalQuestions) {
        return false;
    }
    return true;
}

bool GameManager::startCategoryVoting(const QStringList& candidateCategories) {
    if (!canStartAnotherRound()) {
        m_votingActive = false;
        m_votingCategories.clear();
        m_categoryVotes.clear();
        return false;
    }

    QStringList pool = m_questionManager.availableCategories(candidateCategories);
    m_categoryVotes.clear();

    if (pool.isEmpty()) {
        m_votingActive = false;
        m_votingCategories.clear();
        return false;
    }

    for (int i = pool.size() - 1; i > 0; --i) {
        const int j = QRandomGenerator::global()->bounded(i + 1);
        pool.swapItemsAt(i, j);
    }

    const int count = qMin(CATEGORY_VOTE_POOL_SIZE, pool.size());
    m_votingCategories = pool.mid(0, count);
    m_votingActive = true;
    return true;
}

bool GameManager::submitCategoryVote(int playerId, const QString& category) {
    if (!m_running || !m_votingActive) {
        return false;
    }
    if (!m_scoreManager.hasPlayer(playerId)) {
        return false;
    }
    if (m_categoryVotes.contains(playerId)) {
        return false;
    }
    if (!m_votingCategories.contains(category)) {
        return false;
    }

    m_categoryVotes.insert(playerId, category);
    return true;
}

QString GameManager::resolveCategoryVoting() {
    QStringList pool = m_questionManager.availableCategories(m_votingCategories);
    if (pool.isEmpty()) {
        m_votingActive = false;
        m_votingCategories.clear();
        m_categoryVotes.clear();
        m_selectedCategory.clear();
        return QString();
    }

    QMap<QString, int> counts;
    for (const QString& cat : pool) {
        counts.insert(cat, 0);
    }

    for (auto it = m_categoryVotes.cbegin(); it != m_categoryVotes.cend(); ++it) {
        if (counts.contains(it.value())) {
            ++counts[it.value()];
        }
    }

    int maxVotes = 0;
    for (auto it = counts.cbegin(); it != counts.cend(); ++it) {
        if (it.value() > maxVotes) {
            maxVotes = it.value();
        }
    }

    QStringList leaders;
    if (maxVotes == 0) {
        leaders = pool;
    } else {
        for (const QString& cat : pool) {
            if (counts.value(cat) == maxVotes) {
                leaders.append(cat);
            }
        }
    }

    const int idx = QRandomGenerator::global()->bounded(leaders.size());
    m_selectedCategory = leaders.at(idx);

    m_votingActive = false;
    m_votingCategories.clear();
    m_categoryVotes.clear();

    return m_selectedCategory;
}

bool GameManager::isCategoryVotingActive() const {
    return m_votingActive;
}

QStringList GameManager::votingCategories() const {
    return m_votingCategories;
}

int GameManager::categoryVotingTimeSeconds() const {
    return CATEGORY_VOTING_SECONDS;
}

bool GameManager::allPlayersVotedCategory() const {
    const int total = m_scoreManager.playerCount();
    return total > 0 && m_categoryVotes.size() >= total;
}

QString GameManager::selectedCategory() const {
    return m_selectedCategory;
}

Question GameManager::startNextRound() {
    if (!canStartAnotherRound()) {
        m_currentQuestion = Question{};
        m_running = false;
        return m_currentQuestion;
    }

    m_currentQuestion = m_questionManager.getNextQuestion();
    if (m_currentQuestion.id != 0) {
        ++m_roundNumber;
        m_answeredPlayers.clear();
    }
    return m_currentQuestion;
}

Question GameManager::startNextRound(const QString& category) {
    if (!canStartAnotherRound()) {
        m_currentQuestion = Question{};
        m_running = false;
        return m_currentQuestion;
    }

    if (category.trimmed().isEmpty() || !m_questionManager.hasMoreQuestions(category)) {
        m_currentQuestion = Question{};
        return m_currentQuestion;
    }

    Question next = m_questionManager.getNextQuestion(category);
    if (next.id == 0) {
        m_currentQuestion = Question{};
        return m_currentQuestion;
    }

    m_selectedCategory = category;
    m_votingActive = false;
    m_categoryVotes.clear();
    m_currentQuestion = next;
    ++m_roundNumber;
    m_answeredPlayers.clear();
    return m_currentQuestion;
}

bool GameManager::submitAnswer(const Answer& answer) {
    if (!m_running || m_currentQuestion.id == 0) {
        return false;
    }
    if (answer.questionId != m_currentQuestion.id) {
        return false;
    }
    if (m_answeredPlayers.contains(answer.playerId)) {
        return false;
    }
    if (!m_scoreManager.hasPlayer(answer.playerId)) {
        return false;
    }

    m_answeredPlayers.insert(answer.playerId);
    m_scoreManager.applyAnswer(answer, m_currentQuestion);
    return true;
}

QList<Player> GameManager::finishRound() {
    return m_scoreManager.getRanking();
}

QList<Player> GameManager::getRanking() const {
    return m_scoreManager.getRanking();
}

const Question& GameManager::currentQuestion() const {
    return m_currentQuestion;
}

int GameManager::roundNumber() const {
    return m_roundNumber;
}

int GameManager::totalQuestions() const {
    return m_totalQuestions;
}

int GameManager::answerTimeSeconds() const {
    return ANSWER_TIME_SECONDS;
}

bool GameManager::hasMoreRounds() const {
    if (!m_questionManager.hasMoreQuestions()) {
        return false;
    }
    if (m_totalQuestions > 0 && m_roundNumber >= m_totalQuestions) {
        return false;
    }
    return true;
}

bool GameManager::allPlayersAnswered() const {
    const int total = m_scoreManager.playerCount();
    return total > 0 && m_answeredPlayers.size() >= total;
}

int GameManager::playerCount() const {
    return m_scoreManager.playerCount();
}