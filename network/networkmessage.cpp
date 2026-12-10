#include "networkmessage.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QUuid>

namespace
{
bool fail(QString* error, const QString& message)
{
    if (error)
        *error = message;
    return false;
}

bool isInteger(const QJsonValue& value)
{
    if (!value.isDouble())
        return false;
    const double number = value.toDouble();
    return number >= 0 && number <= 2147483647.0 && number == static_cast<int>(number);
}

bool validText(const QJsonValue& value, int maximumLength, bool allowEmpty = false)
{
    if (!value.isString())
        return false;
    const QString text = value.toString();
    if (!allowEmpty && text.trimmed().isEmpty())
        return false;
    if (text.size() > maximumLength)
        return false;
    for (QChar ch : text) {
        if (ch.isNull() || ch.category() == QChar::Other_Control)
            return false;
    }
    return true;
}
}

QByteArray NetworkMessage::serialize(const QJsonObject& object)
{
    QJsonObject message = object;
    if (!message.contains(QStringLiteral("v")))
        message.insert(QStringLiteral("v"), ProtocolVersion);
    if (!message.contains(QStringLiteral("messageId")))
        message.insert(QStringLiteral("messageId"), QUuid::createUuid().toString(QUuid::WithoutBraces));

    QByteArray bytes = QJsonDocument(message).toJson(QJsonDocument::Compact);
    if (!bytes.endsWith('\n'))
        bytes.append('\n');
    return bytes;
}

