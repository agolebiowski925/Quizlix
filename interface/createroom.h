#ifndef CREATEROOM_H
#define CREATEROOM_H

// ============================================================================
// BIBLIOTEKI QT I DEKLARACJA PRZESTRZENI NAZW INTERFEJSU (UI)
// ============================================================================

#include <QWidget>

namespace Ui {
class CreateRoom;
}

// ============================================================================
// KLASA CREATEROOM (EKRAN KONFIGURACJI I TWORZENIA NOWEGO POKOJU GRY)
// ============================================================================

class CreateRoom : public QWidget
{
    Q_OBJECT

public:
    explicit CreateRoom(QWidget *parent = nullptr);
    ~CreateRoom();

signals:
    // --- Sygnały nawigacji i potwierdzenia utworzenia pokoju ---
    void backRequested();
    void createRequested(int questionCount);

private slots:
    // --- Sloty obsługujące kliknięcia przycisków w formularzu ---
    void onBackButtonClicked();
    void onCreateButtonClicked();

private:
    // Wskaźnik na wygenerowany interfejs graficzny (createroom.ui)
    Ui::CreateRoom *ui;
};

#endif // CREATEROOM_H