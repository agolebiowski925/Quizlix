#pragma once

// Kontenery Qt i współdzielony model pytania
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include "../shared/Question.h"

// Ładowanie puli pytań i kategorii z pliku JSON; przy błędzie zwraca false i wypełnia error.
namespace QuestionDatabase {

// Wariant podstawowy bez mapowania identyfikatorów kategorii na czytelne etykiety.
bool loadQuestions(QList<Question>& questions,
                   QStringList& categories,
                   QString& error);

// Rozszerzony wariant zwracający dodatkowo mapę id/klucz kategorii -> nazwa wyświetlana.
bool loadQuestions(QList<Question>& questions,
                   QStringList& categories,
                   QMap<QString, QString>& categoryNames,
                   QString& error);

} // namespace QuestionDatabase