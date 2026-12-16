#include "qrcodegenerator.h"

#include <QBuffer>
#include <QImage>
#include <QPainter>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <vector>

namespace
{
constexpr int Version = 3;
constexpr int Size = 17 + 4 * Version;

constexpr int DataCodewords = 55;
constexpr int EccCodewords = 15;
constexpr int TotalCodewords = DataCodewords + EccCodewords;

using Matrix = std::array<std::array<int, Size>, Size>;

// mnożenie w GF(256)
int gfMultiply(int x, int y)
{
    int z = 0;

    for (int i = 7; i >= 0; --i) {
        z = (z << 1) ^ ((z >> 7) * 0x11D);
        z ^= ((y >> i) & 1) * x;
    }

    return z;
}

// tworzenie wielomianu Reed-Solomona
std::vector<int> reedSolomonDivisor(int degree)
{
    std::vector<int> result(static_cast<std::size_t>(degree));
    result.back() = 1;

    int root = 1;

    for (int i = 0; i < degree; ++i) {
        for (int j = 0; j < degree; ++j) {
            result[static_cast<std::size_t>(j)] =
                gfMultiply(result[static_cast<std::size_t>(j)], root);

            if (j + 1 < degree) {
                result[static_cast<std::size_t>(j)] ^=
                    result[static_cast<std::size_t>(j + 1)];
            }
        }

        root = gfMultiply(root, 2);
    }

    return result;
}

// obliczanie korekcji błędów
std::vector<int> reedSolomonRemainder(const std::vector<int>& data, int degree)
{
    const std::vector<int> divisor = reedSolomonDivisor(degree);
    std::vector<int> result(static_cast<std::size_t>(degree), 0);

    for (int value : data) {
        const int factor = value ^ result.front();

        for (int i = 0; i < degree - 1; ++i) {
            result[static_cast<std::size_t>(i)] =
                result[static_cast<std::size_t>(i + 1)] ^
                gfMultiply(divisor[static_cast<std::size_t>(i)], factor);
        }

        result.back() = gfMultiply(divisor.back(), factor);
    }

    return result;
}

// dodawanie bitów do strumienia
void appendBits(std::vector<int>& bits, unsigned int value, int count)
{
    for (int i = count - 1; i >= 0; --i) {
        bits.push_back(static_cast<int>((value >> i) & 1U));
    }
}

// przygotowanie danych kodu QR
std::vector<int> makeCodewords(const QByteArray& text)
{
    std::vector<int> bits;
    bits.reserve(DataCodewords * 8);

    appendBits(bits, 0x4, 4);
    appendBits(bits, static_cast<unsigned int>(text.size()), 8);

    for (unsigned char ch : text) {
        appendBits(bits, ch, 8);
    }

    const int capacity = DataCodewords * 8;

    appendBits(bits, 0, std::min(4, capacity - static_cast<int>(bits.size())));

    while (bits.size() % 8 != 0) {
        bits.push_back(0);
    }

    std::vector<int> data;
    data.reserve(DataCodewords);

    // zamiana bitów na bajty
    for (std::size_t i = 0; i < bits.size(); i += 8) {
        int value = 0;

        for (int j = 0; j < 8; ++j) {
            value = (value << 1) | bits[i + static_cast<std::size_t>(j)];
        }

        data.push_back(value);
    }

    // uzupełnianie danych
    int pad = 0;

    while (data.size() < DataCodewords) {
        data.push_back((pad++ % 2 == 0) ? 0xEC : 0x11);
    }

    // dodawanie korekcji błędów
    const std::vector<int> ecc = reedSolomonRemainder(data, EccCodewords);
    data.insert(data.end(), ecc.begin(), ecc.end());

    return data;
}

// ustawianie elementów macierzy
void setFunction(Matrix& matrix,
                 std::array<std::array<bool, Size>, Size>& function,
                 int x, int y, bool dark)
{
    if (x < 0 || y < 0 || x >= Size || y >= Size) {
        return;
    }

    matrix[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] =
        dark ? 1 : 0;

    function[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] = true;
}

// rysowanie znaczników pozycji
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

// rysowanie znacznika wyrównującego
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

// obliczanie informacji o formacie
int formatBits()
{
    const int data = (1 << 3) | 0;
    int remainder = data << 10;

    constexpr int generator = 0x537;

    for (int i = 14; i >= 10; --i) {
        if ((remainder >> i) & 1) {
            remainder ^= generator << (i - 10);
        }
    }

    return ((data << 10) | remainder) ^ 0x5412;
}

// rysowanie informacji o formacie
void drawFormat(Matrix& matrix,
                std::array<std::array<bool, Size>, Size>& function)
{
    const int bits = formatBits();

    auto bit = [bits](int index) {
        return ((bits >> index) & 1) != 0;
    };

    for (int i = 0; i <= 5; ++i) {
        setFunction(matrix, function, 8, i, bit(i));
    }

    setFunction(matrix, function, 8, 7, bit(6));
    setFunction(matrix, function, 8, 8, bit(7));
    setFunction(matrix, function, 7, 8, bit(8));

    for (int i = 9; i < 15; ++i) {
        setFunction(matrix, function, 14 - i, 8, bit(i));
    }

    for (int i = 0; i < 8; ++i) {
        setFunction(matrix, function, Size - 1 - i, 8, bit(i));
    }

    for (int i = 8; i < 15; ++i) {
        setFunction(matrix, function, 8, Size - 15 + i, bit(i));
    }

    setFunction(matrix, function, 8, Size - 8, true);
}

// tworzenie macierzy kodu QR
bool encode(const QString& text,
            Matrix& matrix,
            std::array<std::array<bool, Size>, Size>& function)
{
    const QByteArray utf8 = text.toUtf8();

    if (utf8.isEmpty() || utf8.size() > 53) {
        return false;
    }

    // czyszczenie macierzy
    for (auto& row : matrix) {
        row.fill(0);
    }

    for (auto& row : function) {
        row.fill(false);
    }

    // znaczniki pozycji
    drawFinder(matrix, function, 3, 3);
    drawFinder(matrix, function, Size - 4, 3);
    drawFinder(matrix, function, 3, Size - 4);

    // wzory synchronizacyjne
    for (int i = 8; i < Size - 8; ++i) {
        const bool dark = (i % 2 == 0);

        if (!function[6][static_cast<std::size_t>(i)]) {
            setFunction(matrix, function, i, 6, dark);
        }

        if (!function[static_cast<std::size_t>(i)][6]) {
            setFunction(matrix, function, 6, i, dark);
        }
    }

    drawAlignment(matrix, function, 22, 22);
    drawFormat(matrix, function);

    // przygotowanie danych
    const std::vector<int> codewords = makeCodewords(utf8);

    if (codewords.size() != TotalCodewords) {
        return false;
    }

    std::vector<int> dataBits;
    dataBits.reserve(TotalCodewords * 8);

    for (int byte : codewords) {
        appendBits(dataBits, static_cast<unsigned int>(byte), 8);
    }

    // rozmieszczanie danych w macierzy
    std::size_t bitIndex = 0;
    bool upward = true;

    for (int right = Size - 1; right >= 1; right -= 2) {
        if (right == 6) {
            right = 5;
        }

        for (int vert = 0; vert < Size; ++vert) {
            const int y = upward ? Size - 1 - vert : vert;

            for (int j = 0; j < 2; ++j) {
                const int x = right - j;

                if (function[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)]) {
                    continue;
                }

                const int rawBit = bitIndex < dataBits.size() ? dataBits[bitIndex] : 0;
                ++bitIndex;

                const bool mask = ((x + y) % 2 == 0);

                matrix[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] =
                    rawBit ^ (mask ? 1 : 0);
            }
        }

        upward = !upward;
    }

