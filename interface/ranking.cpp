// ============================================================================
// NAGŁÓWKI, KONSTRUKTOR I DESTRUKTOR WIDOKU RANKINGU KOŃCOWEGO
// ============================================================================

#include "ranking.h"
#include "ui_ranking.h"


#include "responsiveui.h"
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QColor>
#include <QFont>

Ranking::Ranking(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Ranking)
{
    ui->setupUi(this);
    ResponsiveUi::install(this);

    // Podpięcie przycisku powrotu do menu głównego
    connect(ui->pushButton, &QPushButton::clicked,
            this, &Ranking::onPushButtonClicked);

    // Konfiguracja nagłówków oraz rozciągania kolumn tabeli wyników
    ui->rankingTableWidget->setHorizontalHeaderLabels({"Miejsce", "Gracz", "Punkty"});
    ui->rankingTableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->rankingTableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);

    ui->rankingTableWidget->setSelectionMode(QAbstractItemView::NoSelection);

    ui->rankingTableWidget->verticalHeader()->hide();

    ui->rankingTableWidget->verticalHeader()->setDefaultSectionSize(45);

    ui->rankingTableWidget->setAlternatingRowColors(true);

    ui->rankingTableWidget->setSortingEnabled(false);

    clearRanking();
}

Ranking::~Ranking()
{
    delete ui;
}

// ============================================================================
// ZARZĄDZANIE TABELĄ WYNIKÓW I NAWIGACJĄ
// ============================================================================

void Ranking::onPushButtonClicked()
{
    emit backRequested();
}

// Dodaje nowy wiersz z wynikiem gracza i wyróżnia miejsca na podium (złoto, srebro, brąz)
void Ranking::addPlayer(int place, const QString &nick, int points) {
    int row = ui->rankingTableWidget->rowCount();

    ui->rankingTableWidget->insertRow(row);

    ui->rankingTableWidget->setItem(row, 0, new QTableWidgetItem(QString::number(place)));

    ui->rankingTableWidget->setItem(row, 1,new QTableWidgetItem(nick));

    ui->rankingTableWidget->setItem(row, 2,new QTableWidgetItem(QString::number(points)));

    QColor color("#FFFFFF");

    if(place == 1) {
        color = QColor("#FFD700");

        winnerNames.append(nick);
        winnerPoints = points;

        updateWinner();
    } else if(place == 2) {
        color = QColor("#C0C0C0");
    } else if(place == 3) {
        color = QColor("#CD7F32");
    }

    for(int i = 0; i < 3; i++) {
        QTableWidgetItem *item = ui->rankingTableWidget->item(row, i);

        item->setTextAlignment(Qt::AlignCenter);
        item->setForeground(color);

        if(place >= 1 && place <= 3) {
            QFont font = item->font();
            font.setBold(true);
            item->setFont(font);
        }
    }
}

// Usuwa wszystkie wiersze z tabeli rankingu
void Ranking::clearRanking() {
    ui->rankingTableWidget->setRowCount(0);

    winnerNames.clear();
    winnerPoints = 0;

    updateWinner();
}

void Ranking::updateWinner() {
    if(winnerNames.isEmpty()) {
        ui->winnerLabel->setText("Brak zwycięzcy");
        ui->winnerPointsLabel->setText("-- pkt");
        return;
    }

    if(winnerNames.size() == 1) {
        ui->winnerLabel->setText("Zwycięzca: " + winnerNames.first());
    } else {
        ui->winnerLabel->setText("Zwycięzcy: " + winnerNames.join(", "));
    }

    ui->winnerPointsLabel->setText(QString("%1 pkt").arg(winnerPoints));
}