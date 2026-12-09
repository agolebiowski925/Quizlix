#pragma once

// ============================================================================
// BIBLIOTEKI QT I STRUKTURA PYTANIA
// ============================================================================

#include <QList>
#include <QSet>

#include "../shared/Question.h"

// ============================================================================
// KLASA QUESTIONMANAGER (ZARZĄDZA PULĄ PYTAŃ I LOSOWANIEM BEZ POWTÓRZEŃ)
// ============================================================================

class QuestionManager {
public:
    QuestionManager();

    // --- Ładowanie i resetowanie puli pytań ---
    void loadQuestions(const QList<Question>& questions);
    void reset();

    // --- Pobieranie i wyszukiwanie pytań ---
    Question getNextQuestion();
    Question getNextQuestion(const QString& category);
    bool hasMoreQuestions() const;
    bool hasMoreQuestions(const QString& category) const;
    const Question* findQuestionById(int questionId) const;

private:
    // Pełna lista załadowanych pytań oraz zbiór ID pytań już wykorzystanych w grze
    QList<Question> m_questions;
    QSet<int> m_usedQuestionIds;
};