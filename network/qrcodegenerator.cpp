// ============================================================================
// PLIK: QRCODEGENERATOR.CPP
// IMPLEMENTACJA GENERATORA KODÓW QR
// ============================================================================

#include "qrcodegenerator.h"

// ============================================================================
// BIBLIOTEKI QT
// ============================================================================

#include <QBuffer>
#include <QImage>
#include <QPainter>

// ============================================================================
// BIBLIOTEKI STANDARDOWE C++
// ============================================================================

#include <algorithm>
#include <array>
#include <cstdlib>
#include <vector>

// ============================================================================
// PRZESTRZEŃ ANONIMOWA – FUNKCJE POMOCNICZE GENERATORA QR
// ============================================================================

namespace
{
// ------------------------------------------------------------------------
// 1. STAŁE I STRUKTURY KODU QR
// ------------------------------------------------------------------------

// Wersja 3 kodu QR o rozmiarze 29 x 29 modułów.
constexpr int Version = 3;
constexpr int Size = 17 + 4 * Version; // 29

// Liczba bajtów danych i korekcji błędów dla poziomu L.
constexpr int DataCodewords = 55;
constexpr int EccCodewords = 15;
constexpr int TotalCodewords = DataCodewords + EccCodewords;

// Macierz przechowująca moduły kodu QR.
using Matrix = std::array<std::array<int, Size>, Size>;

// ------------------------------------------------------------------------
// 2. MNOŻENIE W CIELE GF(256)
// ------------------------------------------------------------------------

// Wykonuje mnożenie dwóch wartości w ciele Galois GF(256).
// Operacja jest wykorzystywana przy obliczaniu korekcji błędów
// Reed-Solomona.
int gfMultiply(int x, int y)
{
    int z = 0;

    for (int i = 7; i >= 0; --i) {
        z = (z << 1) ^ ((z >> 7) * 0x11D);
        z ^= ((y >> i) & 1) * x;
    }

    return z;
}

// ------------------------------------------------------------------------
// 3. GENEROWANIE WIELOMIANU DZIELNIKA REED-SOLOMONA
// ------------------------------------------------------------------------

// Tworzy wielomian wykorzystywany do wyliczania
// bajtów korekcji błędów.
std::vector<int> reedSolomonDivisor(int degree)
{
    std::vector<int> result(static_cast<std::size_t>(degree));
    result.back() = 1;

    int root = 1;

    for (int i = 0; i < degree; ++i) {
        for (int j = 0; j < degree; ++j) {
            result[static_cast<std::size_t>(j)] =
                gfMultiply(result[static_cast<std::size_t>(j)], root);

            if (j + 1 < degree)
                result[static_cast<std::size_t>(j)] ^=
                    result[static_cast<std::size_t>(j + 1)];
        }

        root = gfMultiply(root, 2);
    }

    return result;
}

// ------------------------------------------------------------------------
// 4. OBLICZANIE KOREKCJI BŁĘDÓW REED-SOLOMONA
// ------------------------------------------------------------------------

// Wylicza bajty korekcji błędów na podstawie przekazanych danych.
// Pozwala na odczytanie kodu QR nawet wtedy, gdy jego fragment
// zostanie częściowo uszkodzony.
std::vector<int> reedSolomonRemainder(const std::vector<int>& data, int degree)
{
    const std::vector<int> divisor = reedSolomonDivisor(degree);
    std::vector<int> result(static_cast<std::size_t>(degree), 0);

    for (int value : data) {
        const int factor = value ^ result.front();

        for (int i = 0; i < degree - 1; ++i)
            result[static_cast<std::size_t>(i)] =
                result[static_cast<std::size_t>(i + 1)] ^
                gfMultiply(divisor[static_cast<std::size_t>(i)], factor);

        result.back() = gfMultiply(divisor.back(), factor);
    }

    return result;
}

// ------------------------------------------------------------------------
// 5. ZAPISYWANIE BITÓW DO STRUMIENIA DANYCH
// ------------------------------------------------------------------------

// Dopisuje określoną liczbę bitów do strumienia danych.
// Bity są zapisywane od najbardziej znaczącego do najmniej znaczącego.
void appendBits(std::vector<int>& bits, unsigned int value, int count)
{
    for (int i = count - 1; i >= 0; --i)
        bits.push_back(static_cast<int>((value >> i) & 1U));
}

// ------------------------------------------------------------------------
// 6. PRZYGOTOWANIE BAJTÓW DANYCH KODU QR
// ------------------------------------------------------------------------

// Koduje tekst w trybie bajtowym, uzupełnia dane do wymaganej pojemności
// i dołącza bajty korekcji błędów Reed-Solomona.
std::vector<int> makeCodewords(const QByteArray& text)
{
    std::vector<int> bits;
    bits.reserve(DataCodewords * 8);

    // Ustawienie trybu Byte Mode.
    appendBits(bits, 0x4, 4);

    // Zapisanie długości kodowanego tekstu.
    appendBits(bits, static_cast<unsigned int>(text.size()), 8);

    // Zapisanie kolejnych bajtów tekstu.
    for (unsigned char ch : text)
        appendBits(bits, ch, 8);

    // Uzupełnienie strumienia do maksymalnej pojemności danych.
    const int capacity = DataCodewords * 8;

    appendBits(bits, 0, std::min(4, capacity - static_cast<int>(bits.size())));

    while (bits.size() % 8 != 0)
        bits.push_back(0);

    // Konwersja strumienia bitów na bajty.
    std::vector<int> data;
    data.reserve(DataCodewords);

    for (std::size_t i = 0; i < bits.size(); i += 8) {
        int value = 0;

        for (int j = 0; j < 8; ++j)
            value = (value << 1) | bits[i + static_cast<std::size_t>(j)];

        data.push_back(value);
    }

    // Dopełnienie danych naprzemiennymi bajtami zgodnie ze standardem QR.
    int pad = 0;

    while (data.size() < DataCodewords) {
        data.push_back((pad++ % 2 == 0) ? 0xEC : 0x11);
    }

    // Obliczenie i dołączenie bajtów korekcji błędów.
    const std::vector<int> ecc = reedSolomonRemainder(data, EccCodewords);
    data.insert(data.end(), ecc.begin(), ecc.end());

    return data;
}

// ------------------------------------------------------------------------
// 7. ZAPISYWANIE ELEMENTÓW FUNKCJONALNYCH MACIERZY
// ------------------------------------------------------------------------

// Ustawia wartość wybranego modułu i oznacza go jako element funkcjonalny.
// Elementy funkcjonalne nie są nadpisywane podczas rozmieszczania danych.
void setFunction(Matrix& matrix,
                 std::array<std::array<bool, Size>, Size>& function,
                 int x, int y, bool dark)
{
    if (x < 0 || y < 0 || x >= Size || y >= Size)
        return;

    matrix[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] =
        dark ? 1 : 0;

    function[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] = true;
}

// ------------------------------------------------------------------------
// 8. RYSOWANIE ZNACZNIKÓW POZYCJONUJĄCYCH
// ------------------------------------------------------------------------

// Rysuje znacznik pozycji w jednym z trzech narożników kodu QR.
// Umożliwia skanerowi określenie położenia i orientacji kodu.
void drawFinder(Matrix& matrix,
                std::array<std::array<bool, Size>, Size>& function,
                int centerX, int centerY)
{
    for (int dy = -4; dy <= 4; ++dy) {
        for (int dx = -4; dx <= 4; ++dx) {
            const int distance = std::max(std::abs(dx), std::abs(dy));
            const bool dark = distance != 2 && distance != 4;

            setFunction(matrix, function, centerX + dx, centerY + dy, dark);
        }
    }
}

// ------------------------------------------------------------------------
// 9. RYSOWANIE ZNACZNIKA WYRÓWNUJĄCEGO
// ------------------------------------------------------------------------

// Rysuje znacznik wyrównujący, który pomaga skanerowi
// poprawnie odczytać kod QR przy niewielkich zniekształceniach obrazu.
void drawAlignment(Matrix& matrix,
                   std::array<std::array<bool, Size>, Size>& function,
                   int centerX, int centerY)
{
    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
            const int distance = std::max(std::abs(dx), std::abs(dy));

            setFunction(matrix, function, centerX + dx, centerY + dy, distance != 1);
        }
    }
}

