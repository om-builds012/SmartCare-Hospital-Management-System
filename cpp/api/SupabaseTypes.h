#pragma once

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

/**
 * @brief Categorized error kinds returned by SupabaseClient.
 *
 * Keeps network, TLS, configuration, PostgREST, and RLS/auth errors
 * clearly separated for reliable UI feedback and Stage B+ services.
 */
enum class SupabaseErrorKind {
    None = 0,
    NotConfigured,
    NetworkError,
    Timeout,
    HttpError,
    Unauthorized,
    Forbidden,
    NotFound,
    Conflict,
    InvalidResponse,
    Unknown
};

/**
 * @brief Structured, sanitized error payload (never holds secrets or tokens).
 */
struct SupabaseError
{
    SupabaseErrorKind kind = SupabaseErrorKind::None;
    int httpStatus = 0;
    QString code;
    QString message;
    QString hint;

    bool hasError() const { return kind != SupabaseErrorKind::None; }

    QString kindLabel() const
    {
        switch (kind) {
        case SupabaseErrorKind::None:            return QStringLiteral("None");
        case SupabaseErrorKind::NotConfigured:   return QStringLiteral("Not Configured");
        case SupabaseErrorKind::NetworkError:    return QStringLiteral("Network Error");
        case SupabaseErrorKind::Timeout:         return QStringLiteral("Timeout");
        case SupabaseErrorKind::HttpError:       return QStringLiteral("HTTP Error");
        case SupabaseErrorKind::Unauthorized:    return QStringLiteral("Unauthorized (401)");
        case SupabaseErrorKind::Forbidden:       return QStringLiteral("Forbidden / RLS (403)");
        case SupabaseErrorKind::NotFound:        return QStringLiteral("Not Found (404)");
        case SupabaseErrorKind::Conflict:        return QStringLiteral("Conflict (409)");
        case SupabaseErrorKind::InvalidResponse: return QStringLiteral("Invalid Response");
        default:                                 return QStringLiteral("Unknown Error");
        }
    }

    QString summary() const
    {
        if (!hasError()) {
            return QString();
        }
        QString out = kindLabel();
        if (httpStatus > 0 && kind != SupabaseErrorKind::Unauthorized &&
            kind != SupabaseErrorKind::Forbidden &&
            kind != SupabaseErrorKind::NotFound &&
            kind != SupabaseErrorKind::Conflict) {
            out += QStringLiteral(" (%1)").arg(httpStatus);
        }
        if (!code.isEmpty()) {
            out += QStringLiteral(" [%1]").arg(code);
        }
        if (!message.isEmpty()) {
            out += QStringLiteral(": %1").arg(message);
        }
        return out;
    }
};

/**
 * @brief Unified asynchronous response returned by SupabaseClient REST methods.
 */
struct SupabaseResponse
{
    bool ok = false;
    int httpStatus = 0;
    QJsonDocument json;
    QByteArray rawBody;
    QString contentRange;
    qint64 durationMs = 0;
    SupabaseError error;

    bool isArray() const { return json.isArray(); }
    bool isObject() const { return json.isObject(); }
    QJsonArray asArray() const { return json.array(); }
    QJsonObject asObject() const { return json.object(); }

    /**
     * @brief Extracts total row count from PostgREST Content-Range header (e.g. "0-0/10").
     * Returns -1 if not present or unknown ("*").
     */
    int totalCount() const
    {
        const int slashIdx = contentRange.lastIndexOf(QLatin1Char('/'));
        if (slashIdx < 0 || slashIdx + 1 >= contentRange.size()) {
            return -1;
        }
        bool parsed = false;
        const int count = contentRange.mid(slashIdx + 1).trimmed().toInt(&parsed);
        return parsed ? count : -1;
    }
};
