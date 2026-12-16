// ============================================================================
// NAGŁÓWKI, KONSTRUKTOR I DESTRUKTOR WIDOKU POCZEKALNI (LOBBY)
// ============================================================================

#include "lobby.h"
#include "ui_lobby.h"


#include "responsiveui.h"
#include <QPushButton>
#include <QPixmap>

Lobby::Lobby(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Lobby)
{
    ui->setupUi(this);
    ResponsiveUi::install(this);

    // Podpięcie przycisków rozpoczęcia gry oraz opuszczenia pokoju
    connect(ui->startGameButton, &QPushButton::clicked,
            this, &Lobby::onStartGameButtonClicked);

    connect(ui->leaveRoomButton, &QPushButton::clicked,
            this, &Lobby::onLeaveRoomButtonClicked);

    ui->playersListWidget->clear();

    setHost(false);
}

Lobby::~Lobby()
{
    delete ui;
}

// ============================================================================
// AKTUALIZACJA LISTY GRACZY I UPRAWNIEŃ HOSTA
// ============================================================================

// Odświeża listę połączonych graczy oraz licznik uczestników w pokoju
void Lobby::setPlayers(const QList<Player>& players)
{
    ui->playersListWidget->clear();

    for (const Player& player : players)
    {
        QString text = QString("%1 - %2 pkt")
        .arg(player.name)
            .arg(player.points);

        ui->playersListWidget->addItem(text);
    }

    ui->roomInfoLabel->setText(
        QString("Liczba graczy: %1").arg(players.size())
        );
}

// Odblokowuje lub blokuje przycisk startu gry w zależności od tego, czy użytkownik jest hostem
void Lobby::setHost(bool host)
{
    ui->startGameButton->setEnabled(host);

    if (host) {
        ui->startGameButton->setStyleSheet(
            "background-color: #3478F6;"
            "color: white;"
            "border: none;"
            "border-radius: 12px;"
            "font-size: 17px;"
            "font-weight: bold;"
            "padding: 12px;"
            );
    }
    else {
        ui->startGameButton->setStyleSheet(
            "background-color: #414552;"
            "color: #888E9E;"
            "border: 1px solid #505463;"
            "border-radius: 8px;"
            );
    }

    ui->phoneJoinFrame->setVisible(host);
}

void Lobby::setPhoneJoinInfo(const QString &url, const QByteArray &qrPng) {
    ui->phoneUrlLabel ->setText(url);
    QPixmap qr;

    if(qr.loadFromData(qrPng, "PNG")) {
        ui->qrCodeLabel->setPixmap(qr);
    } else {
        ui->qrCodeLabel->setText("Kod QR Niedostępny");
    }

    if(url.isEmpty()) {
        ui->phoneUrlLabel->setText("Brak adresu pokoju");
    }
}

// ============================================================================
// OBSŁUGA PRZYCISKÓW INTERFEJSU (OPUSZCZENIE POKOJU I START GRY)
// ============================================================================

void Lobby::onLeaveRoomButtonClicked()
{
    emit leaveRequested();
}

void Lobby::onStartGameButtonClicked()
{
    emit startRequested();
}