// ------------------------------------------------------------------------
// 10. OBLICZANIE INFORMACJI O FORMACIE KODU QR
// ------------------------------------------------------------------------

// Oblicza bity formatu określające poziom korekcji błędów
// oraz zastosowaną maskę.
int formatBits()
{
    // Error correction L = 01, mask pattern 0 = 000.
    const int data = (1 << 3) | 0;
    int remainder = data << 10;

    constexpr int generator = 0x537;

    for (int i = 14; i >= 10; --i) {
        if ((remainder >> i) & 1)
            remainder ^= generator << (i - 10);
    }

    return ((data << 10) | remainder) ^ 0x5412;
}

// ------------------------------------------------------------------------
// 11. RYSOWANIE INFORMACJI O FORMACIE
// ------------------------------------------------------------------------

// Umieszcza informacje o formacie w odpowiednich miejscach macierzy.
// Oznacza również obowiązkowy ciemny moduł kodu QR.
void drawFormat(Matrix& matrix,
                std::array<std::array<bool, Size>, Size>& function)
{
    const int bits = formatBits();

    auto bit = [bits](int index) {
        return ((bits >> index) & 1) != 0;
    };

    // Pierwsza kopia informacji o formacie.
    for (int i = 0; i <= 5; ++i)
        setFunction(matrix, function, 8, i, bit(i));

    setFunction(matrix, function, 8, 7, bit(6));
    setFunction(matrix, function, 8, 8, bit(7));
    setFunction(matrix, function, 7, 8, bit(8));

    for (int i = 9; i < 15; ++i)
        setFunction(matrix, function, 14 - i, 8, bit(i));

    // Druga kopia informacji o formacie.
    for (int i = 0; i < 8; ++i)
        setFunction(matrix, function, Size - 1 - i, 8, bit(i));

    for (int i = 8; i < 15; ++i)
        setFunction(matrix, function, 8, Size - 15 + i, bit(i));

    // Obowiązkowy ciemny moduł.
    setFunction(matrix, function, 8, Size - 8, true);
}

