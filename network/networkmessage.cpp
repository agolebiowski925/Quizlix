#include "networkmessage.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QUuid>

namespace
{
// ustawianie komunikatu błędu
bool fail(QString* error, const QString& message)
{
    if (error) {
        *error = message;
    }
    return false;
}

// sprawdzanie liczby całkowitej
bool isInteger(const QJsonValue& value)
{
    if (!value.isDouble()) {
        return false;
    }

    double number = value.toDouble();

    return number >= 0 && number <= 2147483647.0 &&
           number == static_cast<int>(number);
}

// sprawdzanie tekstu
bool validText(const QJsonValue& value, int maximumLength, bool allowEmpty = false)
{
    if (!value.isString()) {
        return false;
    }

    QString text = value.toString();

    if (!allowEmpty && text.trimmed().isEmpty()) {
        return false;
    }

    if (text.size() > maximumLength) {
        return false;
    }

    for (QChar ch : text) {
        if (ch.isNull() || ch.category() == QChar::Other_Control) {
            return false;
        }
    }

    return true;
}
}

QByteArray NetworkMessage::serialize(const QJsonObject& object)
{
    QJsonObject message = object;

    if (!message.contains("v")) {
        message.insert("v", ProtocolVersion);
    }

    if (!message.contains("messageId")) {
        message.insert("messageId", QUuid::createUuid().toString(QUuid::WithoutBraces));
    }

    QByteArray bytes = QJsonDocument(message).toJson(QJsonDocument::Compact);

    if (!bytes.endsWith('\n')) {
        bytes.append('\n');
    }

    return bytes;
}

QJsonObject NetworkMessage::deserialize(const QByteArray& message)
{
    if (message.size() > MaxMessageSize) {
        return {};
    }

    QJsonParseError parseError;
    QJsonDocument document = QJsonDocument::fromJson(message.trimmed(), &parseError);

    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return {};
    }

    return document.object();
}

