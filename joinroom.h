#ifndef JOINROOM_H
#define JOINROOM_H

#include <QWidget>

namespace Ui {
class JoinRoom;
}

class JoinRoom : public QWidget
{
    Q_OBJECT

public:
    explicit JoinRoom(QWidget *parent = nullptr);
    ~JoinRoom();

signals:
    void backRequested();
    void joinRequested(QString nick, QString ip, quint16 port);

private slots:
    void onBackButtonClicked();

    void onJoinButtonClicked();

private:
    Ui::JoinRoom *ui;
};

#endif // JOINROOM_H
