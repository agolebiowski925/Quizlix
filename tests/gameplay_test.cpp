// ============================================================================
// BIBLIOTEKI QT I MODUŁ LOGIKI GRY
// ============================================================================

#include <QCoreApplication>
#include <QDebug>

#include "../gameplay/GameManager.h"
#include "../gameplay/QuestionDatabase.h"

// ============================================================================
// FUNKCJA GŁÓWNA TESTU LOGIKI ROZGRYWKI
// ============================================================================

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // ------------------------------------------------------------------------
    // 1. INICJALIZACJA GRY I LISTY TESTOWYCH GRACZY
    // ------------------------------------------------------------------------

    QList<Question> questions;
    QStringList categories;
    QString error;

    const bool loaded = QuestionDatabase::loadQuestions(questions, categories, error);
    qDebug() << "Załadowano pytania:" << loaded
             << "| Liczba:" << questions.size()
             << "| Błąd:" << error;

    if (!loaded || questions.isEmpty()) {
        qWarning() << "Brak pytań do uruchomienia testu.";
        return 1;
    }

    GameManager game;

    QList<Player> players = {
        Player{1, "Adam", 0},
        Player{2, "Maks", 0},
        Player{3, "Kacper", 0}
    };

    game.setQuestions(questions);
    game.startGame(players);
    qDebug() << "Gra wystartowała, runda:" << game.roundNumber();

    // ------------------------------------------------------------------------
    // 2. ROZPOCZĘCIE RUNDY I SYMULACJA ODPOWIEDZI GRACZY
    // ------------------------------------------------------------------------

    Question q1 = game.startNextRound();
    qDebug() << "Runda:" << game.roundNumber() << "| Pytanie:" << q1.text;
    if (q1.id == 0 || q1.answers.isEmpty()) {
        qWarning() << "Nie udało się pobrać poprawnego pytania w rundzie.";
        return 1;
    }

    // Gracz 2 (Maks) udziela poprawnej odpowiedzi
    game.submitAnswer(Answer{2, q1.id, q1.correctAnswer});

    // Gracz 3 (Kacper) udziela błędnej odpowiedzi (przesunięcie indeksu o 1)
    game.submitAnswer(Answer{
        3,
        q1.id,
        static_cast<int>((q1.correctAnswer + 1) % q1.answers.size())
    });

    // ------------------------------------------------------------------------
    // 3. ZAKOŃCZENIE RUNDY I WYŚWIETLENIE RANKINGU
    // ------------------------------------------------------------------------

    const QList<Player> ranking = game.finishRound();

    for (const Player& p : ranking) {
        qDebug() << p.name << "-" << p.points << "pkt";
    }

    qDebug() << "Wszyscy odpowiedzieli:" << game.allPlayersAnswered();
    qDebug() << "Są jeszcze rundy:" << game.hasMoreRounds();

    // ------------------------------------------------------------------------
    // 2. TEST GŁOSOWANIA NA KATEGORIĘ I RUNDY Z WYBRANĄ KATEGORIĄ
    // ------------------------------------------------------------------------

    if (game.startCategoryVoting(categories)) {
        qDebug() << "Głosowanie aktywne:" << game.isCategoryVotingActive()
                 << "| Kategorie:" << game.votingCategories();

        const QString firstCat = game.votingCategories().first();
        const QString secondCat = game.votingCategories().size() > 1
                                      ? game.votingCategories().at(1)
                                      : firstCat;

        game.submitCategoryVote(1, firstCat);
        game.submitCategoryVote(2, secondCat);
        game.submitCategoryVote(3, firstCat);

        qDebug() << "Wszyscy zagłosowali na kategorię:" << game.allPlayersVotedCategory();

        const QString chosenCategory = game.resolveCategoryVoting();
        qDebug() << "Wybrana kategoria:" << chosenCategory;

        const Question qCategory = game.startNextRound(chosenCategory);
        qDebug() << "Runda:" << game.roundNumber()
                 << "| Kategoria pytania:" << qCategory.category
                 << "| Pytanie:" << qCategory.text;
    }

    // ------------------------------------------------------------------------
    // 3. TEST CZASÓW, PUNKTACJI ZA CZAS, REMISU I LIMITU RUND
    // ------------------------------------------------------------------------

    GameManager timedGame;
    timedGame.setQuestions(questions);
    timedGame.startGame(players, 2);

    qDebug() << "Limit pytań:" << timedGame.totalQuestions()
             << "| Czas głosowania [s]:" << timedGame.categoryVotingTimeSeconds()
             << "| Czas odpowiedzi [s]:" << timedGame.answerTimeSeconds();

    Question qTimed1 = timedGame.startNextRound();
    Q_ASSERT(qTimed1.id != 0 && !qTimed1.answers.isEmpty());

    timedGame.submitAnswer(Answer{1, qTimed1.id, qTimed1.correctAnswer, 2000});
    timedGame.submitAnswer(Answer{2, qTimed1.id, qTimed1.correctAnswer, 16000});
    timedGame.submitAnswer(Answer{3, qTimed1.id, static_cast<int>((qTimed1.correctAnswer + 1) % qTimed1.answers.size()), 1000});

    for (const Player& p : timedGame.finishRound()) {
        qDebug() << "Po pytaniu 1:" << p.name << "-" << p.points << "pkt";
    }

    Q_ASSERT(timedGame.startCategoryVoting(categories));
    Q_ASSERT(timedGame.votingCategories().size() <= GameManager::CATEGORY_VOTE_POOL_SIZE);

    const QString tieCatA = timedGame.votingCategories().first();
    const QString tieCatB = timedGame.votingCategories().size() > 1
                                ? timedGame.votingCategories().at(1)
                                : tieCatA;

    timedGame.submitCategoryVote(1, tieCatA);
    timedGame.submitCategoryVote(2, tieCatB);

    const QString tieChosen = timedGame.resolveCategoryVoting();
    qDebug() << "Wynik remisu w głosowaniu:" << tieChosen;
    Q_ASSERT(tieChosen == tieCatA || tieChosen == tieCatB);

    Question qTimed2 = timedGame.startNextRound(tieChosen);
    Q_ASSERT(qTimed2.id != 0);
    timedGame.finishRound();

    qDebug() << "Runda po limicie 2 pytań:" << timedGame.roundNumber()
             << "| Są jeszcze rundy:" << timedGame.hasMoreRounds();
    Q_ASSERT(!timedGame.hasMoreRounds());
    Q_ASSERT(!timedGame.startCategoryVoting(categories));

    // ------------------------------------------------------------------------
    // 4. TEST KONTRY (1 NA GRĘ, PO GŁOSIE, PIERWSZA WYGRYWA)
    // ------------------------------------------------------------------------

    GameManager counterGame;
    counterGame.setQuestions(questions);
    counterGame.startGame(players, 3);

    Q_ASSERT(counterGame.startCategoryVoting(categories));
    const QStringList cPool = counterGame.votingCategories();
    Q_ASSERT(cPool.size() >= 2);

    const QString cCat1 = cPool.at(0);
    const QString cCat2 = cPool.at(1);

    // Przed oddaniem głosu gracz nie może użyć kontry
    Q_ASSERT(!counterGame.canUseCounter(1));
    Q_ASSERT(!counterGame.submitCounter(1, cCat1));

    // Gracz 1 głosuje na cCat1, gracze 2 i 3 na cCat2 (większość ma cCat2)
    Q_ASSERT(counterGame.submitCategoryVote(1, cCat1));
    Q_ASSERT(counterGame.submitCategoryVote(2, cCat2));
    Q_ASSERT(counterGame.submitCategoryVote(3, cCat2));

    // Gracz 1 nie może skontrować innej kategorii niż ta, na którą głosował
    Q_ASSERT(!counterGame.isCounterValid(1, cCat2));
    Q_ASSERT(counterGame.canUseCounter(1));

    // Pierwsza poprawna kontra (gracz 1 -> cCat1) zostaje zaakceptowana; druga (gracz 2 -> cCat2) odrzucona
    Q_ASSERT(counterGame.acceptCounter(1, cCat1));
    Q_ASSERT(counterGame.hasUsedCounter(1));
    Q_ASSERT(!counterGame.canUseCounter(1));
    Q_ASSERT(!counterGame.acceptCounter(1, cCat1));
    Q_ASSERT(!counterGame.acceptCounter(2, cCat2));

    const QString counterWinner = counterGame.resolveCategoryVoting();
    qDebug() << "Zwycięzca po kontrze gracza 1:" << counterWinner;
    Q_ASSERT(counterWinner == cCat1);

    Question cq1 = counterGame.startNextRound(counterWinner);
    Q_ASSERT(cq1.id != 0 && cq1.category == cCat1);
    counterGame.finishRound();

    // W kolejnej rundzie gracz 1 nie ma już kontry, ale gracz 2 nadal może użyć swojej
    Q_ASSERT(counterGame.startCategoryVoting(categories));
    Q_ASSERT(!counterGame.canUseCounter(1));
    Q_ASSERT(!counterGame.canUseCounter(2)); // nie zagłosował jeszcze w tej rundzie
    Q_ASSERT(counterGame.submitCategoryVote(2, counterGame.votingCategories().first()));
    Q_ASSERT(counterGame.canUseCounter(2));

    // ------------------------------------------------------------------------
    // 5. TEST ZAGRYWEK, CELÓW, WIELU CELÓW I ROZŁĄCZENIA
    // ------------------------------------------------------------------------

    GameManager trickGame;
    trickGame.setQuestions(questions);
    trickGame.startGame(players, 2);

    Q_ASSERT(trickGame.startCategoryVoting(categories));
    trickGame.submitCategoryVote(1, trickGame.votingCategories().first());
    const QString trickCat = trickGame.resolveCategoryVoting();
    Q_ASSERT(!trickCat.isEmpty());

    Q_ASSERT(trickGame.startTrickSelection());
    Q_ASSERT(trickGame.isTrickSelectionActive());
    const QList<Trick> poolTricks = trickGame.availableTricks();
    Q_ASSERT(!poolTricks.isEmpty());

    const QString chosenTrickId = poolTricks.first().id;

    // Nie można wycelować w siebie ani nieistniejącego gracza
    Q_ASSERT(!trickGame.submitTrickChoice(1, chosenTrickId, 1));
    Q_ASSERT(!trickGame.submitTrickChoice(1, chosenTrickId, 999));

    // Gracze 1 i 2 celują w gracza 3; gracz 3 celuje w gracza 1
    Q_ASSERT(trickGame.submitTrickChoice(1, chosenTrickId, 3));
    Q_ASSERT(!trickGame.submitTrickChoice(1, chosenTrickId, 2)); // brak ponownego wyboru
    Q_ASSERT(trickGame.submitTrickChoice(2, chosenTrickId, 3));
    Q_ASSERT(trickGame.submitTrickChoice(3, chosenTrickId, 1));
    Q_ASSERT(trickGame.allPlayersSubmittedTrick());

    // Gracz 3 dostaje dwie zagrywki, gracz 2 nie dostaje żadnej
    Q_ASSERT(trickGame.activeTricksForTarget(3).size() == 2);
    Q_ASSERT(trickGame.activeTricksForTarget(2).isEmpty());

    // Rozłączenie gracza 1 usuwa jego zagrywkę wymierzoną w gracza 3
    trickGame.removePlayer(1);
    Q_ASSERT(trickGame.activeTricksForTarget(3).size() == 1);

    const Question qTrick = trickGame.startNextRound(trickCat);
    Q_ASSERT(qTrick.id != 0 && !qTrick.answers.isEmpty());
    Q_ASSERT(qTrick.correctAnswer >= 0 && qTrick.correctAnswer < qTrick.answers.size());
    trickGame.finishRound();
    Q_ASSERT(trickGame.allActiveTricks().isEmpty());

    // ------------------------------------------------------------------------
    // 6. TEST OBSŁUGI ODPOWIEDZI, LIMITU CZASU, BRAKU ODPOWIEDZI I ROZŁĄCZENIA
    // ------------------------------------------------------------------------

    GameManager answerGame;
    answerGame.setQuestions(questions);
    answerGame.startGame(players, 2);

    const Question aq1 = answerGame.startNextRound();
    Q_ASSERT(aq1.id != 0 && !aq1.answers.isEmpty());
    Q_ASSERT(!answerGame.hasPlayerAnswered(1));

    // Złe id pytania lub czas przekraczający limit 20s (20000 ms) musi zostać odrzucony
    Q_ASSERT(!answerGame.submitAnswer(Answer{1, aq1.id + 999, aq1.correctAnswer, 1000}));
    Q_ASSERT(!answerGame.submitAnswer(Answer{1, aq1.id, aq1.correctAnswer, 25000}));

    // Gracz 1 odpowiada poprawnie w czasie, gracz 2 odpowiada błędnie, gracz 3 nie odpowiada (i rozłącza się)
    const int wrongIdx = static_cast<int>((aq1.correctAnswer + 1) % aq1.answers.size());
    Q_ASSERT(answerGame.submitAnswer(Answer{1, aq1.id, aq1.correctAnswer, 3000}));
    Q_ASSERT(!answerGame.submitAnswer(Answer{1, aq1.id, aq1.correctAnswer, 3500})); // brak duplikatu
    Q_ASSERT(answerGame.submitAnswer(Answer{2, aq1.id, wrongIdx, 4000}));
    Q_ASSERT(answerGame.hasPlayerAnswered(1));
    Q_ASSERT(answerGame.playerAnswerInRound(1).answerId == aq1.correctAnswer);

    answerGame.removePlayer(3);
    const QList<int> missingAfterDisconnect = answerGame.playersWithoutAnswer();
    Q_ASSERT(missingAfterDisconnect.contains(3));

    answerGame.finishRound();
    Q_ASSERT(answerGame.currentQuestion().id == 0);

    // ------------------------------------------------------------------------
    // 7. TEST FAZ RUNDY, PODSUMOWANIA RUNDY I RESTARTU GRY
    // ------------------------------------------------------------------------

    GameManager stageSixGame;
    stageSixGame.setQuestions(questions);
    stageSixGame.startGame(players, 1);
    Q_ASSERT(stageSixGame.roundPhase() == GameManager::RoundPhase::Idle);

    Q_ASSERT(stageSixGame.startCategoryVoting(categories));
    Q_ASSERT(stageSixGame.roundPhase() == GameManager::RoundPhase::CategoryVoting);
    stageSixGame.submitCategoryVote(1, stageSixGame.votingCategories().first());
    const QString s6Cat = stageSixGame.resolveCategoryVoting();
    Q_ASSERT(!s6Cat.isEmpty());
    Q_ASSERT(stageSixGame.roundPhase() == GameManager::RoundPhase::Idle);

    Q_ASSERT(stageSixGame.startTrickSelection());
    Q_ASSERT(stageSixGame.roundPhase() == GameManager::RoundPhase::TrickSelection);

    const Question s6q = stageSixGame.startNextRound(s6Cat);
    Q_ASSERT(s6q.id != 0 && !s6q.answers.isEmpty());
    Q_ASSERT(stageSixGame.roundPhase() == GameManager::RoundPhase::QuestionActive);

    const int s6Wrong = static_cast<int>((s6q.correctAnswer + 1) % s6q.answers.size());
    Q_ASSERT(stageSixGame.submitAnswer(Answer{1, s6q.id, s6q.correctAnswer, 2000}));
    Q_ASSERT(stageSixGame.submitAnswer(Answer{2, s6q.id, s6Wrong, 2500}));

    stageSixGame.finishRound();
    const GameManager::RoundSummary summary = stageSixGame.lastRoundSummary();
    Q_ASSERT(summary.correctPlayerIds.contains(1));
    Q_ASSERT(summary.wrongPlayerIds.contains(2));
    Q_ASSERT(summary.missingPlayerIds.contains(3));
    Q_ASSERT(stageSixGame.isGameFinished());

    stageSixGame.restartGame(1);
    Q_ASSERT(stageSixGame.isGameRunning());
    Q_ASSERT(stageSixGame.roundNumber() == 0);
    Q_ASSERT(!stageSixGame.isGameFinished());
    for (const Player& p : stageSixGame.getRanking()) {
        Q_ASSERT(p.points == 0);
    }
    stageSixGame.endGame();
    Q_ASSERT(!stageSixGame.isGameRunning());

    // ------------------------------------------------------------------------
    // 8. TESTY RANKINGU KOŃCOWEGO, REMISU I OBSŁUGI CAŁEJ GRY
    // ------------------------------------------------------------------------

    GameManager finalStageGame;
    finalStageGame.setQuestions(questions);
    const QList<Player> duelPlayers = {
        Player{1, "Adam", 0},
        Player{2, "Maks", 0}
    };
    finalStageGame.startGame(duelPlayers, 2);

    // Runda 1: obaj odpowiadają z identycznym czasem -> remis punktowy po 1. rundzie
    const Question f1 = finalStageGame.startNextRound();
    Q_ASSERT(f1.id != 0 && !f1.answers.isEmpty());
    Q_ASSERT(finalStageGame.submitAnswer(Answer{1, f1.id, f1.correctAnswer, 5000}));
    Q_ASSERT(finalStageGame.submitAnswer(Answer{2, f1.id, f1.correctAnswer, 5000}));
    finalStageGame.finishRound();

    // Runda 2: gracz 1 odpowiada szybciej, gracz 2 błędnie -> koniec gry i faza GameFinished
    const Question f2 = finalStageGame.startNextRound();
    Q_ASSERT(f2.id != 0 && !f2.answers.isEmpty());
    const int f2Wrong = static_cast<int>((f2.correctAnswer + 1) % f2.answers.size());
    Q_ASSERT(finalStageGame.submitAnswer(Answer{1, f2.id, f2.correctAnswer, 1500}));
    Q_ASSERT(finalStageGame.submitAnswer(Answer{2, f2.id, f2Wrong, 4000}));
    finalStageGame.finishRound();

    Q_ASSERT(finalStageGame.isGameFinished());
    Q_ASSERT(finalStageGame.roundPhase() == GameManager::RoundPhase::GameFinished);

    const GameManager::GameSummary gameSummary = finalStageGame.lastGameSummary();
    Q_ASSERT(gameSummary.roundsPlayed == 2);
    Q_ASSERT(gameSummary.totalQuestionsConfigured == 2);
    Q_ASSERT(!gameSummary.finalRanking.isEmpty());
    Q_ASSERT(gameSummary.finalRanking.first().id == 1);
    Q_ASSERT(finalStageGame.finalRanking().first().id == 1);
    Q_ASSERT(finalStageGame.winners().size() == 1);
    Q_ASSERT(finalStageGame.winners().first().id == 1);
    Q_ASSERT(!gameSummary.isTie);
    Q_ASSERT(gameSummary.correctAnswersByPlayer.value(1) == 2);
    Q_ASSERT(gameSummary.wrongAnswersByPlayer.value(2) == 1);

    qDebug() << "Zwycięzca całej gry:" << finalStageGame.winners().first().name
             << "| Liczba rund:" << gameSummary.roundsPlayed;

    // Test wyjścia wszystkich graczy w trakcie aktywnej gry
    GameManager emptyDisconnectGame;
    emptyDisconnectGame.setQuestions(questions);
    emptyDisconnectGame.startGame(duelPlayers, 3);
    Q_ASSERT(emptyDisconnectGame.startNextRound().id != 0);
    emptyDisconnectGame.removePlayer(1);
    emptyDisconnectGame.removePlayer(2);
    Q_ASSERT(!emptyDisconnectGame.isGameRunning());
    Q_ASSERT(emptyDisconnectGame.isGameFinished());
    Q_ASSERT(emptyDisconnectGame.roundPhase() == GameManager::RoundPhase::GameFinished);

    const bool invalidPlayerAccepted = game.submitAnswer(Answer{99, q1.id, q1.correctAnswer});
    Q_ASSERT(!invalidPlayerAccepted);
    return 0;
}