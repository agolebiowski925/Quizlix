#include "game.h"
#include "ui_game.h"
#include <QPushButton>

Game::Game(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Game)
{
    ui->setupUi(this);

    connect(ui->answerAButton, &QPushButton::clicked, this, [this]() {
        emit answerSelected(0);
    });

    connect(ui->answerBButton, &QPushButton::clicked, this, [this]() {
        emit answerSelected(1);
    });

    connect(ui->answerCButton, &QPushButton::clicked, this, [this]() {
        emit answerSelected(2);
    });

    connect(ui->answerDButton, &QPushButton::clicked, this, [this]() {
        emit answerSelected(3);
    });
}

Game::~Game()
{
    delete ui;
}