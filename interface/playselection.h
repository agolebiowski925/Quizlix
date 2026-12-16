#ifndef PLAYSELECTION_H
#define PLAYSELECTION_H

#include <QWidget>
#include <QStringList>

namespace Ui {
class PlaySelection;
}

class PlaySelection : public QWidget
{
    Q_OBJECT

public:
    explicit PlaySelection(QWidget *parent = nullptr);
    ~PlaySelection();

    void resetSelection();
    void setOptions(const QStringList& names, const QStringList& descriptions);
    void setTimeRemaining(int sec);
    void lockSelection();

signals:
    void playSelected(int playId);

private:
    Ui::PlaySelection *ui;

    void handleSelection(int playId);
    void handleConfirm();
    int selectedPlay = -1;
    QStringList optionDescriptions;
    bool selectionLocked = false;
};

#endif // PLAYSELECTION_H
