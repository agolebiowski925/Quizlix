// Nagłówki i konstruktor

#include "GameManager.h"
#include <QRandomGenerator>

GameManager::GameManager() = default;

// Konfiguracja pytań i zarządzanie graczami

void GameManager::setQuestions(const QList<Question>& questions) {
    m_questionManager.loadQuestions(questions);
}

void GameManager::addPlayer(const Player& player) {
    m_scoreManager.addOrUpdatePlayer(player);
    m_disconnectedInRound.remove(player.id);
}

void GameManager::removePlayer(int playerId) {
    m_scoreManager.removePlayer(playerId);
    m_answeredPlayers.remove(playerId);
    m_roundAnswers.remove(playerId);
    m_categoryVotes.remove(playerId);
    m_chosenTricksBySource.remove(playerId);
    m_disconnectedInRound.insert(playerId);

    // Czyści zagrywki wycelowane w gracza, który odpadł, żeby nie zostawały martwe cele.
    for (auto it = m_chosenTricksBySource.begin(); it != m_chosenTricksBySource.end(); ) {
        if (it.value().targetPlayerId == playerId) {
            it = m_chosenTricksBySource.erase(it);
        } else {
            ++it;
        }
    }

    // Brak aktywnych graczy kończy mecz, żeby nie zawiesić cyklu rund.
    if (m_running && m_scoreManager.playerCount() == 0) {
        endGame();
    }
}

void GameManager::startGame(const QList<Player>& players, int totalQuestions) {
    m_questionManager.reset();
    m_scoreManager.setPlayers(players);
    m_scoreManager.resetScores();

    m_running = !players.isEmpty();
    m_phase = RoundPhase::Idle;
    m_roundNumber = 0;
    m_totalQuestions = (totalQuestions > 0) ? totalQuestions : 0;
    m_currentQuestion = Question{};
    m_answeredPlayers.clear();
    m_roundAnswers.clear();
    m_disconnectedInRound.clear();
    m_lastRoundSummary = RoundSummary{};

    m_gameCorrectCounts.clear();
    m_gameWrongCounts.clear();
    m_lastGameSummary = GameSummary{};

    m_votingActive = false;
    m_votingCategories.clear();
    m_categoryVotes.clear();
    m_selectedCategory.clear();

    resetCounters();
    clearRoundTricks();
}

void GameManager::restartGame(int totalQuestions) {
    const QList<Player> currentPlayers = m_scoreManager.getRanking();
    const int nextTotal = (totalQuestions >= 0) ? totalQuestions : m_totalQuestions;
    startGame(currentPlayers, nextTotal);
}

void GameManager::finalizeGameSummary() {
    GameSummary summary;
    summary.roundsPlayed = m_roundNumber;
    summary.totalQuestionsConfigured = m_totalQuestions;
    summary.finalRanking = m_scoreManager.getRanking();
    summary.correctAnswersByPlayer = m_gameCorrectCounts;
    summary.wrongAnswersByPlayer = m_gameWrongCounts;

    // Ranking jest posortowany malejąco po punktach, więc liderzy są na początku listy.
    if (!summary.finalRanking.isEmpty()) {
        const int topPoints = summary.finalRanking.first().points;
        for (const Player& p : summary.finalRanking) {
            if (p.points == topPoints) {
                summary.winners.append(p);
            } else {
                break;
            }
        }
        summary.isTie = summary.winners.size() > 1;
    }

    m_lastGameSummary = summary;
}

void GameManager::endGame() {
    m_running = false;
    m_votingActive = false;
    m_trickSelectionActive = false;
    m_categoryVotes.clear();
    clearRoundTricks();
    m_currentQuestion = Question{};
    finalizeGameSummary();
    m_phase = (m_roundNumber > 0) ? RoundPhase::GameFinished : RoundPhase::Idle;
}

bool GameManager::isGameRunning() const {
    return m_running;
}

GameManager::RoundPhase GameManager::roundPhase() const {
    return m_phase;
}

bool GameManager::isGameFinished() const {
    return !m_running && (m_phase == RoundPhase::GameFinished || m_roundNumber > 0);
}

