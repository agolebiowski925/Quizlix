#ifndef GAME_H
#define GAME_H

#include <QWidget>
#include <QLabel>
#include "../shared/Question.h"

namespace Ui {
class Game;
}

class Game : public QWidget
{
    Q_OBJECT

public:
    explicit Game(QWidget *parent = nullptr);
    ~Game();

    void resetAnswers();

    void setQuestion(const Question &question, int questionNumber, int totalQuestions);

    void clearQuestion();

    void setFeedback(const QString &message);

    void setTimeRemaining(int sec);

    void lockAnswers();

    void showResults(const QString &result, int pointsGained, int totalPoints);

    void hideResults();

signals:
    void answerSelected(int answerIndex);

private:
    void handleAnswer(int answerIndex);
    Ui::Game *ui;

    void setupResultsOverlay();
    QWidget *resultsOverlay =nullptr;
    QLabel *resultTitleLabel;
    QLabel *pointsGainedLabel;
    QLabel *totalPointsLabel;

protected:
    void resizeEvent(QResizeEvent *event) override;
};

#endif // GAME_H