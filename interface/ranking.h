#ifndef RANKING_H
#define RANKING_H

// ============================================================================
// BIBLIOTEKI QT I PRZESTRZEŃ NAZW INTERFEJSU (UI)
// ============================================================================

#include <QWidget>
#include <QString>
#include <QStringList>

namespace Ui {
class Ranking;
}

// ============================================================================
// KLASA RANKING (EKRAN PODSUMOWANIA GRY I TABELI WYNIKÓW KOŃCOWYCH)
// ============================================================================

class Ranking : public QWidget
{
    Q_OBJECT

public:
    explicit Ranking(QWidget *parent = nullptr);
    ~Ranking();

    // --- Zarządzanie wpisami w tabeli wyników ---
    void addPlayer(int place, const QString &nick, int points);
    void clearRanking();

signals:
    // Sygnał zgłoszenia powrotu do menu głównego
    void backRequested();

private slots:
    // Slot obsługujący kliknięcie przycisku powrotu
    void onPushButtonClicked();

private:
    // Wskaźnik na wygenerowany interfejs graficzny (ranking.ui)
    Ui::Ranking *ui;

    QStringList winnerNames;
    int winnerPoints = 0;
    void updateWinner();
};

#endif // RANKING_H