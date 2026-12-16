#pragma once

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QString>
#include <QUrl>

// Klasa obsługuje komunikację HTTP z telefonami.
// Korzysta z serwera TCP znajdującego się w klasie Server.
class PhoneGateway
{
public:

    // Dane odczytane z żądania HTTP.
    struct HttpRequest
    {
        QByteArray method;
        QUrl url;
        QByteArray httpVersion;
        QHash<QByteArray, QByteArray> headers;
        QByteArray body;
    };

    // Wynik odczytywania żądania HTTP.
    enum class ParseResult
    {
        Incomplete, // Brakuje jeszcze części danych.
        Complete,   // Żądanie zostało poprawnie odczytane.
        Invalid     // Żądanie zawiera błędne dane.
    };

    // Maksymalne rozmiary żądania.
    static constexpr qsizetype MaxHeaderSize = 16 * 1024;
    static constexpr qsizetype MaxBodySize = 64 * 1024;

    // Odczytuje żądanie HTTP z bufora.
    static ParseResult takeRequest(QByteArray& buffer,
                                   HttpRequest& request,
                                   QString& error);

    // Tworzy odpowiedź HTTP.
    static QByteArray makeResponse(int statusCode,
                                   const QByteArray& contentType,
                                   const QByteArray& body,
                                   const QList<QPair<QByteArray, QByteArray>>& extraHeaders = {});

    // Zwraca plik strony mobilnej, np. HTML, CSS lub JavaScript.
    static QByteArray staticResource(const QString& path,
                                     QByteArray* contentType = nullptr);

    // Odczytuje token Bearer z nagłówków żądania.
    static QString bearerToken(const QHash<QByteArray, QByteArray>& headers);

    // Odczytuje dane JSON z treści żądania.
    static bool parseJsonObject(const QByteArray& body, QJsonObject& object, QString& error);
};
