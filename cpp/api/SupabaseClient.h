#pragma once

#include "SupabaseTypes.h"

#include <QMap>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QUrlQuery>
#include <functional>

class AppConfig;

/**
 * @brief Central asynchronous HTTP client for Supabase PostgREST & Auth APIs.
 *
 * Stage A responsibilities:
 * - Reads validated Supabase URL & publishable key from AppConfig.
 * - Provides reusable GET, POST, PATCH, and DELETE helpers with per-request
 *   timeouts, clean JSON parsing, and sanitized structured error handling.
 * - Never logs API keys, passwords, access tokens, or patient details.
 * - Exposes a safe read-only connectivity check targeting the non-sensitive
 *   `departments` table (`select=id&limit=1`).
 *
 * Stage B will attach user JWT access tokens via setAccessToken().
 */
class SupabaseClient : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString connectionState READ connectionState NOTIFY connectionStateChanged)
    Q_PROPERTY(bool isConnected READ isConnected NOTIFY connectionStateChanged)
    Q_PROPERTY(bool isReachable READ isReachable NOTIFY connectionStateChanged)
    Q_PROPERTY(bool isBusy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(int lastStatusCode READ lastStatusCode NOTIFY connectionStateChanged)
    Q_PROPERTY(int lastLatencyMs READ lastLatencyMs NOTIFY connectionStateChanged)
    Q_PROPERTY(QString lastErrorMessage READ lastErrorMessage NOTIFY connectionStateChanged)
    Q_PROPERTY(QString lastCheckSummary READ lastCheckSummary NOTIFY connectionStateChanged)

public:
    using ResponseCallback = std::function<void(const SupabaseResponse &)>;

    explicit SupabaseClient(AppConfig *config, QObject *parent = nullptr);

    QString connectionState() const { return m_connectionState; }
    bool isConnected() const { return m_isConnected; }
    bool isReachable() const { return m_isReachable; }
    bool isBusy() const { return m_activeRequests > 0; }
    int lastStatusCode() const { return m_lastStatusCode; }
    int lastLatencyMs() const { return m_lastLatencyMs; }
    QString lastErrorMessage() const { return m_lastErrorMessage; }
    QString lastCheckSummary() const { return m_lastCheckSummary; }

    /**
     * @brief Performs a safe, read-only connectivity probe against Supabase REST API.
     * Queries `/rest/v1/departments?select=id&limit=1` (no patient data touched).
     */
    Q_INVOKABLE void checkConnection();

    /**
     * @brief Reloads local config/supabase.json and immediately tests connectivity.
     */
    Q_INVOKABLE void reloadAndCheck();

    // Session token hooks reserved for Stage B (Supabase Auth)
    void setAccessToken(const QString &accessToken);
    void clearAccessToken();
    bool hasAccessToken() const { return !m_accessToken.isEmpty(); }

    // Reusable asynchronous PostgREST helpers (paths relative to /rest/v1/ unless prefixed with '/')
    void get(const QString &tableOrPath,
             const QUrlQuery &query,
             ResponseCallback callback,
             const QMap<QString, QString> &extraHeaders = {});

    void post(const QString &tableOrPath,
              const QJsonDocument &body,
              ResponseCallback callback,
              const QMap<QString, QString> &extraHeaders = {});

    void patch(const QString &tableOrPath,
               const QUrlQuery &query,
               const QJsonDocument &body,
               ResponseCallback callback,
               const QMap<QString, QString> &extraHeaders = {});

    void del(const QString &tableOrPath,
             const QUrlQuery &query,
             ResponseCallback callback,
             const QMap<QString, QString> &extraHeaders = {});

    // Generic HTTP sender reusable by Stage B Auth (/auth/v1/...) endpoints
    void sendRequest(const QByteArray &method,
                     const QString &apiPath,
                     const QUrlQuery &query,
                     const QByteArray &body,
                     ResponseCallback callback,
                     const QMap<QString, QString> &extraHeaders = {});

signals:
    void connectionStateChanged();
    void busyChanged();
    void sessionExpired();
    void statusNotification(const QString &title, const QString &message, const QString &severity);

private:
    QString normalizeRestPath(const QString &tableOrPath) const;
    QNetworkRequest buildRequest(const QUrl &url,
                                 const QMap<QString, QString> &extraHeaders,
                                 bool hasJsonBody) const;
    SupabaseError parseError(QNetworkReply *reply,
                             int httpStatus,
                             const QByteArray &rawBody,
                             bool timedOut) const;
    QString sanitizeText(const QString &input) const;
    void setConnectionStatus(bool connected,
                             bool reachable,
                             const QString &state,
                             int statusCode,
                             int latencyMs,
                             const QString &summary,
                             const QString &errorMsg);
    void beginRequest();
    void endRequest();

    AppConfig *m_config = nullptr;
    QNetworkAccessManager m_network;
    QString m_accessToken;

    QString m_connectionState;
    bool m_isConnected = false;
    bool m_isReachable = false;
    int m_activeRequests = 0;
    int m_lastStatusCode = 0;
    int m_lastLatencyMs = 0;
    QString m_lastErrorMessage;
    QString m_lastCheckSummary;
};
