#include <QCoreApplication>
#include <QDebug>
#include "../gameplay/GameManager.h"
#include "../gameplay/QuestionDatabase.h"

int main(int argc, char *argv[]) {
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

    Question q1 = game.startNextRound();
    qDebug() << "Runda:" << game.roundNumber() << "| Pytanie:" << q1.text;
    if (q1.id == 0 || q1.answers.isEmpty()) {
        qWarning() << "Nie udało się pobrać poprawnego pytania w rundzie.";
        return 1;
    }

    game.submitAnswer(Answer{2, q1.id, q1.correctAnswer});
    game.submitAnswer(Answer{3, q1.id, static_cast<int>((q1.correctAnswer + 1) % q1.answers.size())});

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

    const bool invalidPlayerAccepted = game.submitAnswer(Answer{99, q1.id, q1.correctAnswer});
    Q_ASSERT(!invalidPlayerAccepted);
    return 0;
}