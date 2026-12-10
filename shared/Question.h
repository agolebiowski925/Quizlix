#pragma once

#include <QString>
#include <QStringList>

struct Question
{
    int id = 0;
    QString category;
    QString text;
    QStringList answers;
    int correctAnswer = -1;
    QString difficulty = "Medium";
};
