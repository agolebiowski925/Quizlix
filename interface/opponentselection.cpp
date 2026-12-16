#include "opponentselection.h"
#include "ui_opponentselection.h"

#include "responsiveui.h"
#include <QListWidgetItem>

OpponentSelection::OpponentSelection(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::OpponentSelection)
{
    ui->setupUi(this);
    ResponsiveUi::install(this);

    connect(ui->opponentsList, &QListWidget::itemSelectionChanged, this, &OpponentSelection::handleSelection);

    connect(ui->confirmButton, &QPushButton::clicked, this, &OpponentSelection::handleConfirm);

    resetSelection();
}

OpponentSelection::~OpponentSelection()
{
    delete ui;
}

void OpponentSelection::setOpponents(const QMap<int, QString>& players, int ownId) {
    resetSelection();

    for(auto it = players.cbegin(); it != players.cend(); ++it) {
        if(it.key() == ownId) {
            continue;
        }

        QListWidgetItem* item = new QListWidgetItem(it.value());

        item->setData(Qt::UserRole, it.key());
        ui->opponentsList->addItem(item);
    }

    if(ui->opponentsList->count() == 0) {
        ui->feedbackLabel->setText("Brak dostępnych przeciwników");
    }
}

void OpponentSelection::setSelectedPlay(int playId) {
    QString playName;

    switch(playId) {
    case 0:
        playName = "Usunięcie liter";
        break;

    case 1:
        playName = "Kilkukrotne kliknięcie";
        break;

    case 2:
        playName = "Zasłonięcie odpowiedzi";
        break;

    default:
        playName = "---";
        break;
    }

    ui->selectedPlayLabel->setText("Wybrana zagrywka: " + playName);
}

void OpponentSelection::setSelectedPlay(const QString& playName) {
    ui->selectedPlayLabel->setText("Wybrana zagrywka: " + playName);
}

void OpponentSelection::handleSelection() {
    if(selectionLocked) {
        return;
    }

    QList<QListWidgetItem*> selected = ui->opponentsList->selectedItems();

    if(selected.isEmpty()) {
        selectedOpponent = -1;

        ui->confirmButton->setEnabled(false);

        ui->feedbackLabel->setText("Wybierz przeciwnika z listy");

        return;
    }

    QListWidgetItem* item = selected.first();

    selectedOpponent = item->data(Qt::UserRole).toInt();

    ui->feedbackLabel->setText("Wybrany przeciwnik: " + item->text());

    ui->confirmButton->setEnabled(true);
}

void OpponentSelection::handleConfirm() {
    if(selectedOpponent == -1 || selectionLocked) {
        return;
    }

    lockSelection();

    ui->feedbackLabel->setText("Zatwierdzono przeciwnika");

    emit opponentSelected(selectedOpponent);
}

void OpponentSelection::lockSelection() {
    selectionLocked = true;

    ui->opponentsList->setEnabled(false);
    ui->confirmButton->setEnabled(false);
}

void OpponentSelection::resetSelection() {
    selectionLocked = false;
    selectedOpponent = -1;

    ui->opponentsList->clear();
    ui->opponentsList->setEnabled(true);

    ui->confirmButton->setEnabled(false);

    ui->feedbackLabel->setText("Wybierz przeciwnika z listy");

    ui->selectedPlayLabel->setText("Wybrana zagrywka: ---");

    ui->timerLabel->setText("20 s");
}

void OpponentSelection::setTimeRemaining(int sec) {
    ui->timerLabel->setText(QString::number(sec) + " s");
}
