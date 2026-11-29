#include "networkmessage.h"

#include <QJsonDocument> //obsługa dokumentów JSON
#include <QJsonParseError> //błedy prasowania JSON

QByteArray NetworkMessage::serialize(const QJsonObject& object)
{
    QJsonDocument document(object);

    QByteArray message = document.toJson(QJsonDocument::Compact);

    message.append('\n');

    return message;
}

QJsonObject NetworkMessage::deserialize(const QByteArray& message)
{
    QJsonParseError error;

    QJsonDocument document =
        QJsonDocument::fromJson(message, &error);

    if (error.error != QJsonParseError::NoError)
    {
        return QJsonObject();
    }

    if (!document.isObject())
    {
        return QJsonObject();
    }

    return document.object();
}
