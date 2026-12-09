#pragma once

// ============================================================================
// BIBLIOTEKI QT I STRUKTURA PYTANIA
// ============================================================================

#include <QList>
#include <QStringList>
#include <QMap>

#include "../shared/Question.h"

// ============================================================================
// PRZESTRZEŃ NAZW QUESTIONDATABASE (WCZYTYWANIE BAZY PYTAŃ Z PLIKU JSON)
// ============================================================================

namespace QuestionDatabase {

// Wczytuje pytania oraz identyfikatory kategorii (wersja uproszczona)
bool loadQuestions(
    QList<Question>& questions,
    QStringList& categories,
    QString& error
    );

// Wczytuje pytania, identyfikatory kategorii oraz ich czytelne nazwy (id -> nazwa)
bool loadQuestions(
    QList<Question>& questions,
    QStringList& categories,
    QMap<QString, QString>& categoryNames,
    QString& error
    );

} // namespace QuestionDatabase