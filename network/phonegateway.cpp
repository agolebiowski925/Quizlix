#include "phonegateway.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QUrlQuery>

namespace
{
// opis kodu HTTP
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

// odczytywanie żądania HTTP
PhoneGateway::ParseResult PhoneGateway::takeRequest(QByteArray& buffer,
                                                    HttpRequest& request,
                                                    QString& error)
{
    error.clear();

    // sprawdzanie końca nagłówków
    qsizetype headerEnd = buffer.indexOf("\r\n\r\n");

    if (headerEnd < 0) {
        if (buffer.size() > MaxHeaderSize) {
            error = "Nagłówki HTTP przekraczają dozwolony rozmiar.";
            return ParseResult::Invalid;
        }

        return ParseResult::Incomplete;
    }

    if (headerEnd > MaxHeaderSize) {
        error = "Nagłówki HTTP przekraczają dozwolony rozmiar.";
        return ParseResult::Invalid;
    }

    QList<QByteArray> lines = buffer.left(headerEnd).split('\n');

    if (lines.isEmpty()) {
        error = "Brak linii żądania HTTP.";
        return ParseResult::Invalid;
    }

    // odczytywanie pierwszej linii
    QList<QByteArray> requestParts = lines.first().trimmed().split(' ');

    if (requestParts.size() != 3) {
        error = "Nieprawidłowa linia żądania HTTP.";
        return ParseResult::Invalid;
    }

    request.method = requestParts.at(0).trimmed().toUpper();
    request.url = QUrl::fromEncoded(requestParts.at(1).trimmed());
    request.httpVersion = requestParts.at(2).trimmed();

    // sprawdzanie metody
    if (request.method != "GET" && request.method != "POST") {
        error = "Obsługiwane są wyłącznie metody GET i POST.";
        return ParseResult::Invalid;
    }

    // sprawdzanie wersji HTTP
    if (request.httpVersion != "HTTP/1.0" && request.httpVersion != "HTTP/1.1") {
        error = "Nieobsługiwana wersja HTTP.";
        return ParseResult::Invalid;
    }

    // sprawdzanie adresu
    if (!request.url.isValid() || request.url.path().isEmpty()) {
        error = "Nieprawidłowy adres żądania HTTP.";
        return ParseResult::Invalid;
    }

    // odczytywanie nagłówków
    request.headers.clear();

    for (qsizetype i = 1; i < lines.size(); i++) {
        QByteArray line = lines.at(i).trimmed();

        if (line.isEmpty()) {
            continue;
        }

        qsizetype colon = line.indexOf(':');

        if (colon <= 0) {
            error = "Nieprawidłowy nagłówek HTTP.";
            return ParseResult::Invalid;
        }

        QByteArray name = line.left(colon).trimmed().toLower();
        QByteArray value = line.mid(colon + 1).trimmed();

        if (request.headers.contains(name)) {
            error = "Powtórzony nagłówek HTTP.";
            return ParseResult::Invalid;
        }

        request.headers.insert(name, value);
    }

    // sprawdzanie sposobu przesyłania danych
    if (request.headers.contains("transfer-encoding")) {
        error = "Kodowanie Transfer-Encoding nie jest obsługiwane.";
        return ParseResult::Invalid;
    }

    qsizetype contentLength = 0;

    if (request.headers.contains("content-length")) {
        bool ok = false;

        qlonglong parsed = request.headers.value("content-length").toLongLong(&ok);

        if (!ok || parsed < 0) {
            error = "Nieprawidłowy Content-Length.";
            return ParseResult::Invalid;
        }

        if (parsed > MaxBodySize) {
            error = "Treść żądania jest zbyt duża.";
            return ParseResult::Invalid;
        }

        contentLength = static_cast<qsizetype>(parsed);
    }

    if (request.method == "POST" && !request.headers.contains("content-length")) {
        error = "Żądanie POST wymaga Content-Length.";
        return ParseResult::Invalid;
    }

    // sprawdzanie kompletności żądania
    qsizetype totalSize = headerEnd + 4 + contentLength;

    if (buffer.size() < totalSize) {
        return ParseResult::Incomplete;
    }

    if (buffer.size() != totalSize) {
        error = "Wiele żądań HTTP na jednym połączeniu nie jest obsługiwanych.";
        return ParseResult::Invalid;
    }

    // zapisanie treści żądania
    request.body = buffer.mid(headerEnd + 4, contentLength);
    buffer.clear();

    return ParseResult::Complete;
}

// tworzenie odpowiedzi HTTP
QByteArray PhoneGateway::makeResponse(
    int statusCode,
    const QByteArray& contentType,
    const QByteArray& body,
    const QList<QPair<QByteArray, QByteArray>>& extraHeaders)
{
    QByteArray response;

    response += "HTTP/1.1 ";
    response += QByteArray::number(statusCode);
    response += ' ';
    response += reasonPhrase(statusCode);
    response += "\r\n";

    // podstawowe nagłówki
    response += "Content-Type: " + contentType + "\r\n";
    response += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
    response += "Connection: close\r\n";
    response += "Cache-Control: no-store\r\n";
    response += "X-Content-Type-Options: nosniff\r\n";
    response += "Referrer-Policy: no-referrer\r\n";

    response += "Content-Security-Policy: default-src 'self'; style-src 'self'; script-src 'self'; img-src 'self' data:; connect-src 'self'; base-uri 'none'; frame-ancestors 'none'\r\n";

    // dodatkowe nagłówki
    for (const auto& header : extraHeaders) {
        response += header.first + ": " + header.second + "\r\n";
    }

    response += "\r\n";
    response += body;

    return response;
}

// zwracanie plików strony mobilnej
QByteArray PhoneGateway::staticResource(const QString& path, QByteArray* contentType)
{
    QString resourcePath;
    QByteArray mimeType;

    if (path == "/" || path == "/index.html") {
        resourcePath = ":/phone/index.html";
        mimeType = "text/html; charset=utf-8";
    }
    else if (path == "/app.js") {
        resourcePath = ":/phone/app.js";
        mimeType = "application/javascript; charset=utf-8";
    }
    else if (path == "/style.css") {
        resourcePath = ":/phone/style.css";
        mimeType = "text/css; charset=utf-8";
    }
    else {
        if (contentType) {
            *contentType = "application/octet-stream";
        }

        return {};
    }

    QFile file(resourcePath);

    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    if (contentType) {
        *contentType = mimeType;
    }

    return file.readAll();
}

// odczytywanie tokenu Bearer
QString PhoneGateway::bearerToken(const QHash<QByteArray, QByteArray>& headers)
{
    QByteArray value = headers.value("authorization").trimmed();
    QByteArray prefix = "Bearer ";

    if (value.left(prefix.size()).toLower() != prefix.toLower()) {
        return {};
    }

    return QString::fromLatin1(value.mid(prefix.size()).trimmed());
}

// odczytywanie obiektu JSON
bool PhoneGateway::parseJsonObject(const QByteArray& body, QJsonObject& object, QString& error)
{
    QJsonParseError parseError;
    QJsonDocument document = QJsonDocument::fromJson(body, &parseError);

    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error = "Treść żądania musi być poprawnym obiektem JSON.";
        return false;
    }

    object = document.object();

    return true;
}
