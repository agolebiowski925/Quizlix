#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "createroom.h"
#include "joinroom.h"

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

private slots:
    void onExitButtonClicked();

    void onCreateRoomButtonClicked();

    void onJoinRoomButtonClicked();

    void onJoinRequested(QString nick, QString ip, quint16 port);

private:
    Ui::MainWindow *ui;
    CreateRoom createRoomWindow;
    JoinRoom joinRoomWindow;
};
#endif // MAINWINDOW_H
