#include "joinroom.h"
#include "ui_joinroom.h"
#include <QMessageBox>
#include <QHostAddress>

JoinRoom::JoinRoom(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::JoinRoom)
{
    ui->setupUi(this);
    connect(ui->joinButton, &QPushButton::clicked, this, &JoinRoom::onJoinButtonClicked);
    connect(ui->backButton, &QPushButton::clicked, this, &JoinRoom::onBackButtonClicked);
}

JoinRoom::~JoinRoom()
{
    delete ui;
}

void JoinRoom::onBackButtonClicked()
{
    emit backRequested();
}


void JoinRoom::onJoinButtonClicked()
{
    QString nick = ui->nickInput->text().trimmed();
    QString ip = ui->ipInput->text().trimmed();
    quint16 port = ui->portSpinBox->value();

    if(nick.isEmpty()) {
        QMessageBox::warning(this, "Błąd", "Wpisz swój nick.");
        return;
    }

    if(ip.isEmpty()) {
        QMessageBox::warning(this, "Błąd", "Wpisz adres IP hosta.");
        return;
    }

    QHostAddress address;

    if(!address.setAddress(ip)) {
        QMessageBox::warning(this, "Błąd", "Niepoprawny adres IP.");
        return;
    }

    emit joinRequested(nick, ip, port);
}

