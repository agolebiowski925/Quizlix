#pragma once

// ============================================================================
// BIBLIOTEKI QT I STRUKTURA PYTANIA
// ============================================================================

#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

#include "../shared/Question.h"

// ============================================================================
// KLASA QUESTIONMANAGER (ZARZĄDZA PULĄ PYTAŃ I LOSOWANIEM BEZ POWTÓRZEŃ)
// ============================================================================

class QuestionManager {
public:
    QuestionManager();

    // --- Ładowanie, dodawanie i resetowanie puli pytań ---
    void loadQuestions(const QList<Question>& questions);
    bool addQuestion(const Question& question);
    void reset();

    // --- Pobieranie, sprawdzanie dostępności i wyszukiwanie pytań ---
    Question getNextQuestion();
    Question getNextQuestion(const QString& category);
    bool hasMoreQuestions() const;
    bool hasMoreQuestions(const QString& category) const;
    int remainingQuestionsCount() const;
    int remainingQuestionsCount(const QString& category) const;
    QStringList availableCategories(const QStringList& candidateCategories) const;
    const Question* findQuestionById(int questionId) const;

private:
    static bool isValidQuestion(const Question& question);

    QList<Question> m_questions;
    QSet<int> m_usedQuestionIds;
};