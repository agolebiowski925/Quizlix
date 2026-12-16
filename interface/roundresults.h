#ifndef ROUNDRESULTS_H
#define ROUNDRESULTS_H

#include <QWidget>
#include <QList>
#include <QString>

struct RoundResultRow {
    int playerId = -1;
    QString playerName;
    QString answer;
    bool answered = false;
    bool correct = false;
    int responseTimeMs = 0;
    int roundPoints = 0;
    int totalPoints = 0;
    int position = 0;
    bool disconnected = false;
};

namespace Ui {
class RoundResults;
}

class RoundResults : public QWidget
{
    Q_OBJECT

public:
    explicit RoundResults(QWidget *parent = nullptr);
    ~RoundResults();

    void setRoundInfo(int roundNumber, int totalRounds);
    void setCorrectAnswer(const QString &answer);
    void setResults(const QList<RoundResultRow> &results);
    void setTimeRemaining(int sec, int totalSec);
    void resetResults();

private:
    Ui::RoundResults *ui;

    void setupTable();
    bool finalRound = false;
};

#endif // ROUNDRESULTS_H
