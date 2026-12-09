// ============================================================================
// NAGŁÓWKI I KONSTRUKTOR
// ============================================================================

#include "QuestionManager.h"

#include <QRandomGenerator>

QuestionManager::QuestionManager() = default;

// ============================================================================
// INICJALIZACJA I RESETOWANIE PULI PYTAŃ
// ============================================================================

// Załadowanie nowej listy pytań i wyczyszczenie historii użytych ID
void QuestionManager::loadQuestions(const QList<Question>& questions)
{
    m_questions = questions;
    m_usedQuestionIds.clear();
}

// Resetowanie listy wykorzystanych pytań przed nową grą
void QuestionManager::reset()
{
    m_usedQuestionIds.clear();
}

// ============================================================================
// LOSOWANIE I WYSZUKIWANIE PYTAŃ
// ============================================================================

// Pobranie losowego pytania z dowolnej kategorii
Question QuestionManager::getNextQuestion()
{
    return getNextQuestion(QString());
}

// Wylosowanie nieużytego jeszcze pytania (opcjonalnie z wybranej kategorii)
Question QuestionManager::getNextQuestion(const QString& category)
{
    QList<Question> available;

    // Zbieramy wszystkie pytania, które nie padły i pasują do kategorii
    for (const Question& question : m_questions)
    {
        if (!m_usedQuestionIds.contains(question.id) &&
            (category.isEmpty() || question.category == category))
        {
            available.append(question);
        }
    }

    if (available.isEmpty())
    {
        return Question{};
    }

    // Losowanie pytania z dostępnej puli i oznaczenie go jako zużyte
    const int index = QRandomGenerator::global()->bounded(available.size());
    const Question chosen = available.at(index);
    m_usedQuestionIds.insert(chosen.id);

    return chosen;
}

// Sprawdzenie, czy zostały jeszcze jakiekolwiek nieużyte pytania
bool QuestionManager::hasMoreQuestions() const
{
    return hasMoreQuestions(QString());
}

// Sprawdzenie, czy w danej kategorii są jeszcze dostępne pytania
bool QuestionManager::hasMoreQuestions(const QString& category) const
{
    for (const Question& question : m_questions)
    {
        if (!m_usedQuestionIds.contains(question.id) &&
            (category.isEmpty() || question.category == category))
        {
            return true;
        }
    }

    return false;
}

// Wyszukanie konkretnego pytania po jego unikalnym identyfikatorze
const Question* QuestionManager::findQuestionById(int questionId) const
{
    for (const Question& question : m_questions)
    {
        if (question.id == questionId)
        {
            return &question;
        }
    }

    return nullptr;
}