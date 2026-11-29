#include <QCoreApplication>
#include <QDebug>
#include "../gameplay/GameManager.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    GameManager game;
    QList<Player> players = {
        Player{1, "Adam", 0},
        Player{2, "Maks", 0},
        Player{3, "Kacper", 0}
    };

    game.startGame(players);
    qDebug() << "Gra wystartowała, runda:" << game.roundNumber();

    Question q1 = game.startNextRound();
    qDebug() << "Runda:" << game.roundNumber() << "| Pytanie:" << q1.text;

    // Maks odpowiada poprawnie, Kacper błędnie
    game.submitAnswer(Answer{2, q1.id, q1.correctAnswer});
    game.submitAnswer(Answer{3, q1.id, static_cast<int>((q1.correctAnswer + 1) % q1.answers.size())});

    const QList<Player> ranking = game.finishRound();
    for (const Player& p : ranking) {
        qDebug() << p.name << "-" << p.points << "pkt";
    }

    return 0;
}