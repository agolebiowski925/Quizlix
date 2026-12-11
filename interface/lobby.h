#ifndef LOBBY_H
#define LOBBY_H

// ============================================================================
// BIBLIOTEKI QT, STRUKTURY DANYCH I PRZESTRZEŃ NAZW INTERFEJSU (UI)
// ============================================================================

#include <QWidget>
#include <QList>
#include <QString>
#include <QByteArray>

#include "../shared/Player.h"

namespace Ui {
class Lobby;
}

// ============================================================================
// KLASA LOBBY (EKRAN POCZEKALNI PRZED ROZPOCZĘCIEM ROZGRYWKI)
// ============================================================================

class Lobby : public QWidget
{
    Q_OBJECT

public:
    explicit Lobby(QWidget *parent = nullptr);
    ~Lobby();

    // --- Aktualizacja stanu poczekalni (lista graczy i uprawnienia hosta) ---
    void setPlayers(const QList<Player>& players);
    void setHost(bool host);
    void setPhoneJoinInfo(const QString &url, const QByteArray &qrPng);

signals:
    // --- Sygnały akcji użytkownika (wyjście z pokoju lub start gry) ---
    void leaveRequested();
    void startRequested();

private slots:
    // --- Sloty obsługujące kliknięcia przycisków w interfejsie ---
    void onLeaveRoomButtonClicked();
    void onStartGameButtonClicked();

private:
    // Wskaźnik na wygenerowany interfejs graficzny (lobby.ui)
    Ui::Lobby *ui;
};

#endif // LOBBY_H