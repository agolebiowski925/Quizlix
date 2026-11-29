#include "QuestionManager.h"
#include "QuestionDatabase.h"
#include <QRandomGenerator>

QuestionManager::QuestionManager()
{
    loadQuestions(QuestionDatabase::defaultQuestions());
}

void QuestionManager::loadQuestions(const QList<Question>& questions)
{
    m_questions = questions;
    m_usedQuestionIds.clear();
}

void QuestionManager::reset()
{
    m_usedQuestionIds.clear();
}

Question QuestionManager::getNextQuestion()
{
    QList<Question> available;
    available.reserve(m_questions.size());

    for (const Question& q : m_questions) {
        if (!m_usedQuestionIds.contains(q.id)) {
            available.append(q);
        }
    }

    if (available.isEmpty()) {
        return Question{};
    }

    const int index = QRandomGenerator::global()->bounded(available.size());
    const Question chosen = available.at(index);
    m_usedQuestionIds.insert(chosen.id);
    return chosen;
}

bool QuestionManager::hasMoreQuestions() const
{
    return m_usedQuestionIds.size() < m_questions.size();
}

const Question* QuestionManager::findQuestionById(int questionId) const
{
    for (const Question& q : m_questions) {
        if (q.id == questionId) {
            return &q;
        }
    }
    return nullptr;
}