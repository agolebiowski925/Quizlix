// Nagłówki i biblioteki Qt (pliki oraz parsowanie JSON)

#include "QuestionDatabase.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QSet>

namespace {

bool isValidDifficulty(const QString& difficulty) {
    const QString lower = difficulty.trimmed().toLower();
    return lower == "easy" || lower == "medium" || lower == "hard";
}

// Nieznane lub puste wartości spadają do "Medium", żeby zachować spójny poziom trudności.
QString normalizeDifficulty(const QString& difficulty) {
    const QString lower = difficulty.trimmed().toLower();
    if (lower == "easy") {
        return "Easy";
    }
    if (lower == "hard") {
        return "Hard";
    }
    return "Medium";
}

} // namespace

// Wczytywanie bazy pytań z pliku JSON

bool QuestionDatabase::loadQuestions(QList<Question>& questions,
                                     QStringList& categories,
                                     QString& error) {
    QMap<QString, QString> names;
    return loadQuestions(questions, categories, names, error);
}

bool QuestionDatabase::loadQuestions(QList<Question>& questions,
                                     QStringList& categories,
                                     QMap<QString, QString>& categoryNames,
                                     QString& error) {
    // Ścieżka względna do katalogu binarnego, żeby test i aplikacja czytały ten sam plik.
    const QString path = QDir(QCoreApplication::applicationDirPath())
                             .filePath("Data/questions.json");

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = "Nie można otworzyć pliku: " + path;
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);

    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error = "Nieprawidłowy plik questions.json: " + parseError.errorString();
        return false;
    }

    // Odczyt i deduplikacja kategorii
    const QJsonObject root = document.object();
    if (!root.value("questions").isArray()) {
        error = "Brak tablicy 'questions' w pliku questions.json.";
        return false;
    }

    const QJsonArray categoryArray = root.value("categories").toArray();
    const QJsonArray questionArray = root.value("questions").toArray();

    questions.clear();
    categories.clear();
    categoryNames.clear();

    for (const QJsonValue& value : categoryArray) {
        if (!value.isObject()) {
            continue;
        }
        const QJsonObject object = value.toObject();
        const QString id = object.value("id").toString().trimmed();
        const QString name = object.value("name").toString().trimmed();

        if (!id.isEmpty() && !name.isEmpty() && !categoryNames.contains(id)) {
            categories.append(id);
            categoryNames.insert(id, name);
        }
    }

    // Walidacja pytań: odrzucamy duplikaty ID, nieznane kategorie i pytania bez 4 odpowiedzi.
    QSet<int> ids;
    int skippedCount = 0;

    for (const QJsonValue& value : questionArray) {
        if (!value.isObject()) {
            ++skippedCount;
            continue;
        }

        const QJsonObject object = value.toObject();

        Question question;
        question.id = object.value("id").toInt(-1);
        question.category = object.value("category").toString().trimmed();
        question.text = object.value("text").toString().trimmed();
        question.correctAnswer = object.value("correctAnswer").toInt(-1);

        const QString rawDifficulty = object.value("difficulty").toString().trimmed();
        question.difficulty = rawDifficulty.isEmpty()
                                  ? QString("Medium")
                                  : normalizeDifficulty(rawDifficulty);

        const QJsonValue answersVal = object.value("answers");
        if (!answersVal.isArray()) {
            ++skippedCount;
            continue;
        }

        for (const QJsonValue& answer : answersVal.toArray()) {
            if (!answer.isString()) {
                question.answers.clear();
                break;
            }
            question.answers.append(answer.toString().trimmed());
        }

        if (question.id <= 0 ||
            ids.contains(question.id) ||
            !categoryNames.contains(question.category) ||
            question.text.isEmpty() ||
            question.answers.size() != 4 ||
            question.correctAnswer < 0 ||
            question.correctAnswer > 3 ||
            (!rawDifficulty.isEmpty() && !isValidDifficulty(rawDifficulty))) {
            ++skippedCount;
            continue;
        }

        bool validAnswers = true;
        for (const QString& answer : question.answers) {
            if (answer.isEmpty()) {
                validAnswers = false;
                break;
            }
        }

        if (!validAnswers) {
            ++skippedCount;
            continue;
        }

        ids.insert(question.id);
        questions.append(question);
    }

    if (skippedCount > 0) {
        qWarning() << "QuestionDatabase: pominięto niepoprawnych pytań:" << skippedCount;
    }

    // Pusta baza po filtracji jest traktowana jako błąd ładowania.
    if (questions.isEmpty()) {
        error = "Baza nie zawiera prawidłowych pytań.";
        return false;
    }

    return true;
}