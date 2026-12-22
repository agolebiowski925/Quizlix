#pragma once

// Biblioteki Qt oraz moduły wewnętrzne rozgrywki
#include <QList>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include "QuestionManager.h"
#include "ScoreManager.h"

// Współdzielone struktury danych (kontrakt z siecią i UI)
#include "../shared/Answer.h"
#include "../shared/Player.h"
#include "../shared/Question.h"
#include "../shared/Trick.h"

// Główny koordynator meczu: spina przejścia faz, głosowanie, kontry,
// zagrywki, odpowiedzi oraz podsumowania rundy i całej gry.
class GameManager {
public:
    // Kolejność faz wykorzystywana przez sieć i UI do synchronizacji stanu.
    enum class RoundPhase {
        Idle,
        CategoryVoting,
        TrickSelection,
        QuestionActive,
        RoundFinished,
        GameFinished
    };

    // Podsumowanie pojedynczej rundy po finishRound() (kto trafił, kto nie, brakujące ID).
    struct RoundSummary {
        int roundNumber = 0;
        int questionId = 0;
        QString category;
        QList<int> correctPlayerIds;
        QList<int> wrongPlayerIds;
        QList<int> missingPlayerIds;
        QList<Player> ranking;
    };

    // Zbiorcze podsumowanie meczu; przy remisie winners zawiera wszystkich liderów.
    struct GameSummary {
        int roundsPlayed = 0;
        int totalQuestionsConfigured = 0;
        QList<Player> finalRanking;
        QList<Player> winners;
        bool isTie = false;
        QMap<int, int> correctAnswersByPlayer;
        QMap<int, int> wrongAnswersByPlayer;
    };

    static constexpr int CATEGORY_VOTE_POOL_SIZE = 4;
    static constexpr int CATEGORY_VOTING_SECONDS = 15;
    static constexpr int ANSWER_TIME_SECONDS = 20;
    static constexpr int TRICK_POOL_SIZE = 3;

    GameManager();

    // totalQuestions <= 0 oznacza brak sztywnego limitu (koniec po puli lub endGame())
    void startGame(const QList<Player>& players, int totalQuestions = 0);
    // Resetuje punkty i stan rund, zostawiając graczy; totalQuestions < 0 powiela limit
    void restartGame(int totalQuestions = -1);
    // Wymusza zakończenie meczu i buduje ostatnie GameSummary
    void endGame();
    void setQuestions(const QList<Question>& questions);
    void addPlayer(const Player& player);
    // Usuwa gracza z punktacji oraz czyści powiązane z nim zagrywki w bieżącej rundzie
    void removePlayer(int playerId);
    bool isGameRunning() const;
    RoundPhase roundPhase() const;
    bool isGameFinished() const;

    // --- Głosowanie na kategorię (losowane max 4 kategorie, limit 15s) ---
    bool startCategoryVoting(const QStringList& candidateCategories);
    bool submitCategoryVote(int playerId, const QString& category);
    // Rozstrzyga głosowanie (uwzględnia zaakceptowaną kontrę oraz remis/brak głosów)
    QString resolveCategoryVoting();
    bool isCategoryVotingActive() const;
    QStringList votingCategories() const;
    int categoryVotingTimeSeconds() const;
    bool allPlayersVotedCategory() const;
    QString selectedCategory() const;

    // --- Kontra (max 1 na grę, po oddaniu głosu, przed końcem głosowania) ---
    bool canUseCounter(int playerId) const;
    bool isCounterValid(int playerId, const QString& category = QString()) const;
    bool submitCounter(int playerId, const QString& category = QString());
    // Akceptuje pierwszą poprawną kontrę w rundzie i blokuje kolejne próby
    bool acceptCounter(int playerId, const QString& category = QString());
    bool hasUsedCounter(int playerId) const;
    bool isCounterAcceptedInRound() const;
    int counterPlayerId() const;
    QString counterCategory() const;
    void resetCounters();

    // --- Zagrywki i cele (max 1 na gracza w rundzie, bez celowania w siebie) ---
    bool startTrickSelection();
    bool isTrickSelectionActive() const;
    QList<Trick> availableTricks() const;
    bool submitTrickChoice(int playerId, const QString& trickId, int targetPlayerId);
    bool hasPlayerSubmittedTrick(int playerId) const;
    bool allPlayersSubmittedTrick() const;
    QList<Trick> activeTricksForTarget(int targetPlayerId) const;
    QList<Trick> allActiveTricks() const;
    void clearRoundTricks();

    // --- Cykl rundy i odpowiedzi (limit 20s na odpowiedź, bez duplikatów) ---
    Question startNextRound();
    Question startNextRound(const QString& category);
    bool submitAnswer(const Answer& answer);
    bool hasPlayerAnswered(int playerId) const;
    Answer playerAnswerInRound(int playerId) const;
    QList<int> playersWithoutAnswer() const;
    // Zamyka rundę, nalicza punkty i przy osiągnięciu limitu kończy mecz
    QList<Player> finishRound();
    const RoundSummary& lastRoundSummary() const;

    // --- Ranking końcowy i obsługa całej gry ---
    QList<Player> getRanking() const;
    QList<Player> finalRanking() const;
    QList<Player> winners() const;
    // Przed zakończeniem partii może być puste (domyślne pola)
    const GameSummary& lastGameSummary() const;

    // --- Odczyt aktualnego stanu (bez modyfikacji fazy i punktów) ---
    const Question& currentQuestion() const;
    int roundNumber() const;
    int totalQuestions() const;
    int answerTimeSeconds() const;
    bool hasMoreRounds() const;
    bool hasMoreRounds(const QString& category) const;
    bool allPlayersAnswered() const;
    int playerCount() const;

private:
    bool canStartAnotherRound() const;
    QList<Trick> buildTrickCatalog() const;
    void beginQuestionPhase(const Question& question, const QString& chosenCategory = QString());
    void finalizeGameSummary();

    QuestionManager m_questionManager;
    ScoreManager m_scoreManager;

    // --- Stan bieżącej rundy i liczniki z całego meczu ---
    bool m_running = false;
    RoundPhase m_phase = RoundPhase::Idle;
    int m_roundNumber = 0;
    int m_totalQuestions = 0;
    Question m_currentQuestion;
    QSet<int> m_answeredPlayers;
    QMap<int, Answer> m_roundAnswers;
    QSet<int> m_disconnectedInRound;
    RoundSummary m_lastRoundSummary;

    // Statystyki kumulowane przez cały mecz (niezależnie od resetu rundy)
    QMap<int, int> m_gameCorrectCounts;
    QMap<int, int> m_gameWrongCounts;
    GameSummary m_lastGameSummary;

    bool m_votingActive = false;
    QStringList m_votingCategories;
    QMap<int, QString> m_categoryVotes;
    QString m_selectedCategory;

    QSet<int> m_usedCounterPlayers;
    bool m_counterAcceptedInRound = false;
    int m_counterPlayerId = 0;
    QString m_counterCategory;

    bool m_trickSelectionActive = false;
    QList<Trick> m_availableTricks;
    QMap<int, Trick> m_chosenTricksBySource;
};