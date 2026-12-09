// ============================================================================
// NAGŁÓWKI I BIBLIOTEKI QT (OBSŁUGA PLIKÓW I PARSOWANIE JSON)
// ============================================================================

#include "QuestionDatabase.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QSet>

// ============================================================================
// WCZYTYWANIE BAZY PYTAŃ Z PLIKU JSON
// ============================================================================

// Przeciążona wersja metody dla wywołań, które nie potrzebują mapy nazw kategorii
bool QuestionDatabase::loadQuestions(QList<Question>& questions,
                                     QStringList& categories,
                                     QString& error)
{
    QMap<QString, QString> names;
    return loadQuestions(questions, categories, names, error);
}

// Główna funkcja parsująca plik Data/questions.json oraz walidująca kategorie i pytania
bool QuestionDatabase::loadQuestions(QList<Question>& questions,
                                     QStringList& categories,
                                     QMap<QString, QString>& categoryNames,
                                     QString& error)
{
    // ------------------------------------------------------------------------
    // 1. OTWARCIE PLIKU I PARSOWANIE STRUKTURY JSON
    // ------------------------------------------------------------------------

    QString path = QDir(QCoreApplication::applicationDirPath())
                       .filePath("Data/questions.json");

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        error = "Nie można otworzyć pliku: " + path;
        return false;
    }

    QJsonParseError parseError;
    QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);

    if (parseError.error != QJsonParseError::NoError || !document.isObject())
    {
        error = "Nieprawidłowy plik questions.json: " + parseError.errorString();
        return false;
    }

    // ------------------------------------------------------------------------
    // 2. ODCZYT I WALIDACJA LISTY KATEGORII
    // ------------------------------------------------------------------------

    const QJsonObject root = document.object();
    const QJsonArray categoryArray = root.value("categories").toArray();
    const QJsonArray questionArray = root.value("questions").toArray();

    questions.clear();
    categories.clear();
    categoryNames.clear();

    for (const QJsonValue& value : categoryArray)
    {
        const QJsonObject object = value.toObject();
        const QString id = object.value("id").toString().trimmed();
        const QString name = object.value("name").toString().trimmed();

        if (!id.isEmpty() && !name.isEmpty() && !categoryNames.contains(id))
        {
            categories.append(id);
            categoryNames.insert(id, name);
        }
    }

    // ------------------------------------------------------------------------
    // 3. ODCZYT I WALIDACJA POSZCZEGÓLNYCH PYTAŃ
    // ------------------------------------------------------------------------

    QSet<int> ids;

    for (const QJsonValue& value : questionArray)
    {
        const QJsonObject object = value.toObject();

        Question question;
        question.id = object.value("id").toInt();
        question.category = object.value("category").toString();
        question.text = object.value("text").toString().trimmed();

        for (const QJsonValue& answer : object.value("answers").toArray())
        {
            question.answers.append(answer.toString());
        }

        question.correctAnswer = object.value("correctAnswer").toInt(-1);

        // Pomijamy pytania z duplikatem ID, nieznaną kategorią, pustą treścią lub błędną liczbą opcji
        if (question.id <= 0 ||
            ids.contains(question.id) ||
            !categoryNames.contains(question.category) ||
            question.text.isEmpty() ||
            question.answers.size() != 4 ||
            question.correctAnswer < 0 ||
            question.correctAnswer > 3)
        {
            continue;
        }

        // Sprawdzamy, czy żadna z 4 odpowiedzi nie jest pusta
        bool validAnswers = true;
        for (const QString& answer : question.answers)
        {
            if (answer.trimmed().isEmpty())
            {
                validAnswers = false;
            }
        }

        if (!validAnswers)
        {
            continue;
        }

        ids.insert(question.id);
        questions.append(question);
    }

    // ------------------------------------------------------------------------
    // 4. KOŃCOWA WERYFIKACJA BAZY
    // ------------------------------------------------------------------------

    if (questions.isEmpty())
    {
        error = "Baza nie zawiera prawidłowych pytań.";
        return false;
    }

    return true;
}