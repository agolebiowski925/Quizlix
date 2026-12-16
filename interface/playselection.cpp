#include "playselection.h"
#include "ui_playselection.h"


#include "responsiveui.h"
PlaySelection::PlaySelection(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PlaySelection)
{
    ui->setupUi(this);
    ResponsiveUi::install(this);
    ui->descriptionLabel->hide();

    connect(ui->play1Button, &QPushButton::clicked, this, [this]() {
        handleSelection(0);
    });

    connect(ui->play2Button, &QPushButton::clicked, this, [this]() {
        handleSelection(1);
    });

    connect(ui->play3Button, &QPushButton::clicked, this, [this]() {
        handleSelection(2);
    });

    connect(ui->confirmButton, &QPushButton::clicked, this, &PlaySelection::handleConfirm);

    resetSelection();
}

PlaySelection::~PlaySelection()
{
    delete ui;
}

void PlaySelection::handleSelection(int playId) {
    if(selectionLocked) {
        return;
    }

    selectedPlay = playId;

    ui->descriptionLabel->setText(optionDescriptions.value(playId, "Wybrana zagrywka"));

    ui->confirmButton->setEnabled(true);
}

void PlaySelection::handleConfirm() {
    if(selectedPlay == -1 || selectionLocked) {
        return;
    }

    lockSelection();

    emit playSelected(selectedPlay);
}

void PlaySelection::lockSelection() {
    selectionLocked = true;

    ui->play1Button->setEnabled(false);
    ui->play2Button->setEnabled(false);
    ui->play3Button->setEnabled(false);
    ui->confirmButton->setEnabled(false);
}

void PlaySelection::resetSelection() {
    selectedPlay = -1;
    selectionLocked = false;

    QPushButton* buttons[] = {
        ui->play1Button,
        ui->play2Button,
        ui->play3Button
    };

    for(QPushButton* button : buttons) {
        button->setAutoExclusive(false);
        button->setChecked(false);
        button->setAutoExclusive(true);
        button->setEnabled(true);
    }

    ui->confirmButton->setEnabled(false);

    ui->descriptionLabel->setText("Wybierz zagrywkę aby zobaczyć jej opis");

    ui->timerLabel->setText("10s");
}

void PlaySelection::setOptions(const QStringList& names, const QStringList& descriptions) {
    QPushButton* buttons[] = { ui->play1Button, ui->play2Button, ui->play3Button };
    optionDescriptions = descriptions;
    for (int i = 0; i < 3; ++i) {
        const bool available = i < names.size();
        buttons[i]->setVisible(available);
        buttons[i]->setEnabled(available);
        if (available) buttons[i]->setText(names.at(i));
    }
}

void PlaySelection::setTimeRemaining(int sec) {
    ui->timerLabel->setText(QString::number(sec) + " s ");
}