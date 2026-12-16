#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

// Klasa odpowiada za komunikaty JSON wysyłane między graczami.
class NetworkMessage
{
public:
    static constexpr int ProtocolVersion = 1;
    static constexpr qsizetype MaxMessageSize = 64 * 1024;

    // Zamienia obiekt JSON na tekst do wysłania.
    static QByteArray serialize(const QJsonObject& object);

    // Odczytuje komunikat i zamienia go na obiekt JSON.
    static QJsonObject deserialize(const QByteArray& message);

    // Sprawdza, czy komunikat ma poprawną strukturę.
    static bool validate(const QJsonObject& object, QString* error = nullptr);

    // Sprawdza, czy klient może wysłać dany komunikat.
    static bool validateClientMessage(const QJsonObject& object,
                                      bool playerAlreadyJoined,
                                      QString* error = nullptr);

    // Tworzy komunikat o błędzie.
    static QJsonObject createError(const QString& code, const QString& message);
};
