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

    const bool invalidPlayerAccepted = game.submitAnswer(Answer{99, q1.id, q1.correctAnswer});
    Q_ASSERT(!invalidPlayerAccepted);
    return 0;
}