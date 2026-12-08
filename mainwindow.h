#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "interface/createroom.h"
#include "interface/joinroom.h"
#include "interface/lobby.h"
#include "interface/game.h"
#include "interface/ranking.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void showRanking();

private slots:
    void onExitButtonClicked();

    void onCreateRoomButtonClicked();

    void onJoinRoomButtonClicked();

    void onJoinRequested(QString nick, QString ip, quint16 port);

private:
    Ui::MainWindow *ui;
    CreateRoom createRoomWindow;
    JoinRoom joinRoomWindow;
    Lobby lobbyWindow;
    Game gameWindow;
    Ranking rankingWindow;
};
#endif // MAINWINDOW_H
