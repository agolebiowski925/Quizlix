#pragma once

#include <QString>
#include <QVariantMap>

enum class TrickEffectType {
    RemoveEveryFourthLetter,
    MultiClickReveal,
    CoverAnswer,
    FakeDelayBanner
};

struct Trick {
    QString id;
    QString name;
    QString description;
    TrickEffectType effectType = TrickEffectType::RemoveEveryFourthLetter;
    QVariantMap parameters;
    int targetPlayerId = 0;
    int sourcePlayerId = 0;
};