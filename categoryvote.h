#ifndef CATEGORYVOTE_H
#define CATEGORYVOTE_H

#include <QWidget>
#include <QStringList>
#include <QMap>

namespace Ui {
class CategoryVote;
}

class CategoryVote : public QWidget
{
    Q_OBJECT

public:
    explicit CategoryVote(QWidget *parent = nullptr);
    ~CategoryVote();

    void setCategories(const QStringList &categories);
    void setTimeRemaining(int seconds);
    void lockVoting();
    void clearTime();
    void setHost(bool host);
    void setVoteCounts(const QMap<QString, int> &counts, int votedPlayers, int totalPlayers);

signals:
    void categorySelected(const QString &category);

private:
    Ui::CategoryVote *ui;

    void handleVote(int index);
    QStringList availableCategories;
    bool hasVoted = false;
    bool votingLocked = true;
    bool isHost = false;
};

#endif // CATEGORYVOTE_H