bool GameManager::canStartAnotherRound() const {
    if (!m_running || m_scoreManager.playerCount() == 0 || !m_questionManager.hasMoreQuestions()) {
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
        m_counterAcceptedInRound = false;
        m_counterPlayerId = 0;
        m_counterCategory.clear();
        return false;
    }

    clearRoundTricks();
    QStringList pool = m_questionManager.availableCategories(candidateCategories);
    m_categoryVotes.clear();
    m_counterAcceptedInRound = false;
    m_counterPlayerId = 0;
    m_counterCategory.clear();

    if (pool.isEmpty()) {
        m_votingActive = false;
        m_votingCategories.clear();
        return false;
    }

    // Fisher-Yates, żeby pula głosowania nie powtarzała tej samej kolejności kategorii.
    for (int i = pool.size() - 1; i > 0; --i) {
        const int j = QRandomGenerator::global()->bounded(i + 1);
        pool.swapItemsAt(i, j);
    }

    const int count = qMin(CATEGORY_VOTE_POOL_SIZE, pool.size());
    m_votingCategories = pool.mid(0, count);
    m_votingActive = true;
    m_phase = RoundPhase::CategoryVoting;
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

bool GameManager::canUseCounter(int playerId) const {
    if (!m_running || !m_votingActive) {
        return false;
    }
    if (m_counterAcceptedInRound) {
        return false;
    }
    if (!m_scoreManager.hasPlayer(playerId)) {
        return false;
    }
    if (m_usedCounterPlayers.contains(playerId)) {
        return false;
    }
    if (!m_categoryVotes.contains(playerId)) {
        return false;
    }

    const QString votedCat = m_categoryVotes.value(playerId);
    return m_votingCategories.contains(votedCat) && m_questionManager.hasMoreQuestions(votedCat);
}

bool GameManager::isCounterValid(int playerId, const QString& category) const {
    if (!canUseCounter(playerId)) {
        return false;
    }

    const QString votedCat = m_categoryVotes.value(playerId);
    if (!category.isEmpty() && category != votedCat) {
        return false;
    }
    return true;
}

bool GameManager::submitCounter(int playerId, const QString& category) {
    return acceptCounter(playerId, category);
}

bool GameManager::acceptCounter(int playerId, const QString& category) {
    if (!isCounterValid(playerId, category)) {
        return false;
    }

    const QString votedCat = m_categoryVotes.value(playerId);
    m_usedCounterPlayers.insert(playerId);
    m_counterAcceptedInRound = true;
    m_counterPlayerId = playerId;
    m_counterCategory = votedCat;
    return true;
}

bool GameManager::hasUsedCounter(int playerId) const {
    return m_usedCounterPlayers.contains(playerId);
}

bool GameManager::isCounterAcceptedInRound() const {
    return m_counterAcceptedInRound;
}

int GameManager::counterPlayerId() const {
    return m_counterPlayerId;
}

QString GameManager::counterCategory() const {
    return m_counterCategory;
}

void GameManager::resetCounters() {
    m_usedCounterPlayers.clear();
    m_counterAcceptedInRound = false;
    m_counterPlayerId = 0;
    m_counterCategory.clear();
}

QList<Trick> GameManager::buildTrickCatalog() const {
    return {
        Trick{
            "trick_every_4th_letter",
            "Usunięcie co czwartej litery",
            "Co czwarta litera w odpowiedziach przeciwnika jest ukryta.",
            TrickEffectType::RemoveEveryFourthLetter,
            {{"step", 4}},
            0,
            0
        },
        Trick{
            "trick_multi_click",
            "Kilkukrotne kliknięcie",
            "Przeciwnik musi kliknąć odpowiedź kilka razy, aby ją odkryć.",
            TrickEffectType::MultiClickReveal,
            {{"clicksRequired", 3}},
            0,
            0
        },
        Trick{
            "trick_cover_answer",
            "Zasłonięcie odpowiedzi",
            "Część odpowiedzi przeciwnika zostaje zasłonięta.",
            TrickEffectType::CoverAnswer,
            {{"coveredAnswers", 1}},
            0,
            0
        },
        Trick{
            "trick_fake_delay",
            "Zakłócenie koncentracji",
            "Ekran przeciwnika otrzymuje krótkie ostrzeżenie wizualne na starcie pytania.",
            TrickEffectType::FakeDelayBanner,
            {{"bannerMs", 3000}},
            0,
            0
        }
    };
}

bool GameManager::startTrickSelection() {
    if (!canStartAnotherRound() || m_votingActive) {
        return false;
    }

    m_chosenTricksBySource.clear();
    QList<Trick> catalog = buildTrickCatalog();
    for (int i = catalog.size() - 1; i > 0; --i) {
        const int j = QRandomGenerator::global()->bounded(i + 1);
        catalog.swapItemsAt(i, j);
    }

    const int count = qMin(TRICK_POOL_SIZE, catalog.size());
    m_availableTricks = catalog.mid(0, count);
    m_trickSelectionActive = !m_availableTricks.isEmpty();
    if (m_trickSelectionActive) {
        m_phase = RoundPhase::TrickSelection;
    }
    return m_trickSelectionActive;
}

bool GameManager::isTrickSelectionActive() const {
    return m_trickSelectionActive;
}

QList<Trick> GameManager::availableTricks() const {
    return m_availableTricks;
}

bool GameManager::submitTrickChoice(int playerId, const QString& trickId, int targetPlayerId) {
    if (!m_running || !m_trickSelectionActive) {
        return false;
    }
    if (!m_scoreManager.hasPlayer(playerId) || !m_scoreManager.hasPlayer(targetPlayerId)) {
        return false;
    }
    // Celowanie we własne ID jest zablokowane po stronie logiki, nie tylko w UI.
    if (playerId == targetPlayerId) {
        return false;
    }
    if (m_chosenTricksBySource.contains(playerId)) {
        return false;
    }

    for (const Trick& templateTrick : m_availableTricks) {
        if (templateTrick.id == trickId) {
            Trick chosen = templateTrick;
            chosen.sourcePlayerId = playerId;
            chosen.targetPlayerId = targetPlayerId;
            m_chosenTricksBySource.insert(playerId, chosen);
            return true;
        }
    }
    return false;
}

bool GameManager::hasPlayerSubmittedTrick(int playerId) const {
    return m_chosenTricksBySource.contains(playerId);
}

bool GameManager::allPlayersSubmittedTrick() const {
    const int total = m_scoreManager.playerCount();
    return total > 0 && m_chosenTricksBySource.size() >= total;
}

QList<Trick> GameManager::activeTricksForTarget(int targetPlayerId) const {
    QList<Trick> result;
    if (!m_scoreManager.hasPlayer(targetPlayerId)) {
        return result;
    }
    for (auto it = m_chosenTricksBySource.cbegin(); it != m_chosenTricksBySource.cend(); ++it) {
        if (it.value().targetPlayerId == targetPlayerId) {
            result.append(it.value());
        }
    }
    return result;
}

QList<Trick> GameManager::allActiveTricks() const {
    QList<Trick> result;
    for (auto it = m_chosenTricksBySource.cbegin(); it != m_chosenTricksBySource.cend(); ++it) {
        if (m_scoreManager.hasPlayer(it.value().sourcePlayerId) &&
            m_scoreManager.hasPlayer(it.value().targetPlayerId)) {
            result.append(it.value());
        }
    }
    return result;
}

void GameManager::clearRoundTricks() {
    m_trickSelectionActive = false;
    m_availableTricks.clear();
    m_chosenTricksBySource.clear();
}

void GameManager::beginQuestionPhase(const Question& question, const QString& chosenCategory) {
    m_trickSelectionActive = false;
    m_votingActive = false;
    m_categoryVotes.clear();
    if (!chosenCategory.isEmpty()) {
        m_selectedCategory = chosenCategory;
    }
    m_currentQuestion = question;
    ++m_roundNumber;
    m_phase = RoundPhase::QuestionActive;
    m_answeredPlayers.clear();
    m_roundAnswers.clear();
    m_disconnectedInRound.clear();
}

QString GameManager::resolveCategoryVoting() {
    // Zaakceptowana kontra nadpisuje wynik głosowania, o ile kategoria ma jeszcze pytania.
    if (m_counterAcceptedInRound && !m_counterCategory.isEmpty() &&
        m_questionManager.hasMoreQuestions(m_counterCategory)) {
        m_selectedCategory = m_counterCategory;
        m_votingActive = false;
        m_votingCategories.clear();
        m_categoryVotes.clear();
        m_counterAcceptedInRound = false;
        m_counterPlayerId = 0;
        m_counterCategory.clear();
        m_phase = RoundPhase::Idle;
        return m_selectedCategory;
    }

    QStringList pool = m_questionManager.availableCategories(m_votingCategories);
    if (pool.isEmpty()) {
        m_votingActive = false;
        m_votingCategories.clear();
        m_categoryVotes.clear();
        m_counterAcceptedInRound = false;
        m_counterPlayerId = 0;
        m_counterCategory.clear();
        m_selectedCategory.clear();
        m_phase = RoundPhase::Idle;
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

    // Przy remisie lub braku głosów losujemy z liderów, żeby nie faworyzować kolejności z mapy.
    const int idx = QRandomGenerator::global()->bounded(leaders.size());
    m_selectedCategory = leaders.at(idx);

    m_votingActive = false;
    m_votingCategories.clear();
    m_categoryVotes.clear();
    m_counterAcceptedInRound = false;
    m_counterPlayerId = 0;
    m_counterCategory.clear();
    m_phase = RoundPhase::Idle;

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
        endGame();
        return m_currentQuestion;
    }

    Question next = m_questionManager.getNextQuestion();
    if (next.id == 0) {
        m_currentQuestion = Question{};
        return m_currentQuestion;
    }

    beginQuestionPhase(next, next.category);
    return m_currentQuestion;
}

Question GameManager::startNextRound(const QString& category) {
    if (!canStartAnotherRound()) {
        m_currentQuestion = Question{};
        endGame();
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

    beginQuestionPhase(next, category);
    return m_currentQuestion;
}

bool GameManager::submitAnswer(const Answer& answer) {
    if (!m_running || m_currentQuestion.id == 0 || m_trickSelectionActive || m_votingActive) {
        return false;
    }

    // Odpowiedź musi dotyczyć bieżącego pytania.
    if (answer.questionId != m_currentQuestion.id) {
        return false;
    }

    // Duplikat odpowiedzi w tej samej rundzie jest odrzucany.
    if (m_answeredPlayers.contains(answer.playerId)) {
        return false;
    }

    if (answer.answerId < 0 || answer.answerId >= m_currentQuestion.answers.size()) {
        return false;
    }

    if (!m_scoreManager.hasPlayer(answer.playerId)) {
        return false;
    }

    // Limit czasu weryfikujemy po stronie serwera/logiki niezależnie od timera klienta.
    if (answer.responseTimeMs > ANSWER_TIME_SECONDS * 1000) {
        return false;
    }

    Answer recorded = answer;
    if (recorded.answerId < 0 || recorded.answerId >= m_currentQuestion.answers.size()) {
        recorded.answerId = -1;
    }

    m_answeredPlayers.insert(recorded.playerId);
    m_roundAnswers.insert(recorded.playerId, recorded);
    m_scoreManager.applyAnswer(recorded, m_currentQuestion);
    return true;
}

bool GameManager::hasPlayerAnswered(int playerId) const {
    return m_answeredPlayers.contains(playerId);
}

Answer GameManager::playerAnswerInRound(int playerId) const {
    return m_roundAnswers.value(playerId, Answer{});
}

QList<int> GameManager::playersWithoutAnswer() const {
    QList<int> missing;
    for (const Player& p : m_scoreManager.getRanking()) {
        if (!m_answeredPlayers.contains(p.id)) {
            missing.append(p.id);
        }
    }
    for (int disconnectedId : m_disconnectedInRound) {
        if (!missing.contains(disconnectedId)) {
            missing.append(disconnectedId);
        }
    }
    return missing;
}

QList<Player> GameManager::finishRound() {
    RoundSummary summary;
    summary.roundNumber = m_roundNumber;
    summary.questionId = m_currentQuestion.id;
    summary.category = m_currentQuestion.category;
    summary.missingPlayerIds = playersWithoutAnswer();

    for (auto it = m_roundAnswers.cbegin(); it != m_roundAnswers.cend(); ++it) {
        if (it.value().answerId == m_currentQuestion.correctAnswer && m_currentQuestion.correctAnswer >= 0) {
            summary.correctPlayerIds.append(it.key());
            ++m_gameCorrectCounts[it.key()];
        } else {
            summary.wrongPlayerIds.append(it.key());
            ++m_gameWrongCounts[it.key()];
        }
    }

    clearRoundTricks();
    m_currentQuestion = Question{};
    m_phase = RoundPhase::RoundFinished;

    summary.ranking = m_scoreManager.getRanking();
    m_lastRoundSummary = summary;

    // Automatyczne zamknięcie meczu po osiągnięciu limitu lub wyczerpaniu puli.
    if (!hasMoreRounds()) {
        endGame();
    }

    return summary.ranking;
}

const GameManager::RoundSummary& GameManager::lastRoundSummary() const {
    return m_lastRoundSummary;
}

// Odczyt stanu gry i rankingu

QList<Player> GameManager::getRanking() const {
    return m_scoreManager.getRanking();
}

QList<Player> GameManager::finalRanking() const {
    if (!m_lastGameSummary.finalRanking.isEmpty()) {
        return m_lastGameSummary.finalRanking;
    }
    return m_scoreManager.getRanking();
}

QList<Player> GameManager::winners() const {
    return m_lastGameSummary.winners;
}

const GameManager::GameSummary& GameManager::lastGameSummary() const {
    return m_lastGameSummary;
}

const Question& GameManager::currentQuestion() const {
    return m_currentQuestion;
}

int GameManager::roundNumber() const
{
    return m_roundNumber;
}

int GameManager::totalQuestions() const {
    return m_totalQuestions;
}

int GameManager::answerTimeSeconds() const {
    return ANSWER_TIME_SECONDS;
}

bool GameManager::hasMoreRounds() const {
    if (m_scoreManager.playerCount() == 0 || !m_questionManager.hasMoreQuestions()) {
        return false;
    }
    if (m_totalQuestions > 0 && m_roundNumber >= m_totalQuestions) {
        return false;
    }
    return true;
}

bool GameManager::hasMoreRounds(const QString& category) const {
    return m_questionManager.hasMoreQuestions(category);
}

bool GameManager::allPlayersAnswered() const {
    const int total = m_scoreManager.playerCount();
    return total > 0 && m_answeredPlayers.size() >= total;
}

int GameManager::playerCount() const {
    return m_scoreManager.playerCount();
}