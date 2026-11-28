#pragma once

#include <QByteArray>
#include <QJsonObject> //obsługa klasy JSON

class NetworkMessage
{
public:
    static QByteArray serialize(const QJsonObject& object); //zamiana JSON na bajty

    static QJsonObject deserialize(const QByteArray& message); //zamiana bajtów na JSON
};
