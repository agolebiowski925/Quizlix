#pragma once

// Kontenery Qt i współdzielony model pytania
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

#include "../shared/Question.h"

// Przechowuje pulę pytań i pilnuje losowania bez powtórzeń w trakcie meczu (po ID).
class QuestionManager {
public:
    QuestionManager();

    // --- Ładowanie, dodawanie i resetowanie puli pytań ---
    // Podmienia całą pulę pytań, odrzuca duplikaty ID i zeruje historię użycia.
    void loadQuestions(const QList<Question>& questions);
    // Dodaje pojedyncze pytanie po walidacji; zwraca false przy duplikacie lub błędnych danych.
    bool addQuestion(const Question& question);
    // Czyści listę już użytych pytań (pula pozostaje załadowana).
    void reset();

    // --- Pobieranie, sprawdzanie dostępności i wyszukiwanie pytań ---
    // Zwraca losowe niewykorzystane pytanie lub pusty Question (id == 0), gdy brak puli.
    Question getNextQuestion();
    // Jak wyżej, ale zawężone do wskazanej kategorii.
    Question getNextQuestion(const QString& category);
    bool hasMoreQuestions() const;
    bool hasMoreQuestions(const QString& category) const;
    int remainingQuestionsCount() const;
    int remainingQuestionsCount(const QString& category) const;
    // Filtruje kandydatów do kategorii, które istnieją w puli i mają jeszcze wolne pytania.
    QStringList availableCategories(const QStringList& candidateCategories) const;
    const Question* findQuestionById(int questionId) const;

private:
    static bool isValidQuestion(const Question& question);

    QList<Question> m_questions;
    QSet<int> m_usedQuestionIds;
};