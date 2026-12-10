// ============================================================================
// PLIK: PHONEGATEWAY.CPP
// IMPLEMENTACJA OBSŁUGI KOMUNIKACJI HTTP Z TELEFONAMI
// ============================================================================

#include "phonegateway.h"

// ============================================================================
// BIBLIOTEKI QT
// ============================================================================

#include <QFile>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QUrlQuery>

// ============================================================================
// PRZESTRZEŃ ANONIMOWA – FUNKCJE POMOCNICZE
// ============================================================================

namespace
{

// ----------------------------------------------------------------------------
// 1. ZWRACANIE OPISU KODU STATUSU HTTP
// ----------------------------------------------------------------------------

// Zwraca tekstowy opis kodu statusu HTTP.
// Opis jest wykorzystywany podczas generowania odpowiedzi dla przeglądarki.
QByteArray reasonPhrase(int statusCode)
{
    switch (statusCode) {
    case 200: return "OK";
    case 201: return "Created";
    case 204: return "No Content";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 409: return "Conflict";
    case 413: return "Payload Too Large";
    case 415: return "Unsupported Media Type";
    case 429: return "Too Many Requests";
    case 500: return "Internal Server Error";
    default: return "Error";
    }
}

}

// ============================================================================
// 2. ODCZYTYWANIE I ANALIZOWANIE ŻĄDAŃ HTTP
// ============================================================================