// ------------------------------------------------------------------------
// 12. KODOWANIE TEKSTU DO MACIERZY QR
// ------------------------------------------------------------------------

// Główna funkcja odpowiedzialna za przygotowanie kompletnej macierzy QR.
// Wykonuje kodowanie tekstu, rozmieszczanie elementów funkcjonalnych,
// zapis danych oraz zastosowanie maski.
bool encode(const QString& text,
            Matrix& matrix,
            std::array<std::array<bool, Size>, Size>& function)
{
    // Konwersja tekstu do UTF-8 i sprawdzenie obsługiwanej długości.
    const QByteArray utf8 = text.toUtf8();

    if (utf8.isEmpty() || utf8.size() > 53)
        return false;

    // Wyzerowanie macierzy i oznaczeń elementów funkcjonalnych.
    for (auto& row : matrix)
        row.fill(0);

    for (auto& row : function)
        row.fill(false);

    // Rozmieszczenie trzech znaczników pozycji.
    drawFinder(matrix, function, 3, 3);
    drawFinder(matrix, function, Size - 4, 3);
    drawFinder(matrix, function, 3, Size - 4);

    // Rysowanie wzorów synchronizacyjnych w poziomie i pionie.
    for (int i = 8; i < Size - 8; ++i) {
        const bool dark = (i % 2 == 0);

        if (!function[6][static_cast<std::size_t>(i)])
            setFunction(matrix, function, i, 6, dark);

        if (!function[static_cast<std::size_t>(i)][6])
            setFunction(matrix, function, 6, i, dark);
    }

    // Rysowanie znacznika wyrównującego i informacji o formacie.
    drawAlignment(matrix, function, 22, 22);
    drawFormat(matrix, function); // Rezerwuje pola informacji o formacie.

    // Przygotowanie bajtów danych wraz z korekcją błędów.
    const std::vector<int> codewords = makeCodewords(utf8);

    if (codewords.size() != TotalCodewords)
        return false;

    // Konwersja wszystkich bajtów na strumień bitów.
    std::vector<int> dataBits;
    dataBits.reserve(TotalCodewords * 8);

    for (int byte : codewords)
        appendBits(dataBits, static_cast<unsigned int>(byte), 8);

    // Rozmieszczanie danych w macierzy w układzie zygzakowatym.
    std::size_t bitIndex = 0;
    bool upward = true;

    for (int right = Size - 1; right >= 1; right -= 2) {
        // Pominięcie kolumny przeznaczonej na wzór synchronizacyjny.
        if (right == 6)
            right = 5;

        for (int vert = 0; vert < Size; ++vert) {
            const int y = upward ? Size - 1 - vert : vert;

            for (int j = 0; j < 2; ++j) {
                const int x = right - j;

                // Pominięcie wcześniej zarezerwowanych elementów.
                if (function[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)])
                    continue;

                // Pobranie kolejnego bitu danych.
                const int rawBit = bitIndex < dataBits.size() ? dataBits[bitIndex] : 0;
                ++bitIndex;

                // Zastosowanie maski numer 0.
                const bool mask = ((x + y) % 2 == 0);

                matrix[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] =
                    rawBit ^ (mask ? 1 : 0);
            }
        }

        upward = !upward;
    }

    // Ponowne narysowanie informacji o formacie po wypełnieniu danych.
    drawFormat(matrix, function);

    return true;
}

