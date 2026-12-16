#ifndef OPPONENTSELECTION_H
#define OPPONENTSELECTION_H

#include <QWidget>
#include <QMap>
#include <QString>

namespace Ui {
class OpponentSelection;
}

class OpponentSelection : public QWidget
{
    Q_OBJECT

public:
    explicit OpponentSelection(QWidget *parent = nullptr);
    ~OpponentSelection();

    void setOpponents(const QMap<int, QString>& players, int ownId);
    void setSelectedPlay(int playId);
    void setSelectedPlay(const QString& playName);
    void setTimeRemaining(int sec);
    void resetSelection();
    void lockSelection();

signals:
    void opponentSelected(int playerId);

private:
    Ui::OpponentSelection *ui;

    void handleSelection();
    void handleConfirm();

    int selectedOpponent = -1;
    bool selectionLocked = false;
};

#endif // OPPONENTSELECTION_H
