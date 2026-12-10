#pragma once

// ============================================================================
// BIBLIOTEKI QT
// ============================================================================

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QString>
#include <QUrl>

// ============================================================================
// KLASA PHONEGATEWAY – OBSŁUGA KOMUNIKACJI HTTP Z TELEFONAMI
// ============================================================================

// Odpowiada za analizowanie żądań HTTP wysyłanych przez przeglądarkę telefonu
// oraz przygotowywanie odpowiedzi HTTP.
//
// Klasa nie uruchamia osobnego serwera ani nie otwiera dodatkowego portu.
// Żądania HTTP są rozpoznawane i obsługiwane przez istniejący QTcpServer
// znajdujący się w klasie Server.
class PhoneGateway
{
public:

    // ------------------------------------------------------------------------
    // 1. STRUKTURA ŻĄDANIA HTTP
    // ------------------------------------------------------------------------

    // Przechowuje informacje odczytane z pojedynczego żądania HTTP.
    struct HttpRequest
    {
        // Metoda HTTP, np. GET lub POST.
        QByteArray method;

        // Adres żądanego zasobu wraz ze ścieżką i ewentualnymi parametrami.
        QUrl url;

        // Wersja protokołu HTTP.
        QByteArray httpVersion;

        // Nagłówki żądania HTTP przechowywane jako pary klucz-wartość.
        QHash<QByteArray, QByteArray> headers;

        // Treść żądania, np. dane JSON przesłane przez telefon.
        QByteArray body;
    };

    // ------------------------------------------------------------------------
    // 2. WYNIKI ANALIZOWANIA ŻĄDANIA HTTP
    // ------------------------------------------------------------------------

    // Określa rezultat próby odczytania żądania HTTP z bufora.
    enum class ParseResult
    {
        // Odebrane dane są niekompletne. Należy poczekać na kolejne fragmenty.
        Incomplete,

        // Żądanie zostało odebrane i poprawnie odczytane.
        Complete,

        // Żądanie zawiera nieprawidłowe dane lub nie może zostać przetworzone.
        Invalid
    };

    // ------------------------------------------------------------------------
    // 3. LIMITY ROZMIARU ŻĄDAŃ HTTP
    // ------------------------------------------------------------------------

    // Maksymalny dopuszczalny rozmiar nagłówków żądania HTTP.
    static constexpr qsizetype MaxHeaderSize = 16 * 1024;

    // Maksymalny dopuszczalny rozmiar treści żądania HTTP.
    static constexpr qsizetype MaxBodySize = 64 * 1024;

    // ------------------------------------------------------------------------
    // 4. ODCZYTYWANIE I ANALIZOWANIE ŻĄDAŃ HTTP
    // ------------------------------------------------------------------------

    // Pobiera kompletne żądanie HTTP z bufora i zapisuje jego dane
    // w przekazanej strukturze HttpRequest.
    //
    // Parametry:
    // - buffer  – bufor zawierający odebrane dane HTTP;
    // - request – struktura przechowująca odczytane żądanie;
    // - error   – informacja o błędzie, jeśli wystąpi problem.
    //
    // Zwraca:
    // - Incomplete – gdy należy oczekiwać na kolejne dane;
    // - Complete   – gdy żądanie zostało poprawnie odczytane;
    // - Invalid    – gdy żądanie jest nieprawidłowe.
    static ParseResult takeRequest(QByteArray& buffer,
                                   HttpRequest& request,
                                   QString& error);

    // ------------------------------------------------------------------------
    // 5. GENEROWANIE ODPOWIEDZI HTTP
    // ------------------------------------------------------------------------

    // Tworzy odpowiedź HTTP zawierającą kod statusu, typ zawartości,
    // treść odpowiedzi oraz opcjonalne dodatkowe nagłówki.
    //
    // Parametry:
    // - statusCode   – kod statusu HTTP, np. 200, 400 lub 404;
    // - contentType  – typ zwracanej zawartości;
    // - body         – treść odpowiedzi;
    // - extraHeaders – dodatkowe nagłówki HTTP.
    //
    // Zwraca kompletną odpowiedź HTTP w postaci QByteArray.
    static QByteArray makeResponse(int statusCode,
                                   const QByteArray& contentType,
                                   const QByteArray& body,
                                   const QList<QPair<QByteArray, QByteArray>>& extraHeaders = {});

    // ------------------------------------------------------------------------
    // 6. UDOSTĘPNIANIE ZASOBÓW STRONY MOBILNEJ
    // ------------------------------------------------------------------------

    // Zwraca zawartość lokalnego zasobu strony mobilnej na podstawie
    // podanej ścieżki, np. strony głównej lub pliku CSS i JavaScript.
    //
    // Parametry:
    // - path        – ścieżka żądanego zasobu;
    // - contentType – opcjonalny wskaźnik na zmienną przechowującą
    //                 typ zwracanej zawartości.
    //
    // Zwraca zawartość zasobu w postaci QByteArray.
    static QByteArray staticResource(const QString& path,
                                     QByteArray* contentType = nullptr);

    // ------------------------------------------------------------------------
    // 7. ODCZYTYWANIE TOKENU AUTORYZACYJNEGO
    // ------------------------------------------------------------------------

    // Odczytuje token Bearer z nagłówków żądania HTTP.
    // Token może służyć do identyfikowania i autoryzowania
    // kolejnych żądań wysyłanych przez podłączone urządzenie.
    static QString bearerToken(const QHash<QByteArray, QByteArray>& headers);

    // ------------------------------------------------------------------------
    // 8. ODCZYTYWANIE DANYCH JSON
    // ------------------------------------------------------------------------

    // Sprawdza i odczytuje treść żądania jako obiekt JSON.
    //
    // Parametry:
    // - body   – treść żądania zawierająca dane JSON;
    // - object – obiekt, do którego zostaną zapisane odczytane dane;
    // - error  – informacja o błędzie w przypadku nieprawidłowego JSON.
    //
    // Zwraca true, jeśli treść zawiera poprawny obiekt JSON,
    // w przeciwnym przypadku zwraca false.
    static bool parseJsonObject(const QByteArray& body, QJsonObject& object, QString& error);
};