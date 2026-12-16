#include "roundresults.h"
#include "ui_roundresults.h"


#include "responsiveui.h"
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QColor>
#include <QBrush>
#include <QStringList>

RoundResults::RoundResults(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::RoundResults)
{
    ui->setupUi(this);
    ResponsiveUi::install(this);

    setupTable();
    resetResults();
}

RoundResults::~RoundResults()
{
    delete ui;
}

void RoundResults::setupTable() {
    ui->resultsTable->setColumnCount(7);
    ui->resultsTable->setHorizontalHeaderLabels({
        "Miejsce",
        "Gracz",
        "Odpowiedź",
        "Poprawnośc",
        "Czas",
        "Punkty rundy",
        "Suma punktów"
    });

    ui->resultsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->resultsTable->verticalHeader()->setVisible(false);
    ui->resultsTable->verticalHeader()->setDefaultSectionSize(45);
    ui->resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->resultsTable->setSelectionMode(QAbstractItemView::NoSelection);
    ui->resultsTable->setSortingEnabled(false);
}

void RoundResults::setRoundInfo(int roundNumber, int totalRounds) {
    finalRound = totalRounds > 0 && roundNumber >= totalRounds;
    ui->roundLabel->setText(QString("Pytanie %1 / %2").arg(roundNumber).arg(totalRounds));
}

void RoundResults::setCorrectAnswer(const QString &answer) {
    ui->correctAnswerLabel->setText("Poprawna odpowiedź: " + answer);
}

void RoundResults::setResults(const QList<RoundResultRow> &results) {
    ui->resultsTable->clearSpans();
    ui->resultsTable->clearContents();
    ui->resultsTable->setRowCount(results.size());

    if(results.isEmpty()) {
        ui->resultsTable->setRowCount(1);

        QTableWidgetItem *item = new QTableWidgetItem("Brak wyników do wyświetlenia");

        item->setTextAlignment(Qt::AlignCenter);

        ui->resultsTable->setSpan(0, 0, 1, 7);
        ui->resultsTable->setItem(0, 0, item);

        return;
    }

    for(int row = 0; row < results.size(); row++) {
        const RoundResultRow &result = results.at(row);

        QString correctness;
        QString answer;
        QString responseTime;

        QColor resultColor;

        if(result.disconnected && !result.answered) {
            correctness = "Rozłączony";
            answer = "-";
            responseTime = "-";

            resultColor = QColor("#FBBF24");
        } else if(!result.answered) {
            correctness = "Brak odpowiedzi";
            answer = "-";
            responseTime = "-";

            resultColor = QColor("#AAB2C5");
        } else {
            answer = result.answer;

            responseTime = QString("%1 s").arg(result.responseTimeMs / 1000.0, 0, 'f', 2);

            if (result.correct) {
                correctness = "Poprawna";
                resultColor = QColor("#62D99B");
            } else {
                correctness = "Błędna";
                resultColor = QColor("#F87171");
            }
        }

        QStringList values = {
            QString::number(result.position),
            result.disconnected ? result.playerName + " (offline)" : result.playerName,
            answer,
            correctness,
            responseTime,
            QString("+%1").arg(result.roundPoints),
            QString::number(result.totalPoints)
        };

        for(int column = 0; column < values.size(); column++) {
            QTableWidgetItem *item = new QTableWidgetItem(values.at(column));

            item->setTextAlignment(Qt::AlignCenter);

            if(column == 3 || column == 5) {
                item->setForeground(QBrush(resultColor));
            }

            ui->resultsTable->setItem(row, column, item);
        }
    }
}

void RoundResults::setTimeRemaining(int sec, int totalSec) {
    totalSec = qMax(1, totalSec);
    sec = qBound(0, sec, totalSec);

    if(finalRound) {
        ui->timerLabel->setText(QString("Ranking końcowy za %1 s").arg(sec));
    } else {
        ui->timerLabel->setText(QString("Następna runda za %1 s").arg(sec));
    }

    ui->timerProgressBar->setRange(0, totalSec);
    ui->timerProgressBar->setValue(sec);
}

void RoundResults::resetResults() {
    finalRound = false;
    ui->resultsTable->clearSpans();
    ui->resultsTable->clearContents();
    ui->resultsTable->setRowCount(0);
    ui->roundLabel->setText("Pytanie -- / --");
    ui->correctAnswerLabel->setText("Poprawna odpowiedź: --");
    ui->timerLabel->setText("Następna runda za -- s");
    ui->timerProgressBar->setRange(0, 100);
    ui->timerProgressBar->setValue(0);
}