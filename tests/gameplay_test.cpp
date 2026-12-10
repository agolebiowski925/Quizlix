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
    // 4. WALIDACJA - ODRZUCENIE ODPOWIEDZI OD NIEISTNIEJĄCEGO GRACZA
    // ------------------------------------------------------------------------

    const bool invalidPlayerAccepted = game.submitAnswer(Answer{99, q1.id, q1.correctAnswer});
    Q_ASSERT(!invalidPlayerAccepted);
    return 0;
}