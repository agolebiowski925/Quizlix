#ifndef GAME_H
#define GAME_H

// ============================================================================
// BIBLIOTEKI QT, STRUKTURY DANYCH I PRZESTRZEŃ NAZW INTERFEJSU (UI)
// ============================================================================

#include <QWidget>
#include <QLabel>
#include <QStringList>
#include <QTimer>

#include "../shared/Question.h"

namespace Ui {
class Game;
}

// ============================================================================
// KLASA GAME (EKRAN ROZGRYWKI: PYTANIA, PRZYCISKI ODPOWIEDZI I NAKŁADKA WYNIKÓW)
// ============================================================================

class Game : public QWidget
{
    Q_OBJECT

public:
    explicit Game(QWidget *parent = nullptr);
    ~Game();

    // --- Zarządzanie treścią pytania i stanem przycisków ---
    void resetAnswers();
    void setQuestion(const Question &question, int questionNumber, int totalQuestions);
    void setQuestionTextVisible(bool visible);
    void clearQuestion();
    void setFeedback(const QString &message);
    void setTimeRemaining(int sec);
    void lockAnswers();
    void applyHiddenLetters(int lettersCount);
    void applyEveryNthLetter(int step);
    void resetPlayEffects();
    void applyMultipleClicks(int clicksRequired);
    void applyCoveredAnswers(int charactersCount);
    void setAnswerTextsVisible(bool visible);
    void revealCorrectAnswer(int answerIndex);
    void showDistraction(int durationMs);

    // --- Sterowanie nakładką podsumowania po rundzie ---
    void showResults(const QString &result, int pointsGained, int totalPoints);
    void hideResults();

signals:
    // Sygnał emitowany po kliknięciu przez gracza wybranej odpowiedzi (0-3)
    void answerSelected(int answerIndex);

protected:
    // Obsługa zmiany rozmiaru okna w celu dopasowania nakładki wyników
    void resizeEvent(QResizeEvent *event) override;

private:
    // Wskaźnik na wygenerowany interfejs graficzny (game.ui)
    Ui::Game *ui;

    // --- Pola i metody obsługujące nakładkę podsumowania rundy ---
    QWidget *resultsOverlay = nullptr;
    QLabel *resultTitleLabel;
    QLabel *pointsGainedLabel;
    QLabel *totalPointsLabel;
    QStringList originalAnswers;
    QString hideLetters(const QString &text, int lettersCount);
    int requiredClicks = 1;
    int currentClicks = 0;
    int clickedAnswerIndex = -1;
    QString coverAnswer(const QString &text, int charactersCount);
    QStringList modifiedAnswers;
    QStringList activePlayNames;
    void updateAnswerTexts();
    void updatePlayFeedback();
    bool answerTextsVisible = true;
    QLabel *distractionOverlay = nullptr;
    QTimer distractionTimer;

    void handleAnswer(int answerIndex);
    void setupResultsOverlay();
};

#endif // GAME_H