#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    connect(ui->joinRoomButton, &QPushButton::clicked, this, &MainWindow::onJoinRoomButtonClicked);
    connect(&createRoomWindow, &CreateRoom::backRequested, this, [this]() {
        createRoomWindow.hide();
        this->show();
    });
    connect(&joinRoomWindow, &JoinRoom::backRequested, this, [this]() {
        joinRoomWindow.hide();
        this->show();
    });
    connect(&lobbyWindow, &Lobby::leaveRequested, this, [this]() {
        lobbyWindow.hide();
        this->show();
    });
    connect(&createRoomWindow, &CreateRoom::createRequested, this, [this](int questionCount) {
        qDebug() << "Liczba pytań:" << questionCount;

        createRoomWindow.hide();
        lobbyWindow.show();
    });
    connect(&lobbyWindow, &Lobby::startRequested, this, [this]() {
        lobbyWindow.hide();
        gameWindow.show();
    });
    connect(&gameWindow, &Game::answerSelected, this, [](int answerIndex) {
        qDebug() << "Wybrano odpowiedź:" << answerIndex;
    });
    connect(&joinRoomWindow, &JoinRoom::joinRequested, this, &MainWindow::onJoinRequested);
    connect(ui->createRoomButton, &QPushButton::clicked, this, &MainWindow::onCreateRoomButtonClicked);
    connect(ui->exitButton, &QPushButton::clicked, this, &MainWindow::onExitButtonClicked);
    connect(&rankingWindow, &Ranking::backRequested, this, [this]() {
        rankingWindow.hide();
        rankingWindow.clearRanking();
        gameWindow.clearQuestion();
        this->show();
    });

}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onExitButtonClicked()
{
    close();
}


void MainWindow::onCreateRoomButtonClicked()
{
    this->hide();
    createRoomWindow.show();
}


void MainWindow::onJoinRoomButtonClicked()
{
    this->hide();
    joinRoomWindow.show();
}

void MainWindow::onJoinRequested(QString nick, QString ip, quint16 port)
{
    qDebug() << "Nick:" << nick;
    qDebug() << "IP:" << ip;
    qDebug() << "Port:" << port;

    joinRoomWindow.hide();
    lobbyWindow.show();
}

void MainWindow::showRanking() {
    gameWindow.hideResults();
    gameWindow.hide();
    rankingWindow.show();
}