// Pobiera kompletne żądanie HTTP z bufora i zapisuje jego dane
// w strukturze HttpRequest.
//
// Metoda obsługuje również sytuację, w której dane zostały odebrane
// tylko częściowo. W takim przypadku zwracany jest wynik Incomplete,
// a dalsze przetwarzanie następuje po odebraniu kolejnych danych.
PhoneGateway::ParseResult PhoneGateway::takeRequest(QByteArray& buffer,
                                                    HttpRequest& request,
                                                    QString& error)
{
    // Wyczyszczenie poprzedniego komunikatu o błędzie.
    error.clear();

    // Wyszukanie końca nagłówków HTTP.
    const qsizetype headerEnd = buffer.indexOf("\r\n\r\n");

    // Sprawdzenie, czy nagłówki zostały odebrane w całości.
    if (headerEnd < 0) {

        // Odrzucenie żądania, jeżeli nagłówki przekroczyły dozwolony rozmiar.
        if (buffer.size() > MaxHeaderSize) {
            error = QStringLiteral("Nagłówki HTTP przekraczają dozwolony rozmiar.");
            return ParseResult::Invalid;
        }

        // Oczekiwanie na kolejne fragmenty danych.
        return ParseResult::Incomplete;
    }

    // Kontrola maksymalnego rozmiaru odebranych nagłówków.
    if (headerEnd > MaxHeaderSize) {
        error = QStringLiteral("Nagłówki HTTP przekraczają dozwolony rozmiar.");
        return ParseResult::Invalid;
    }

    // Podział nagłówków na osobne linie.
    const QList<QByteArray> lines = buffer.left(headerEnd).split('\n');

    // Sprawdzenie obecności pierwszej linii żądania.
    if (lines.isEmpty()) {
        error = QStringLiteral("Brak linii żądania HTTP.");
        return ParseResult::Invalid;
    }

    // Rozdzielenie pierwszej linii na metodę, adres i wersję HTTP.
    const QList<QByteArray> requestParts = lines.first().trimmed().split(' ');

    // Sprawdzenie poprawnej liczby elementów w pierwszej linii.
    if (requestParts.size() != 3) {
        error = QStringLiteral("Nieprawidłowa linia żądania HTTP.");
        return ParseResult::Invalid;
    }

    // Zapisanie podstawowych informacji o żądaniu.
    request.method = requestParts.at(0).trimmed().toUpper();
    request.url = QUrl::fromEncoded(requestParts.at(1).trimmed());
    request.httpVersion = requestParts.at(2).trimmed();

    // ------------------------------------------------------------------------
    // 2.1. WALIDACJA METODY HTTP
    // ------------------------------------------------------------------------

    // Obsługiwane są wyłącznie żądania GET i POST.
    if (request.method != "GET" && request.method != "POST") {
        error = QStringLiteral("Obsługiwane są wyłącznie metody GET i POST.");
        return ParseResult::Invalid;
    }

    // ------------------------------------------------------------------------
    // 2.2. WALIDACJA WERSJI PROTOKOŁU HTTP
    // ------------------------------------------------------------------------

    // Sprawdzenie, czy żądanie korzysta z obsługiwanej wersji HTTP.
    if (request.httpVersion != "HTTP/1.0" && request.httpVersion != "HTTP/1.1") {
        error = QStringLiteral("Nieobsługiwana wersja HTTP.");
        return ParseResult::Invalid;
    }

    // ------------------------------------------------------------------------
    // 2.3. WALIDACJA ADRESU ŻĄDANIA
    // ------------------------------------------------------------------------

    // Sprawdzenie poprawności adresu oraz obecności ścieżki.
    if (!request.url.isValid() || request.url.path().isEmpty()) {
        error = QStringLiteral("Nieprawidłowy adres żądania HTTP.");
        return ParseResult::Invalid;
    }

    // ------------------------------------------------------------------------
    // 2.4. ODCZYTYWANIE NAGŁÓWKÓW HTTP
    // ------------------------------------------------------------------------

    // Wyczyszczenie poprzednio zapisanych nagłówków.
    request.headers.clear();

    // Odczytywanie kolejnych nagłówków z odebranego żądania.
    for (qsizetype i = 1; i < lines.size(); ++i) {
        const QByteArray line = lines.at(i).trimmed();

        // Pominięcie pustych linii.
        if (line.isEmpty())
            continue;

        // Wyszukanie separatora oddzielającego nazwę od wartości nagłówka.
        const qsizetype colon = line.indexOf(':');

        // Odrzucenie niepoprawnie sformatowanego nagłówka.
        if (colon <= 0) {
            error = QStringLiteral("Nieprawidłowy nagłówek HTTP.");
            return ParseResult::Invalid;
        }

        // Odczytanie nazwy i wartości nagłówka.
        // Nazwa jest zamieniana na małe litery w celu ujednolicenia zapisu.
        const QByteArray name = line.left(colon).trimmed().toLower();
        const QByteArray value = line.mid(colon + 1).trimmed();

        // Odrzucenie powtarzających się nagłówków.
        if (request.headers.contains(name)) {
            error = QStringLiteral("Powtórzony nagłówek HTTP.");
            return ParseResult::Invalid;
        }

        // Zapisanie nagłówka w strukturze żądania.
        request.headers.insert(name, value);
    }

    // ------------------------------------------------------------------------
    // 2.5. KONTROLA SPOSOBU PRZESYŁANIA DANYCH
    // ------------------------------------------------------------------------

    // Kodowanie Transfer-Encoding nie jest obsługiwane.
    if (request.headers.contains("transfer-encoding")) {
        error = QStringLiteral("Kodowanie Transfer-Encoding nie jest obsługiwane.");
        return ParseResult::Invalid;
    }

    // Zmienna przechowująca deklarowany rozmiar treści żądania.
    qsizetype contentLength = 0;

    // Odczytanie nagłówka Content-Length, jeżeli został przesłany.
    if (request.headers.contains("content-length")) {
        bool ok = false;

        const qlonglong parsed =
            request.headers.value("content-length").toLongLong(&ok);

        // Sprawdzenie poprawności wartości długości treści.
        if (!ok || parsed < 0) {
            error = QStringLiteral("Nieprawidłowy Content-Length.");
            return ParseResult::Invalid;
        }

        // Odrzucenie żądania przekraczającego maksymalny rozmiar treści.
        if (parsed > MaxBodySize) {
            error = QStringLiteral("Treść żądania jest zbyt duża.");
            return ParseResult::Invalid;
        }

        // Zapisanie poprawnie odczytanej długości treści.
        contentLength = static_cast<qsizetype>(parsed);
    }

    // Żądanie POST musi zawierać nagłówek Content-Length.
    if (request.method == "POST" && !request.headers.contains("content-length")) {
        error = QStringLiteral("Żądanie POST wymaga Content-Length.");
        return ParseResult::Invalid;
    }

    // ------------------------------------------------------------------------
    // 2.6. SPRAWDZANIE KOMPLETNOŚCI ŻĄDANIA
    // ------------------------------------------------------------------------

    // Obliczenie całkowitego rozmiaru żądania:
    // nagłówki + separator + treść.
    const qsizetype totalSize = headerEnd + 4 + contentLength;

    // Oczekiwanie na pozostałe dane, jeżeli żądanie nie zostało jeszcze
    // odebrane w całości.
    if (buffer.size() < totalSize)
        return ParseResult::Incomplete;

    // Odrzucenie dodatkowych danych, ponieważ na jednym połączeniu
    // obsługiwane jest tylko jedno żądanie HTTP.
    if (buffer.size() != totalSize) {
        error = QStringLiteral("Wiele żądań HTTP na jednym połączeniu nie jest obsługiwanych.");
        return ParseResult::Invalid;
    }

    // ------------------------------------------------------------------------
    // 2.7. ZAPISANIE TREŚCI I ZAKOŃCZENIE ODCZYTU
    // ------------------------------------------------------------------------

    // Pobranie treści żądania znajdującej się za nagłówkami.
    request.body = buffer.mid(headerEnd + 4, contentLength);

    // Wyczyszczenie bufora po poprawnym odczytaniu żądania.
    buffer.clear();

    return ParseResult::Complete;
}

