#include "ranking.h"
#include "ui_ranking.h"
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QColor>

Ranking::Ranking(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Ranking)
{
    ui->setupUi(this);
    connect(ui->pushButton, &QPushButton::clicked, this, &Ranking::onPushButtonClicked);

    ui->rankingTableWidget->setHorizontalHeaderLabels({"Miejsce", "Gracz", "Punkty"});

    ui->rankingTableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}

Ranking::~Ranking()
{
    delete ui;
}

void Ranking::onPushButtonClicked()
{
    emit backRequested();
}

void Ranking::addPlayer(int place, const QString &nick, int points) {
    int row = ui->rankingTableWidget->rowCount();
    ui->rankingTableWidget->insertRow(row);
    ui->rankingTableWidget->setItem(row, 0, new QTableWidgetItem(QString::number(place)));
    ui->rankingTableWidget->setItem(row, 1, new QTableWidgetItem(nick));
    ui->rankingTableWidget->setItem(row, 2, new QTableWidgetItem(QString::number(points)));

    for (int i = 0; i < 3; i++) {
        ui->rankingTableWidget->item(row, i)->setTextAlignment(Qt::AlignCenter);
    }

    if(place == 1) {
        ui->rankingTableWidget->item(row, 0)->setForeground(QColor("#FFD700"));
    } else if(place == 2) {
        ui->rankingTableWidget->item(row, 0)->setForeground(QColor("#C0C0C0"));
    } else if(place == 3) {
        ui->rankingTableWidget->item(row, 0)->setForeground(QColor("#CD7F32"));
    }
}

void Ranking::clearRanking() {
    ui->rankingTableWidget->setRowCount(0);
}

