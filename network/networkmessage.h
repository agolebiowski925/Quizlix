#pragma once

#include <QByteArray>
#include <QJsonObject>

class NetworkMessage
{
public:
    static QByteArray serialize(const QJsonObject& object);

    static QJsonObject deserialize(const QByteArray& message);
};
