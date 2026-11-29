#pragma once

#include <QList>
#include <QSet>
#include "../shared/Question.h"

class QuestionManager
{
public:
    QuestionManager();

    void loadQuestions(const QList<Question>& questions);
    void reset();

    Question getNextQuestion();
    bool hasMoreQuestions() const;
    const Question* findQuestionById(int questionId) const;

private:
    QList<Question> m_questions;
    QSet<int> m_usedQuestionIds;
};