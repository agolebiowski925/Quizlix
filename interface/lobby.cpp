
#include "lobby.h"
#include "ui_lobby.h"

#include <QPushButton>

Lobby::Lobby(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Lobby)
{
    ui->setupUi(this);

    connect(ui->startGameButton, &QPushButton::clicked,
            this, &Lobby::onStartGameButtonClicked);

    connect(ui->leaveRoomButton, &QPushButton::clicked,
            this, &Lobby::onLeaveRoomButtonClicked);

    ui->playersListWidget->clear();
}

Lobby::~Lobby()
{
    delete ui;
}

void Lobby::setPlayers(const QList<Player>& players)
{
    ui->playersListWidget->clear();

    for (const Player& player : players)
    {
        QString text = QString("%1 - %2 pkt")
        .arg(player.name)
            .arg(player.points);

        ui->playersListWidget->addItem(text);
    }

    ui->roomInfoLabel->setText(
        QString("Liczba graczy: %1").arg(players.size())
        );
}

void Lobby::setHost(bool host)
{
    ui->startGameButton->setEnabled(host);
}

void Lobby::onLeaveRoomButtonClicked()
{
    emit leaveRequested();
}

void Lobby::onStartGameButtonClicked()
{
    emit startRequested();
}
