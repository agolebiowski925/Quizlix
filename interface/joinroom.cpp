// ============================================================================
// NAGŁÓWKI, KONSTRUKTOR I DESTRUKTOR WIDOKU DOŁĄCZANIA DO POKOJU
// ============================================================================

#include "joinroom.h"
#include "ui_joinroom.h"


#include "responsiveui.h"
#include <QMessageBox>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

JoinRoom::JoinRoom(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::JoinRoom)
    , statusLabel(new QLabel(this))
{
    ui->setupUi(this);
    ResponsiveUi::install(this);

    // ------------------------------------------------------------------------
    // KONFIGURACJA INTERFEJSU (UKRYCIE PÓL RĘCZNEGO IP/PORTU I DODANIE STATUSU)
    // ------------------------------------------------------------------------

    ui->ipInput->hide();
    ui->portSpinBox->hide();

    if (QWidget *label = findChild<QWidget*>("label_2"))
    {
        label->hide();
    }

    if (QWidget *label = findChild<QWidget*>("label_3"))
    {
        label->hide();
    }

    statusLabel->setStyleSheet("color: #AAB2C5; font-size: 15px;");
    statusLabel->setAlignment(Qt::AlignCenter);
    ui->verticalLayout->insertWidget(3, statusLabel);
    statusLabel->setText("Wpisz nick i kliknij Dołącz. Pokój zostanie wyszukany automatycznie.");

    // ------------------------------------------------------------------------
    // PODPIĘCIE PRZYCISKÓW DOŁĄCZANIA I POWROTU
    // ------------------------------------------------------------------------

    connect(ui->joinButton, &QPushButton::clicked,
            this, &JoinRoom::onJoinButtonClicked);

    connect(ui->backButton, &QPushButton::clicked,
            this, &JoinRoom::onBackButtonClicked);

}

JoinRoom::~JoinRoom()
{
    delete ui;
}

// ============================================================================
// AKTUALIZACJA STANU WYSZUKIWANIA POKOJU
// ============================================================================

// Blokuje lub odblokowuje przycisk dołączania i aktualizuje komunikat statusu
void JoinRoom::setSearching(bool searching, const QString& status)
{
    ui->joinButton->setEnabled(!searching);

    statusLabel->setText(
        status.isEmpty()
            ? (searching ? "Wyszukiwanie pokoju w sieci lokalnej..." : "Wpisz nick i kliknij Dołącz.")
            : status
        );
}

// ============================================================================
// OBSŁUGA PRZYCISKÓW FORMULARZA (POWRÓT I WALIDACJA NICKU)
// ============================================================================

void JoinRoom::onBackButtonClicked()
{
    emit backRequested();
}

// Sprawdza poprawność wpisanego nicku i zgłasza chęć dołączenia do gry
void JoinRoom::onJoinButtonClicked()
{
    const QString nick = ui->nickInput->text().trimmed();

    if (nick.isEmpty())
    {
        QMessageBox::warning(this, "Błąd", "Wpisz swój nick.");
        return;
    }

    if (nick.size() > 20)
    {
        QMessageBox::warning(this, "Błąd", "Nick może mieć maksymalnie 20 znaków.");
        return;
    }

    emit joinRequested(nick);
}