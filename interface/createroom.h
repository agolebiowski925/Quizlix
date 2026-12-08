#ifndef CREATEROOM_H
#define CREATEROOM_H

#include <QWidget>

namespace Ui {
class CreateRoom;
}

class CreateRoom : public QWidget
{
    Q_OBJECT

public:
    explicit CreateRoom(QWidget *parent = nullptr);
    ~CreateRoom();

signals:
    void backRequested();
    void createRequested(int questionCount);

private slots:
    void onBackButtonClicked();

    void onCreateButtonClicked();

private:
    Ui::CreateRoom *ui;
};

#endif // CREATEROOM_H