    drawFormat(matrix, function);

    return true;
}

// generowanie obrazu SVG
QByteArray renderSvg(const QString& text, int scale, int quietZone)
{
    if (scale < 1 || quietZone < 0 || quietZone > 16) {
        return {};
    }

    Matrix matrix{};
    std::array<std::array<bool, Size>, Size> function{};

    if (!encode(text, matrix, function)) {
        return {};
    }

    const int dimension = Size + 2 * quietZone;

    QByteArray svg;

    svg += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"";
    svg += QByteArray::number(dimension * scale);
    svg += "\" height=\"";
    svg += QByteArray::number(dimension * scale);
    svg += "\" viewBox=\"0 0 ";
    svg += QByteArray::number(dimension);
    svg += ' ';
    svg += QByteArray::number(dimension);
    svg += "\" shape-rendering=\"crispEdges\">";

    svg += "<rect width=\"100%\" height=\"100%\" fill=\"white\"/>";
    svg += "<path fill=\"black\" d=\"";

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

    svg += "\"/></svg>";

    return svg;
}
}

// generowanie kodu QR w formacie PNG
QByteArray QrCodeGenerator::toPng(const QString& text, int scale, int quietZone)
{
    if (scale < 1 || quietZone < 0 || quietZone > 16) {
        return {};
    }

    Matrix matrix{};
    std::array<std::array<bool, Size>, Size> function{};

    if (!encode(text, matrix, function)) {
        return {};
    }

    const int dimension = (Size + 2 * quietZone) * scale;

    QImage image(dimension, dimension, QImage::Format_ARGB32);
    image.fill(Qt::white);

    QPainter painter(&image);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::black);

    // rysowanie modułów kodu QR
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

    painter.end();

    // zapisywanie obrazu PNG
    QByteArray png;
    QBuffer buffer(&png);

    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG")) {
        return {};
    }

    return png;
}

// generowanie kodu QR w formacie SVG
QByteArray QrCodeGenerator::toSvg(const QString& text, int scale, int quietZone)
{
    return renderSvg(text, scale, quietZone);
}
