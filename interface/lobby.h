
#ifndef LOBBY_H
#define LOBBY_H

#include <QWidget>
#include <QList>
#include "../shared/Player.h"

namespace Ui {
class Lobby;
}

class Lobby : public QWidget
{
    Q_OBJECT

public:
    explicit Lobby(QWidget *parent = nullptr);
    ~Lobby();

    void setPlayers(const QList<Player>& players);
    void setHost(bool host);

signals:
    void leaveRequested();
    void startRequested();

private slots:
    void onLeaveRoomButtonClicked();
    void onStartGameButtonClicked();

private:
    Ui::Lobby *ui;
};

#endif // LOBBY_H