// ============================================================================
// 3. GENEROWANIE ODPOWIEDZI HTTP
// ============================================================================

// Tworzy kompletną odpowiedź HTTP na podstawie kodu statusu,
// typu zawartości, treści oraz opcjonalnych dodatkowych nagłówków.
//
// Odpowiedź zawiera również podstawowe nagłówki kontrolujące
// połączenie, buforowanie i sposób interpretowania zawartości.
QByteArray PhoneGateway::makeResponse(
    int statusCode,
    const QByteArray& contentType,
    const QByteArray& body,
    const QList<QPair<QByteArray, QByteArray>>& extraHeaders)
{
    QByteArray response;

    // ------------------------------------------------------------------------
    // 3.1. PODSTAWOWA LINIA ODPOWIEDZI
    // ------------------------------------------------------------------------

    // Zapisanie wersji HTTP i kodu statusu.
    response += "HTTP/1.1 ";
    response += QByteArray::number(statusCode);
    response += ' ';
    response += reasonPhrase(statusCode);
    response += "\r\n";

    // ------------------------------------------------------------------------
    // 3.2. STANDARDOWE NAGŁÓWKI ODPOWIEDZI
    // ------------------------------------------------------------------------

    // Określenie typu zwracanej zawartości.
    response += "Content-Type: " + contentType + "\r\n";

    // Zapisanie długości treści odpowiedzi.
    response += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";

    // Zamknięcie połączenia po wysłaniu odpowiedzi.
    response += "Connection: close\r\n";

    // Wyłączenie buforowania odpowiedzi przez przeglądarkę.
    response += "Cache-Control: no-store\r\n";

    // Ograniczenie automatycznego interpretowania typów zawartości.
    response += "X-Content-Type-Options: nosniff\r\n";

    // Ograniczenie przesyłania informacji o adresie źródłowym.
    response += "Referrer-Policy: no-referrer\r\n";

    // Ograniczenie źródeł zasobów, skryptów i połączeń strony mobilnej.
    response += "Content-Security-Policy: default-src 'self'; style-src 'self'; script-src 'self'; img-src 'self' data:; connect-src 'self'; base-uri 'none'; frame-ancestors 'none'\r\n";

    // ------------------------------------------------------------------------
    // 3.3. DODATKOWE NAGŁÓWKI
    // ------------------------------------------------------------------------

    // Dołączenie dodatkowych nagłówków przekazanych do metody.
    for (const auto& header : extraHeaders)
        response += header.first + ": " + header.second + "\r\n";

    // ------------------------------------------------------------------------
    // 3.4. ZAKOŃCZENIE ODPOWIEDZI
    // ------------------------------------------------------------------------

    // Oddzielenie nagłówków od treści pustą linią.
    response += "\r\n";

    // Dołączenie właściwej treści odpowiedzi.
    response += body;

    return response;
}

// ============================================================================
// 4. UDOSTĘPNIANIE ZASOBÓW STRONY MOBILNEJ
// ============================================================================

