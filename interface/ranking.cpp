// ============================================================================
// NAGŁÓWKI, KONSTRUKTOR I DESTRUKTOR WIDOKU RANKINGU KOŃCOWEGO
// ============================================================================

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

    // Podpięcie przycisku powrotu do menu głównego
    connect(ui->pushButton, &QPushButton::clicked,
            this, &Ranking::onPushButtonClicked);

    // Konfiguracja nagłówków oraz rozciągania kolumn tabeli wyników
    ui->rankingTableWidget->setHorizontalHeaderLabels({"Miejsce", "Gracz", "Punkty"});
    ui->rankingTableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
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
void Ranking::addPlayer(int place, const QString &nick, int points)
{
    int row = ui->rankingTableWidget->rowCount();
    ui->rankingTableWidget->insertRow(row);

    ui->rankingTableWidget->setItem(row, 0, new QTableWidgetItem(QString::number(place)));
    ui->rankingTableWidget->setItem(row, 1, new QTableWidgetItem(nick));
    ui->rankingTableWidget->setItem(row, 2, new QTableWidgetItem(QString::number(points)));

    // Wyśrodkowanie tekstu we wszystkich kolumnach dodanego wiersza
    for (int i = 0; i < 3; i++)
    {
        ui->rankingTableWidget->item(row, i)->setTextAlignment(Qt::AlignCenter);
    }

    // Wyróżnienie kolorystyczne pierwszej trójki graczy
    if (place == 1)
    {
        ui->rankingTableWidget->item(row, 0)->setForeground(QColor("#FFD700"));
    }
    else if (place == 2)
    {
        ui->rankingTableWidget->item(row, 0)->setForeground(QColor("#C0C0C0"));
    }
    else if (place == 3)
    {
        ui->rankingTableWidget->item(row, 0)->setForeground(QColor("#CD7F32"));
    }
}

// Usuwa wszystkie wiersze z tabeli rankingu
void Ranking::clearRanking()
{
    ui->rankingTableWidget->setRowCount(0);
}