bool NetworkMessage::validate(const QJsonObject& object, QString* error)
{
    if (object.isEmpty()) {
        return fail(error, "Komunikat JSON jest pusty.");
    }

    QJsonValue typeValue = object.value("type");

    if (!typeValue.isString() || typeValue.toString().isEmpty()) {
        return fail(error, "Brak prawidłowego pola 'type'.");
    }

    if (!isInteger(object.value("v")) ||
        object.value("v").toInt() != ProtocolVersion) {
        return fail(error, "Brak lub nieobsługiwana wersja protokołu.");
    }

    if (!validText(object.value("messageId"), 80)) {
        return fail(error, "Brak prawidłowego messageId.");
    }

    if (object.contains("playerId") && !isInteger(object.value("playerId"))) {
        return fail(error, "Nieprawidłowy playerId.");
    }

    if (object.contains("roundId") && !isInteger(object.value("roundId"))) {
        return fail(error, "Nieprawidłowy roundId.");
    }

    if (object.contains("questionId") && !isInteger(object.value("questionId"))) {
        return fail(error, "Nieprawidłowy questionId.");
    }

    if (object.contains("roomId") && !validText(object.value("roomId"), 80)) {
        return fail(error, "Nieprawidłowy roomId.");
    }

    QString type = typeValue.toString();

    static const QStringList knownTypes = {
        "join", "welcome", "players",
        "game_started", "category_vote_started",
        "category_vote_request", "category_vote",
        "counter_used", "counter_result", "category_vote_result",
        "tactics_available", "tactic_selected",
        "question_started", "question",
        "answer", "answer_result",
        "round_result", "question_end",
        "timer", "ranking",
        "game_finished", "game_over",
        "leave", "room_closed", "error"
    };

    if (!knownTypes.contains(type)) {
        return fail(error, QString("Nieznany typ komunikatu: %1").arg(type));
    }

    // sprawdzanie kategorii
    auto validCategories = [](const QJsonValue& value) {
        if (!value.isArray()) {
            return false;
        }

        QJsonArray array = value.toArray();

        if (array.isEmpty() || array.size() > 64) {
            return false;
        }

        for (const QJsonValue& entry : array) {
            if (entry.isString()) {
                if (entry.toString().trimmed().isEmpty() ||
                    entry.toString().size() > 80) {
                    return false;
                }
            } else if (entry.isObject()) {
                QJsonObject item = entry.toObject();

                if (!validText(item.value("id"), 80) ||
                    !validText(item.value("name"), 100)) {
                    return false;
                }
            } else {
                return false;
            }
        }

        return true;
    };

    // sprawdzanie listy graczy
    auto validPlayers = [](const QJsonValue& value) {
        if (!value.isArray() || value.toArray().size() > 64) {
            return false;
        }

        for (const QJsonValue& entry : value.toArray()) {
            if (!entry.isObject()) {
                return false;
            }

            QJsonObject player = entry.toObject();
            QJsonValue points = player.value("points");

            if (!isInteger(player.value("id")) ||
                !validText(player.value("name"), 20) ||
                !points.isDouble() ||
                points.toDouble() != points.toInt()) {
                return false;
            }
        }

        return true;
    };

    // sprawdzanie danych zależnie od rodzaju komunikatu
    if (type == "join") {
        if (!validText(object.value("playerName"), 20)) {
            return fail(error, "Nick musi mieć od 1 do 20 znaków.");
        }
    }
    else if (type == "category_vote") {
        if (!validText(object.value("category"), 80)) {
            return fail(error, "Brak prawidłowej kategorii.");
        }
    }
    else if (type == "category_vote_request" || type == "category_vote_started") {
        if (!validCategories(object.value("categories"))) {
            return fail(error, "Brak prawidłowej listy kategorii.");
        }
    }
    else if (type == "answer") {
        if (!isInteger(object.value("questionId")) ||
            !isInteger(object.value("answerId"))) {
            return fail(error, "Odpowiedź wymaga prawidłowych questionId i answerId.");
        }
    }
    else if (type == "counter_used") {
        if (object.contains("counterId") &&
            !validText(object.value("counterId"), 80)) {
            return fail(error, "Nieprawidłowy identyfikator kontry.");
        }
    }
    else if (type == "tactic_selected") {
        if (!validText(object.value("tacticId"), 80) ||
            !isInteger(object.value("targetPlayerId"))) {
            return fail(error, "Zagrywka wymaga tacticId i targetPlayerId.");
        }
    }
    else if (type == "welcome") {
        if (!isInteger(object.value("playerId"))) {
            return fail(error, "Nieprawidłowy playerId w welcome.");
        }
    }
    else if (type == "players" || type == "ranking") {
        if (!validPlayers(object.value("players"))) {
            return fail(error, "Komunikat wymaga prawidłowej tablicy players.");
        }
    }
    else if (type == "question" || type == "question_started") {
        QJsonObject question;

        if (object.value("question").isObject()) {
            question = object.value("question").toObject();
        } else {
            question = object;
        }

        QJsonValue answers = question.value("answers");

        if (!isInteger(question.value("id")) ||
            !validText(question.value("text"), 2000) ||
            !answers.isArray() ||
            answers.toArray().isEmpty() ||
            answers.toArray().size() > 8) {
            return fail(error, "Nieprawidłowa struktura pytania.");
        }

        for (const QJsonValue& answer : answers.toArray()) {
            if (!validText(answer, 500)) {
                return fail(error, "Odpowiedzi muszą być tekstem.");
            }
        }
    }
    else if (type == "timer") {
        if (!isInteger(object.value("seconds"))) {
            return fail(error, "Nieprawidłowa wartość timera.");
        }
    }
    else if (type == "tactics_available") {
        QJsonValue tactics = object.value("tactics");

        if (!tactics.isArray() || tactics.toArray().size() > 32) {
            return fail(error, "Brak prawidłowej listy dostępnych zagrywek.");
        }

        if (object.contains("players") && !validPlayers(object.value("players"))) {
            return fail(error, "Nieprawidłowa lista graczy dla zagrywek.");
        }
    }
    else if (type == "question_end") {
        if (!isInteger(object.value("correctAnswer")) ||
            object.value("correctAnswer").toInt() > 7) {
            return fail(error, "Nieprawidłowa poprawna odpowiedź.");
        }
    }
    else if (type == "category_vote_result") {
        if (!validText(object.value("category"), 80) &&
            !validText(object.value("categoryName"), 100)) {
            return fail(error, "Brak zwycięskiej kategorii.");
        }
    }
    else if (type == "answer_result") {
        if (object.contains("correct") &&
            !object.value("correct").isBool()) {
            return fail(error, "Nieprawidłowy wynik odpowiedzi.");
        }
    }
    else if (type == "round_result" || type == "game_finished") {
        if (object.contains("players") && !validPlayers(object.value("players"))) {
            return fail(error, "Nieprawidłowy ranking graczy.");
        }
    }
    else if (type == "error") {
        if (!validText(object.value("code"), 80) ||
            !validText(object.value("message"), 500)) {
            return fail(error, "Nieprawidłowy komunikat błędu.");
        }
    }

    return true;
}

bool NetworkMessage::validateClientMessage(const QJsonObject& object,
                                           bool playerAlreadyJoined,
                                           QString* error)
{
    if (!validate(object, error)) {
        return false;
    }

    QString type = object.value("type").toString();

    if (!playerAlreadyJoined) {
        if (type != "join") {
            return fail(error, "Najpierw należy wysłać komunikat join.");
        }

        return true;
    }

    if (type == "join") {
        return fail(error, "Gracz jest już zarejestrowany.");
    }

    static const QStringList allowed = {
        "category_vote",
        "counter_used",
        "tactic_selected",
        "answer",
        "leave"
    };

    if (!allowed.contains(type)) {
        return fail(error, "Klient nie może wysłać tego rodzaju komunikatu.");
    }

    return true;
}

QJsonObject NetworkMessage::createError(const QString& code, const QString& message)
{
    QJsonObject object;

    object.insert("type", "error");
    object.insert("code", code);
    object.insert("message", message);

    return object;
}
