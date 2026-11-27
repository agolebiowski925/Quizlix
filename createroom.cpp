#include "createroom.h"
#include "ui_createroom.h"

CreateRoom::CreateRoom(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CreateRoom)
{
    ui->setupUi(this);
    connect(ui->backButton, &QPushButton::clicked, this, &CreateRoom::onBackButtonClicked);
}

CreateRoom::~CreateRoom()
{
    delete ui;
}

void CreateRoom::onBackButtonClicked()
{
    emit backRequested();
}

