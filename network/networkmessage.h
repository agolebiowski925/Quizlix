#pragma once

// ============================================================================
// BIBLIOTEKI QT (OBSŁUGA BAJTÓW I FORMATU JSON)
// ============================================================================

#include <QByteArray>
#include <QJsonObject> // Obsługa klasy JSON

// ============================================================================
// KLASA NETWORKMESSAGE (KONWERSJA KOMUNIKATÓW MIĘDZY JSON A BAJTAMI)
// ============================================================================

class NetworkMessage
{
public:
    // Zamiana obiektu JSON na ciąg bajtów gotowy do wysłania przez sieć
    static QByteArray serialize(const QJsonObject& object);

    // Zamiana odebranego ciągu bajtów z powrotem na obiekt JSON
    static QJsonObject deserialize(const QByteArray& message);
};