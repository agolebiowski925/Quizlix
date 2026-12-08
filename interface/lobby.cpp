#include "lobby.h"
#include "ui_lobby.h"

Lobby::Lobby(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Lobby)
{
    ui->setupUi(this);
    connect(ui->startGameButton, &QPushButton::clicked, this, &Lobby::onStartGameButtonClicked);
    connect(ui->leaveRoomButton, &QPushButton::clicked, this, &Lobby::onLeaveRoomButtonClicked);
    ui->playersListWidget->addItem("Gracz1");
    ui->playersListWidget->addItem("Gracz2");
    ui->playersListWidget->addItem("Gracz3");
}

Lobby::~Lobby()
{
    delete ui;
}

void Lobby::onLeaveRoomButtonClicked()
{
    emit leaveRequested();
}


void Lobby::onStartGameButtonClicked()
{
    emit startRequested();
}

