#pragma once

// ============================================================================
// BIBLIOTEKI QT I STRUKTURA PYTANIA
// ============================================================================

#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include "../shared/Question.h"

// ============================================================================
// PRZESTRZEŃ NAZW QUESTIONDATABASE (WCZYTYWANIE BAZY PYTAŃ Z PLIKU JSON)
// ============================================================================

namespace QuestionDatabase {

bool loadQuestions(QList<Question>& questions,
                   QStringList& categories,
                   QString& error);

bool loadQuestions(QList<Question>& questions,
                   QStringList& categories,
                   QMap<QString, QString>& categoryNames,
                   QString& error);

} // namespace QuestionDatabase