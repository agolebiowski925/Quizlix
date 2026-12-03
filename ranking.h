#ifndef RANKING_H
#define RANKING_H

#include <QWidget>
#include <QString>

namespace Ui {
class Ranking;
}

class Ranking : public QWidget
{
    Q_OBJECT

public:
    explicit Ranking(QWidget *parent = nullptr);
    ~Ranking();

    void addPlayer(int place, const QString &nick, int points);

    void clearRanking();

signals:
    void backRequested();

private slots:
    void onPushButtonClicked();

private:
    Ui::Ranking *ui;
};

#endif // RANKING_H