QJsonObject NetworkMessage::deserialize(const QByteArray& message)
{
    if (message.size() > MaxMessageSize)
        return {};

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(message.trimmed(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return {};
    return document.object();
}

bool NetworkMessage::validate(const QJsonObject& object, QString* error)
{
    if (object.isEmpty())
        return fail(error, QStringLiteral("Komunikat JSON jest pusty."));

    const QJsonValue typeValue = object.value(QStringLiteral("type"));
    if (!typeValue.isString() || typeValue.toString().isEmpty())
        return fail(error, QStringLiteral("Brak prawidłowego pola 'type'."));

    if (!isInteger(object.value(QStringLiteral("v"))) ||
        object.value(QStringLiteral("v")).toInt() != ProtocolVersion)
        return fail(error, QStringLiteral("Brak lub nieobsługiwana wersja protokołu."));

    if (!validText(object.value(QStringLiteral("messageId")), 80))
        return fail(error, QStringLiteral("Brak prawidłowego messageId."));

    if (object.contains(QStringLiteral("playerId")) &&
        !isInteger(object.value(QStringLiteral("playerId"))))
        return fail(error, QStringLiteral("Nieprawidłowy playerId."));
    if (object.contains(QStringLiteral("roundId")) &&
        !isInteger(object.value(QStringLiteral("roundId"))))
        return fail(error, QStringLiteral("Nieprawidłowy roundId."));
    if (object.contains(QStringLiteral("questionId")) &&
        !isInteger(object.value(QStringLiteral("questionId"))))
        return fail(error, QStringLiteral("Nieprawidłowy questionId."));
    if (object.contains(QStringLiteral("roomId")) &&
        !validText(object.value(QStringLiteral("roomId")), 80))
        return fail(error, QStringLiteral("Nieprawidłowy roomId."));

    const QString type = typeValue.toString();
    static const QStringList knownTypes = {
        QStringLiteral("join"), QStringLiteral("welcome"), QStringLiteral("players"),
        QStringLiteral("game_started"), QStringLiteral("category_vote_started"),
        QStringLiteral("category_vote_request"), QStringLiteral("category_vote"),
        QStringLiteral("counter_used"), QStringLiteral("category_vote_result"),
        QStringLiteral("tactics_available"), QStringLiteral("tactic_selected"),
        QStringLiteral("question_started"), QStringLiteral("question"),
        QStringLiteral("answer"), QStringLiteral("answer_result"),
        QStringLiteral("round_result"), QStringLiteral("question_end"),
        QStringLiteral("timer"), QStringLiteral("ranking"),
        QStringLiteral("game_finished"), QStringLiteral("game_over"),
        QStringLiteral("leave"), QStringLiteral("room_closed"), QStringLiteral("error")
    };
    if (!knownTypes.contains(type))
        return fail(error, QStringLiteral("Nieznany typ komunikatu: %1").arg(type));

    const auto validCategories = [](const QJsonValue& value) {
        if (!value.isArray())
            return false;
        const QJsonArray array = value.toArray();
        if (array.isEmpty() || array.size() > 64)
            return false;
        for (const QJsonValue& entry : array) {
            if (entry.isString()) {
                if (entry.toString().trimmed().isEmpty() || entry.toString().size() > 80)
                    return false;
            } else if (entry.isObject()) {
                const QJsonObject item = entry.toObject();
                if (!validText(item.value(QStringLiteral("id")), 80) ||
                    !validText(item.value(QStringLiteral("name")), 100))
                    return false;
            } else {
                return false;
            }
        }
        return true;
    };

    const auto validPlayers = [](const QJsonValue& value) {
        if (!value.isArray() || value.toArray().size() > 64)
            return false;
        for (const QJsonValue& entry : value.toArray()) {
            if (!entry.isObject())
                return false;
            const QJsonObject player = entry.toObject();
            const QJsonValue points = player.value(QStringLiteral("points"));
            if (!isInteger(player.value(QStringLiteral("id"))) ||
                !validText(player.value(QStringLiteral("name")), 20) ||
                !points.isDouble() || points.toDouble() != points.toInt())
                return false;
        }
        return true;
    };

    if (type == QStringLiteral("join")) {
        if (!validText(object.value(QStringLiteral("playerName")), 20))
            return fail(error, QStringLiteral("Nick musi mieć od 1 do 20 znaków."));
    } else if (type == QStringLiteral("category_vote")) {
        if (!validText(object.value(QStringLiteral("category")), 80))
            return fail(error, QStringLiteral("Brak prawidłowej kategorii."));
    } else if (type == QStringLiteral("category_vote_request") ||
               type == QStringLiteral("category_vote_started")) {
        if (!validCategories(object.value(QStringLiteral("categories"))))
            return fail(error, QStringLiteral("Brak prawidłowej listy kategorii."));
    } else if (type == QStringLiteral("answer")) {
        if (!isInteger(object.value(QStringLiteral("questionId"))) ||
            !isInteger(object.value(QStringLiteral("answerId"))))
            return fail(error, QStringLiteral("Odpowiedź wymaga prawidłowych questionId i answerId."));
    } else if (type == QStringLiteral("counter_used")) {
        if (object.contains(QStringLiteral("counterId")) &&
            !validText(object.value(QStringLiteral("counterId")), 80))
            return fail(error, QStringLiteral("Nieprawidłowy identyfikator kontry."));
    } else if (type == QStringLiteral("tactic_selected")) {
        if (!validText(object.value(QStringLiteral("tacticId")), 80) ||
            !isInteger(object.value(QStringLiteral("targetPlayerId"))))
            return fail(error, QStringLiteral("Zagrywka wymaga tacticId i targetPlayerId."));
    } else if (type == QStringLiteral("welcome")) {
        if (!isInteger(object.value(QStringLiteral("playerId"))))
            return fail(error, QStringLiteral("Nieprawidłowy playerId w welcome."));
    } else if (type == QStringLiteral("players") || type == QStringLiteral("ranking")) {
        if (!validPlayers(object.value(QStringLiteral("players"))))
            return fail(error, QStringLiteral("Komunikat wymaga prawidłowej tablicy players."));
    } else if (type == QStringLiteral("question") || type == QStringLiteral("question_started")) {
        const QJsonObject question = object.value(QStringLiteral("question")).isObject()
                                         ? object.value(QStringLiteral("question")).toObject()
                                         : object;
        if (!isInteger(question.value(QStringLiteral("id"))) ||
            !validText(question.value(QStringLiteral("text")), 2000) ||
            !question.value(QStringLiteral("answers")).isArray() ||
            question.value(QStringLiteral("answers")).toArray().isEmpty() ||
            question.value(QStringLiteral("answers")).toArray().size() > 8) {
            return fail(error, QStringLiteral("Nieprawidłowa struktura pytania."));
        }
        for (const QJsonValue& answer : question.value(QStringLiteral("answers")).toArray()) {
            if (!validText(answer, 500))
                return fail(error, QStringLiteral("Odpowiedzi muszą być tekstem."));
        }
    } else if (type == QStringLiteral("timer")) {
        if (!isInteger(object.value(QStringLiteral("seconds"))))
            return fail(error, QStringLiteral("Nieprawidłowa wartość timera."));
    } else if (type == QStringLiteral("tactics_available")) {
        if (!object.value(QStringLiteral("tactics")).isArray() ||
            object.value(QStringLiteral("tactics")).toArray().size() > 32)
            return fail(error, QStringLiteral("Brak prawidłowej listy dostępnych zagrywek."));
        if (object.contains(QStringLiteral("players")) &&
            !validPlayers(object.value(QStringLiteral("players"))))
            return fail(error, QStringLiteral("Nieprawidłowa lista graczy dla zagrywek."));
    } else if (type == QStringLiteral("question_end")) {
        if (!isInteger(object.value(QStringLiteral("correctAnswer"))) ||
            object.value(QStringLiteral("correctAnswer")).toInt() > 7)
            return fail(error, QStringLiteral("Nieprawidłowa poprawna odpowiedź."));
    } else if (type == QStringLiteral("category_vote_result")) {
        if (!validText(object.value(QStringLiteral("category")), 80) &&
            !validText(object.value(QStringLiteral("categoryName")), 100))
            return fail(error, QStringLiteral("Brak zwycięskiej kategorii."));
    } else if (type == QStringLiteral("answer_result")) {
        if (object.contains(QStringLiteral("correct")) &&
            !object.value(QStringLiteral("correct")).isBool())
            return fail(error, QStringLiteral("Nieprawidłowy wynik odpowiedzi."));
    } else if (type == QStringLiteral("round_result") || type == QStringLiteral("game_finished")) {
        if (object.contains(QStringLiteral("players")) &&
            !validPlayers(object.value(QStringLiteral("players"))))
            return fail(error, QStringLiteral("Nieprawidłowy ranking graczy."));
    } else if (type == QStringLiteral("error")) {
        if (!validText(object.value(QStringLiteral("code")), 80) ||
            !validText(object.value(QStringLiteral("message")), 500))
            return fail(error, QStringLiteral("Nieprawidłowy komunikat błędu."));
    }

    return true;
}

bool NetworkMessage::validateClientMessage(const QJsonObject& object,
                                           bool playerAlreadyJoined,
                                           QString* error)
{
    if (!validate(object, error))
        return false;

    const QString type = object.value(QStringLiteral("type")).toString();
    if (!playerAlreadyJoined) {
        if (type != QStringLiteral("join"))
            return fail(error, QStringLiteral("Najpierw należy wysłać komunikat join."));
        return true;
    }

    if (type == QStringLiteral("join"))
        return fail(error, QStringLiteral("Gracz jest już zarejestrowany."));

    static const QStringList allowed = {
        QStringLiteral("category_vote"),
        QStringLiteral("counter_used"),
        QStringLiteral("tactic_selected"),
        QStringLiteral("answer"),
        QStringLiteral("leave")
    };

    if (!allowed.contains(type))
        return fail(error, QStringLiteral("Klient nie może wysłać tego rodzaju komunikatu."));

    return true;
}

QJsonObject NetworkMessage::createError(const QString& code, const QString& message)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("error"));
    object.insert(QStringLiteral("code"), code);
    object.insert(QStringLiteral("message"), message);
    return object;
}
