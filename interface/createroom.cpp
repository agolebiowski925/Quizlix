// ============================================================================
// NAGŁÓWKI, KONSTRUKTOR I DESTRUKTOR WIDOKU TWORZENIA POKOJU
// ============================================================================

#include "createroom.h"
#include "ui_createroom.h"


#include "responsiveui.h"
CreateRoom::CreateRoom(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CreateRoom)
{
    ui->setupUi(this);
    ResponsiveUi::install(this);

    // Podpięcie przycisków interfejsu do odpowiednich slotów
    connect(ui->createButton, &QPushButton::clicked,
            this, &CreateRoom::onCreateButtonClicked);

    connect(ui->backButton, &QPushButton::clicked,
            this, &CreateRoom::onBackButtonClicked);
}

CreateRoom::~CreateRoom()
{
    delete ui;
}

// ============================================================================
// OBSŁUGA PRZYCISKÓW INTERFEJSU (POWRÓT I UTWORZENIE POKOJU)
// ============================================================================

// Zgłoszenie powrotu do poprzedniego ekranu
void CreateRoom::onBackButtonClicked()
{
    emit backRequested();
}

// Pobranie wybranej liczby pytań i wysłanie żądania utworzenia pokoju
void CreateRoom::onCreateButtonClicked()
{
    int questionCount = ui->questionCountSpinBox->value();
    emit createRequested(questionCount);
}