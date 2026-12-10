#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

// Wspólny format komunikatów Quizlix: jeden obiekt JSON zakończony '\n'.
// Zachowujemy istniejące pola na najwyższym poziomie, aby aktualny MainWindow,
// gameplay i interface mogły migrować do rozszerzonego protokołu etapami.
class NetworkMessage
{
public:
    static constexpr int ProtocolVersion = 1;
    static constexpr qsizetype MaxMessageSize = 64 * 1024;

    static QByteArray serialize(const QJsonObject& object);
    static QJsonObject deserialize(const QByteArray& message);

    // Walidacja strukturalna i walidacja poleceń, które klient może wysyłać hostowi.
    static bool validate(const QJsonObject& object, QString* error = nullptr);
    static bool validateClientMessage(const QJsonObject& object,
                                      bool playerAlreadyJoined,
                                      QString* error = nullptr);

    static QJsonObject createError(const QString& code, const QString& message);
};
