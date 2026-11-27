#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    connect(&createRoomWindow, &CreateRoom::backRequested, this, [this]() {
        createRoomWindow.hide();
        this->show();
    });
    connect(ui->createRoomButton, &QPushButton::clicked, this, &MainWindow::onCreateRoomButtonClicked);
    connect(ui->exitButton, &QPushButton::clicked, this, &MainWindow::onExitButtonClicked);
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
    hide();
    createRoomWindow.show();
}

