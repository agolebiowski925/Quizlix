#ifndef JOINROOM_H
#define JOINROOM_H

// ============================================================================
// BIBLIOTEKI QT, DEKLARACJE WYPRZEDZAJĄCE I PRZESTRZEŃ NAZW INTERFEJSU (UI)
// ============================================================================

#include <QWidget>

class QLabel;

namespace Ui {
class JoinRoom;
}

// ============================================================================
// KLASA JOINROOM (EKRAN WYSZUKIWANIA I DOŁĄCZANIA DO ISTNIEJĄCEGO POKOJU GRY)
// ============================================================================

class JoinRoom : public QWidget
{
    Q_OBJECT

public:
    explicit JoinRoom(QWidget *parent = nullptr);
    ~JoinRoom();

    // Aktualizuje stan wyszukiwania pokoju i wyświetla komunikat statusu
    void setSearching(bool searching, const QString& status = QString());

signals:
    // --- Sygnały nawigacji i potwierdzenia dołączenia do pokoju ---
    void backRequested();
    void joinRequested(QString nick);

private slots:
    // --- Sloty obsługujące kliknięcia przycisków w formularzu ---
    void onBackButtonClicked();
    void onJoinButtonClicked();

private:
    // Wskaźnik na wygenerowany interfejs graficzny (joinroom.ui)
    Ui::JoinRoom *ui;

    // Etykieta dynamicznie dodana do układu w celu wyświetlania statusu połączenia
    QLabel *statusLabel;
};

#endif // JOINROOM_H