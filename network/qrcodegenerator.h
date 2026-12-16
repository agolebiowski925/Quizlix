#pragma once

#include <QByteArray>
#include <QString>

// Klasa służy do generowania kodów QR.
// Obsługuje wersję 3-L i tekst UTF-8 o długości do 53 bajtów.
class QrCodeGenerator
{
public:
    // Generuje kod QR w formacie PNG.
    // scale określa rozmiar kodu, a quietZone szerokość marginesu.
    static QByteArray toPng(const QString& text, int scale = 8, int quietZone = 4);

    // Generuje kod QR w formacie SVG.
    // scale określa rozmiar kodu, a quietZone szerokość marginesu.
    static QByteArray toSvg(const QString& text, int scale = 8, int quietZone = 4);
};