// Zwraca zawartość lokalnego zasobu strony mobilnej na podstawie podanej
// ścieżki. Zasoby są odczytywane z zasobów Qt, a nie z zewnętrznego serwera.
//
// Metoda obsługuje stronę HTML oraz pliki JavaScript i CSS.
QByteArray PhoneGateway::staticResource(const QString& path, QByteArray* contentType)
{
    // Zmienne przechowujące lokalizację zasobu i typ zwracanej zawartości.
    QString resourcePath;
    QByteArray mimeType;

    // ------------------------------------------------------------------------
    // 4.1. WYBÓR STRONY GŁÓWNEJ
    // ------------------------------------------------------------------------

    // Obsługa głównego adresu strony oraz bezpośredniego adresu index.html.
    if (path == QStringLiteral("/") || path == QStringLiteral("/index.html")) {
        resourcePath = QStringLiteral(":/phone/index.html");
        mimeType = "text/html; charset=utf-8";
    }

    // ------------------------------------------------------------------------
    // 4.2. WYBÓR PLIKU JAVASCRIPT
    // ------------------------------------------------------------------------

    // Udostępnienie skryptu odpowiedzialnego za działanie strony mobilnej.
    else if (path == QStringLiteral("/app.js")) {
        resourcePath = QStringLiteral(":/phone/app.js");
        mimeType = "application/javascript; charset=utf-8";
    }

    // ------------------------------------------------------------------------
    // 4.3. WYBÓR PLIKU CSS
    // ------------------------------------------------------------------------

    // Udostępnienie arkusza stylów strony mobilnej.
    else if (path == QStringLiteral("/style.css")) {
        resourcePath = QStringLiteral(":/phone/style.css");
        mimeType = "text/css; charset=utf-8";
    }

    // ------------------------------------------------------------------------
    // 4.4. OBSŁUGA NIEZNANYCH ZASOBÓW
    // ------------------------------------------------------------------------

    // W przypadku nieobsługiwanej ścieżki zwracany jest pusty wynik.
    else {
        if (contentType)
            *contentType = "application/octet-stream";

        return {};
    }

    // ------------------------------------------------------------------------
    // 4.5. ODCZYTYWANIE ZASOBU QT
    // ------------------------------------------------------------------------

    // Otwarcie wybranego zasobu w trybie odczytu.
    QFile file(resourcePath);

    // Sprawdzenie, czy zasób jest dostępny.
    if (!file.open(QIODevice::ReadOnly))
        return {};

    // Zapisanie typu MIME, jeżeli przekazano wskaźnik na zmienną.
    if (contentType)
        *contentType = mimeType;

    // Odczytanie i zwrócenie zawartości zasobu.
    return file.readAll();
}

// ============================================================================
// 5. ODCZYTYWANIE TOKENU AUTORYZACYJNEGO BEARER
// ============================================================================

// Odczytuje token autoryzacyjny z nagłówka Authorization.
// Obsługiwany jest format:
// Authorization: Bearer <token>
//
// Jeżeli nagłówek nie zawiera poprawnego prefiksu Bearer,
// metoda zwraca pusty tekst.
QString PhoneGateway::bearerToken(const QHash<QByteArray, QByteArray>& headers)
{
    // Pobranie wartości nagłówka Authorization.
    const QByteArray value = headers.value("authorization").trimmed();

    // Oczekiwany prefiks tokenu autoryzacyjnego.
    const QByteArray prefix("Bearer ");

    // Sprawdzenie obecności prefiksu bez uwzględniania wielkości liter.
    if (value.left(prefix.size()).toLower() != prefix.toLower())
        return {};

    // Zwrócenie właściwego tokenu bez prefiksu Bearer.
    return QString::fromLatin1(value.mid(prefix.size()).trimmed());
}

// ============================================================================
// 6. ODCZYTYWANIE I WALIDACJA OBIEKTÓW JSON
// ============================================================================

// Analizuje treść żądania HTTP i sprawdza, czy zawiera poprawny obiekt JSON.
//
// W przypadku poprawnego dokumentu jego zawartość zostaje zapisana
// w przekazanej strukturze QJsonObject.
bool PhoneGateway::parseJsonObject(const QByteArray& body, QJsonObject& object, QString& error)
{
    // Struktura przechowująca informacje o ewentualnym błędzie parsowania.
    QJsonParseError parseError;

    // Próba odczytania dokumentu JSON z otrzymanej treści.
    const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);

    // Sprawdzenie poprawności składni JSON i wymaganej struktury obiektu.
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error = QStringLiteral("Treść żądania musi być poprawnym obiektem JSON.");
        return false;
    }

    // Zapisanie odczytanych danych do przekazanego obiektu.
    object = document.object();

    return true;
}