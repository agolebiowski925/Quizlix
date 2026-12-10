#pragma once

// ============================================================================
// BIBLIOTEKI QT
// ============================================================================

#include <QByteArray>
#include <QString>

// ============================================================================
// KLASA QRCODEGENERATOR – GENEROWANIE KODÓW QR
// ============================================================================

// Niewielki generator kodów QR w wersji 3-L,
// przeznaczony do kodowania lokalnych adresów hosta Quizlix.
// Obsługuje maksymalnie 53 bajty UTF-8, co wystarcza dla adresu IPv4 i portu.
class QrCodeGenerator
{
public:
    // ------------------------------------------------------------------------
    // 1. GENEROWANIE KODU QR W FORMACIE PNG
    // ------------------------------------------------------------------------

    // Generuje kod QR i zwraca go jako dane obrazu PNG.
    // Parametry:
    // - text      – tekst lub adres URL do zakodowania,
    // - scale     – skala pojedynczego modułu kodu QR,
    // - quietZone – szerokość pustego marginesu wokół kodu QR.
    static QByteArray toPng(const QString& text, int scale = 8, int quietZone = 4);

    // ------------------------------------------------------------------------
    // 2. GENEROWANIE KODU QR W FORMACIE SVG
    // ------------------------------------------------------------------------

    // Generuje kod QR i zwraca go jako dane grafiki wektorowej SVG.
    // Parametry:
    // - text      – tekst lub adres URL do zakodowania,
    // - scale     – skala pojedynczego modułu kodu QR,
    // - quietZone – szerokość pustego marginesu wokół kodu QR.
    static QByteArray toSvg(const QString& text, int scale = 8, int quietZone = 4);
};