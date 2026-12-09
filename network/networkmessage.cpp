// ============================================================================
// NAGŁÓWKI I BIBLIOTEKI QT (OBSŁUGA FORMATU JSON)
// ============================================================================

#include "networkmessage.h"

#include <QJsonDocument>   // Obsługa dokumentów JSON
#include <QJsonParseError> // Obsługa błędów parsowania JSON

// ============================================================================
// SERIALIZACJA I DESERIALIZACJA WIADOMOŚCI SIECIOWYCH
// ============================================================================

// Zamienia obiekt JSON na kompaktowy ciąg bajtów zakończony znakiem nowej linii ('\n')
QByteArray NetworkMessage::serialize(const QJsonObject& object)
{
    QJsonDocument document(object);

    QByteArray message = document.toJson(QJsonDocument::Compact);
    message.append('\n');

    return message;
}

// Zamienia odebrany ciąg bajtów z powrotem na obiekt JSON (z walidacją poprawności)
QJsonObject NetworkMessage::deserialize(const QByteArray& message)
{
    QJsonParseError error;
    QJsonDocument document = QJsonDocument::fromJson(message, &error);

    // Zwracamy pusty obiekt, jeśli wystąpił błąd parsowania lub dane nie są obiektem JSON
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