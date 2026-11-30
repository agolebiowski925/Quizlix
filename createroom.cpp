#include "createroom.h"
#include "ui_createroom.h"

CreateRoom::CreateRoom(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CreateRoom)
{
    ui->setupUi(this);
    connect(ui->createButton, &QPushButton::clicked, this, &CreateRoom::onCreateButtonClicked);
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


void CreateRoom::onCreateButtonClicked()
{
    int questionCount = ui->questionCountSpinBox->value();
    emit createRequested(questionCount);
}

