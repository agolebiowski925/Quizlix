// ============================================================================
// BIBLIOTEKI QT I MODUŁY SIECIOWE
// ============================================================================

#include <QCoreApplication>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "../network/networkmessage.h"
#include "../network/phonegateway.h"
#include "../network/qrcodegenerator.h"

// ============================================================================
// FUNKCJA GŁÓWNA TESTU MODUŁU NETWORK
// ============================================================================

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // ------------------------------------------------------------------------
    // 1. INICJALIZACJA I TEST SERIALIZACJI WIADOMOŚCI JSON
    // ------------------------------------------------------------------------

    // Przygotowanie przykładowego komunikatu dołączenia gracza do pokoju
    QJsonObject join;
    join.insert(QStringLiteral("type"), QStringLiteral("join"));
    join.insert(QStringLiteral("playerName"), QStringLiteral("Adam"));

    // Serializacja komunikatu JSON do postaci danych przesyłanych przez TCP
    const QByteArray serialized = NetworkMessage::serialize(join);
    Q_ASSERT(serialized.endsWith('\n'));

    // Odczytanie komunikatu i sprawdzenie wersji protokołu oraz identyfikatora
    const QJsonObject decoded = NetworkMessage::deserialize(serialized);
    Q_ASSERT(decoded.value(QStringLiteral("v")).toInt() == NetworkMessage::ProtocolVersion);
    Q_ASSERT(!decoded.value(QStringLiteral("messageId")).toString().isEmpty());

    // ------------------------------------------------------------------------
    // 2. WALIDACJA KOMUNIKATÓW I DANYCH GRACZA
    // ------------------------------------------------------------------------

    QString validationError;

    // Sprawdzenie poprawności komunikatu dołączenia z prawidłowym nickiem
    Q_ASSERT(NetworkMessage::validateClientMessage(decoded, false, &validationError));

    // Sprawdzenie odrzucania komunikatu zawierającego pusty nick
    QJsonObject badJoin = join;
    badJoin.insert(QStringLiteral("playerName"), QStringLiteral("   "));

    const QJsonObject encodedBadJoin = NetworkMessage::deserialize(NetworkMessage::serialize(badJoin));
    Q_ASSERT(!NetworkMessage::validateClientMessage(encodedBadJoin, false, &validationError));

    // ------------------------------------------------------------------------
    // 3. WALIDACJA ODPOWIEDZI GRACZA NA PYTANIE
    // ------------------------------------------------------------------------

    // Przygotowanie przykładowej odpowiedzi na pytanie o określonym ID
    QJsonObject answer;
    answer.insert(QStringLiteral("type"), QStringLiteral("answer"));
    answer.insert(QStringLiteral("questionId"), 4);
    answer.insert(QStringLiteral("answerId"), 2);

    // Sprawdzenie poprawności odpowiedzi zawierającej prawidłowy indeks
    const QJsonObject encodedAnswer = NetworkMessage::deserialize(NetworkMessage::serialize(answer));
    Q_ASSERT(NetworkMessage::validateClientMessage(encodedAnswer, true, &validationError));

    // Sprawdzenie odrzucania odpowiedzi z nieprawidłowym indeksem
    QJsonObject badAnswer = answer;
    badAnswer.insert(QStringLiteral("answerId"), -1);

    const QJsonObject encodedBadAnswer = NetworkMessage::deserialize(NetworkMessage::serialize(badAnswer));
    Q_ASSERT(!NetworkMessage::validateClientMessage(encodedBadAnswer, true, &validationError));

    // ------------------------------------------------------------------------
    // 4. WALIDACJA WERSJI PROTOKOŁU I RODZAJU KOMUNIKATU
    // ------------------------------------------------------------------------

    // Sprawdzenie odrzucania komunikatu korzystającego z nieobsługiwanej wersji protokołu
    QJsonObject unsupported = decoded;
    unsupported.insert(QStringLiteral("v"), 2);
    Q_ASSERT(!NetworkMessage::validate(unsupported, &validationError));

    // Sprawdzenie odrzucania komunikatu o nieznanym typie
    QJsonObject unknownType = decoded;
    unknownType.insert(QStringLiteral("type"), QStringLiteral("not_a_quizlix_message"));
    Q_ASSERT(!NetworkMessage::validate(unknownType, &validationError));

    // ------------------------------------------------------------------------
    // 5. TEST ODBIERANIA I ANALIZOWANIA ŻĄDAŃ HTTP
    // ------------------------------------------------------------------------

    // Przygotowanie przykładowego żądania HTTP służącego do dołączenia gracza
    QByteArray httpBuffer = "POST /api/join HTTP/1.1\r\nHost: quizlix.local\r\nContent-Type: application/json\r\nContent-Length: 18\r\n\r\n{\"playerName\":\"A\"}";

    PhoneGateway::HttpRequest request;

    // Odczytanie żądania i sprawdzenie poprawności jego interpretacji
    const PhoneGateway::ParseResult httpResult = PhoneGateway::takeRequest(httpBuffer, request, validationError);
    Q_ASSERT(httpResult == PhoneGateway::ParseResult::Complete);
    Q_ASSERT(request.method == "POST");
    Q_ASSERT(request.url.path() == QStringLiteral("/api/join"));

    // ------------------------------------------------------------------------
    // 6. TEST GENEROWANIA ODPOWIEDZI HTTP
    // ------------------------------------------------------------------------

    // Przygotowanie przykładowej odpowiedzi HTTP i sprawdzenie jej nagłówka
    const QByteArray response = PhoneGateway::makeResponse(200, "text/plain", "OK");
    Q_ASSERT(response.startsWith("HTTP/1.1 200 OK\r\n"));

    // ------------------------------------------------------------------------
    // 7. TEST UDOSTĘPNIANIA STRONY MOBILNEJ
    // ------------------------------------------------------------------------

    // Pobranie lokalnej strony mobilnej wraz z informacją o typie zawartości
    QByteArray contentType;
    const QByteArray mobilePage = PhoneGateway::staticResource(QStringLiteral("/"), &contentType);

    // Sprawdzenie, czy strona oraz jej nagłówek zostały poprawnie wygenerowane
    Q_ASSERT(mobilePage.startsWith("<!doctype html>"));
    Q_ASSERT(contentType.startsWith("text/html"));

    // ------------------------------------------------------------------------
    // 8. TEST GENEROWANIA I WALIDACJI KODÓW QR
    // ------------------------------------------------------------------------

    // Wygenerowanie kodu QR zawierającego lokalny adres hosta Quizlix
    const QByteArray qr = QrCodeGenerator::toPng(QStringLiteral("http://192.168.1.100:12345/"));

    // Sprawdzenie poprawności pliku PNG i możliwości odczytania obrazu
    Q_ASSERT(qr.startsWith(QByteArray::fromHex("89504e470d0a1a0a")));

    const QImage qrImage = QImage::fromData(qr, "PNG");
    Q_ASSERT(!qrImage.isNull());
    Q_ASSERT(qrImage.width() == qrImage.height());

    // Sprawdzenie generowania kodu QR w formacie SVG
    Q_ASSERT(QrCodeGenerator::toSvg(QStringLiteral("http://192.168.1.100:12345/")).startsWith("<svg"));

    // Sprawdzenie odrzucania zbyt długiego tekstu, którego nie można zakodować
    Q_ASSERT(QrCodeGenerator::toPng(QString(120, QLatin1Char('x'))).isEmpty());

    // ------------------------------------------------------------------------
    // 9. ZAKOŃCZENIE TESTÓW MODUŁU NETWORK
    // ------------------------------------------------------------------------

    return 0;
}