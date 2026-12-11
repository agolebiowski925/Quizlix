#pragma once

#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include "../shared/Question.h"

namespace QuestionDatabase {

bool loadQuestions(QList<Question>& questions,
                   QStringList& categories,
                   QString& error);

bool loadQuestions(QList<Question>& questions,
                   QStringList& categories,
                   QMap<QString, QString>& categoryNames,
                   QString& error);

} // namespace QuestionDatabase