// ------------------------------------------------------------------------
// 13. GENEROWANIE GRAFIKI KODU QR W FORMACIE SVG
// ------------------------------------------------------------------------

// Zamienia przygotowaną macierz modułów na grafikę wektorową SVG.
// Uwzględnia skalę obrazu oraz pusty margines wokół kodu.
QByteArray renderSvg(const QString& text, int scale, int quietZone)
{
    // Sprawdzenie poprawności parametrów graficznych.
    if (scale < 1 || quietZone < 0 || quietZone > 16)
        return {};

    Matrix matrix{};
    std::array<std::array<bool, Size>, Size> function{};

    // Przygotowanie macierzy kodu QR.
    if (!encode(text, matrix, function))
        return {};

    // Obliczenie wymiarów wynikowej grafiki.
    const int dimension = Size + 2 * quietZone;

    QByteArray svg;

    // Utworzenie głównego elementu SVG i ustawienie jego rozmiaru.
    svg += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"";
    svg += QByteArray::number(dimension * scale);
    svg += "\" height=\"";
    svg += QByteArray::number(dimension * scale);
    svg += "\" viewBox=\"0 0 ";
    svg += QByteArray::number(dimension);
    svg += ' ';
    svg += QByteArray::number(dimension);
    svg += "\" shape-rendering=\"crispEdges\">";

    // Ustawienie białego tła i koloru czarnych modułów.
    svg += "<rect width=\"100%\" height=\"100%\" fill=\"white\"/>";
    svg += "<path fill=\"black\" d=\"";

    // Zapisanie wszystkich ciemnych modułów jako elementów ścieżki SVG.
    for (int y = 0; y < Size; ++y) {
        for (int x = 0; x < Size; ++x) {
            if (matrix[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)]) {
                svg += 'M';
                svg += QByteArray::number(x + quietZone);
                svg += ' ';
                svg += QByteArray::number(y + quietZone);
                svg += "h1v1h-1z";
            }
        }
    }

    // Zamknięcie dokumentu SVG.
    svg += "\"/></svg>";

    return svg;
}
}

// ============================================================================
// 14. PUBLICZNA METODA GENEROWANIA KODU QR W FORMACIE PNG
// ============================================================================

// Tworzy kod QR jako obraz PNG na podstawie przekazanego tekstu.
// Wykorzystuje klasę QImage oraz QPainter do rysowania modułów.
QByteArray QrCodeGenerator::toPng(const QString& text, int scale, int quietZone)
{
    // Sprawdzenie poprawności parametrów.
    if (scale < 1 || quietZone < 0 || quietZone > 16)
        return {};

    Matrix matrix{};
    std::array<std::array<bool, Size>, Size> function{};

    // Przygotowanie macierzy kodu QR.
    if (!encode(text, matrix, function))
        return {};

    // Obliczenie wymiarów obrazu z uwzględnieniem marginesu i skali.
    const int dimension = (Size + 2 * quietZone) * scale;

    // Utworzenie obrazu z przezroczystością i wypełnienie go białym kolorem.
    QImage image(dimension, dimension, QImage::Format_ARGB32);
    image.fill(Qt::white);

    // Inicjalizacja narzędzia rysującego moduły kodu QR.
    QPainter painter(&image);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::black);

    // Rysowanie wszystkich ciemnych modułów kodu QR.
    for (int y = 0; y < Size; ++y) {
        for (int x = 0; x < Size; ++x) {
            if (matrix[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)]) {
                painter.drawRect((x + quietZone) * scale,
                                 (y + quietZone) * scale,
                                 scale,
                                 scale);
            }
        }
    }

    // Zakończenie operacji rysowania.
    painter.end();

    // Zapisanie obrazu do bufora w formacie PNG.
    QByteArray png;
    QBuffer buffer(&png);

    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG"))
        return {};

    return png;
}

// ============================================================================
// 15. PUBLICZNA METODA GENEROWANIA KODU QR W FORMACIE SVG
// ============================================================================

// Tworzy kod QR jako grafikę wektorową SVG.
// Wykorzystuje pomocniczą funkcję renderSvg().
QByteArray QrCodeGenerator::toSvg(const QString& text, int scale, int quietZone)
{
    return renderSvg(text, scale, quietZone);
}