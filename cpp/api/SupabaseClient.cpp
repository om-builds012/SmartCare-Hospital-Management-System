#include "SupabaseClient.h"
#include "../utils/AppConfig.h"

#include <QElapsedTimer>
#include <QJsonParseError>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QTimer>
#include <QUrl>

SupabaseClient::SupabaseClient(AppConfig *config, QObject *parent)
    : QObject(parent)
    , m_config(config)
    , m_connectionState(QStringLiteral("Not Checked"))
    , m_lastCheckSummary(QStringLiteral("Click 'Check Connection Status' to run a safe read test on departments."))
{
    if (m_config && !m_config->isConfigured()) {
        m_connectionState = QStringLiteral("Not Configured");
        m_lastCheckSummary = m_config->statusMessage();
    } else if (m_config && m_config->isConfigured()) {
        m_connectionState = QStringLiteral("Ready to Test");
        m_lastCheckSummary = QStringLiteral("Config loaded (%1). Ready for safe REST connectivity check.")
                                 .arg(m_config->keyTypeLabel());
    }
}

void SupabaseClient::setAccessToken(const QString &accessToken)
{
    m_accessToken = accessToken.trimmed();
}

void SupabaseClient::clearAccessToken()
{
    m_accessToken.clear();
}

QString SupabaseClient::normalizeRestPath(const QString &tableOrPath) const
{
    if (tableOrPath.startsWith(QLatin1Char('/'))) {
        return tableOrPath;
    }
    return QStringLiteral("/rest/v1/") + tableOrPath;
}

QNetworkRequest SupabaseClient::buildRequest(const QUrl &url,
                                             const QMap<QString, QString> &extraHeaders,
                                             bool hasJsonBody) const
{
    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/json");

    if (hasJsonBody) {
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    }

    if (m_config) {
        // Every Supabase REST/Auth request carries the publishable API key
        request.setRawHeader("apikey", m_config->publishableKey().toUtf8());

        // Use authenticated user JWT when Stage B signs in.
        // For unauthenticated requests, only send Authorization: Bearer when using
        // a legacy anon JWT; opaque sb_publishable_... keys use the apikey header only.
        if (!m_accessToken.isEmpty()) {
            request.setRawHeader("Authorization", QByteArray("Bearer ") + m_accessToken.toUtf8());
        } else if (m_config->isLegacyJwtKey()) {
            request.setRawHeader("Authorization", QByteArray("Bearer ") + m_config->publishableKey().toUtf8());
        }
    }

    // Apply caller-supplied headers (e.g. Prefer: count=exact, return=representation)
    for (auto it = extraHeaders.cbegin(); it != extraHeaders.cend(); ++it) {
        request.setRawHeader(it.key().toUtf8(), it.value().toUtf8());
    }

    return request;
}

QString SupabaseClient::sanitizeText(const QString &input) const
{
    QString clean = input;
    if (m_config && !m_config->publishableKey().isEmpty()) {
        clean.replace(m_config->publishableKey(), QStringLiteral("[REDACTED_API_KEY]"));
    }
    if (!m_accessToken.isEmpty()) {
        clean.replace(m_accessToken, QStringLiteral("[REDACTED_TOKEN]"));
    }
    return clean.trimmed();
}

SupabaseError SupabaseClient::parseError(QNetworkReply *reply,
                                         int httpStatus,
                                         const QByteArray &rawBody,
                                         bool timedOut) const
{
    SupabaseError err;
    err.httpStatus = httpStatus;

    if (timedOut) {
        err.kind = SupabaseErrorKind::Timeout;
        err.message = QStringLiteral("Request timed out before Supabase responded.");
        return err;
    }

    // Try extracting PostgREST or Supabase Auth JSON error details safely
    if (!rawBody.isEmpty()) {
        QJsonParseError parseErr;
        const QJsonDocument doc = QJsonDocument::fromJson(rawBody, &parseErr);
        if (parseErr.error == QJsonParseError::NoError && doc.isObject()) {
            const QJsonObject obj = doc.object();
            err.code = obj.value(QStringLiteral("code")).toString();
            err.hint = sanitizeText(obj.value(QStringLiteral("hint")).toString());

            QString msg = obj.value(QStringLiteral("message")).toString();
            if (msg.isEmpty()) {
                msg = obj.value(QStringLiteral("error_description")).toString();
            }
            if (msg.isEmpty()) {
                msg = obj.value(QStringLiteral("msg")).toString();
            }
            if (msg.isEmpty()) {
                msg = obj.value(QStringLiteral("error")).toString();
            }
            err.message = sanitizeText(msg);
        }
    }

    if (err.message.isEmpty() && reply) {
        err.message = sanitizeText(reply->errorString());
    }

    if (httpStatus == 401) {
        err.kind = SupabaseErrorKind::Unauthorized;
    } else if (httpStatus == 403) {
        err.kind = SupabaseErrorKind::Forbidden;
    } else if (httpStatus == 404) {
        err.kind = SupabaseErrorKind::NotFound;
    } else if (httpStatus == 409) {
        err.kind = SupabaseErrorKind::Conflict;
    } else if (httpStatus >= 400) {
        err.kind = SupabaseErrorKind::HttpError;
    } else if (reply && reply->error() != QNetworkReply::NoError) {
        err.kind = SupabaseErrorKind::NetworkError;
    } else {
        err.kind = SupabaseErrorKind::Unknown;
    }

    return err;
}

void SupabaseClient::beginRequest()
{
    const bool wasBusy = isBusy();
    ++m_activeRequests;
    if (!wasBusy) {
        emit busyChanged();
    }
}

void SupabaseClient::endRequest()
{
    if (m_activeRequests > 0) {
        --m_activeRequests;
        if (m_activeRequests == 0) {
            emit busyChanged();
        }
    }
}

void SupabaseClient::setConnectionStatus(bool connected,
                                         bool reachable,
                                         const QString &state,
                                         int statusCode,
                                         int latencyMs,
                                         const QString &summary,
                                         const QString &errorMsg)
{
    m_isConnected = connected;
    m_isReachable = reachable;
    m_connectionState = state;
    m_lastStatusCode = statusCode;
    m_lastLatencyMs = latencyMs;
    m_lastCheckSummary = summary;
    m_lastErrorMessage = errorMsg;
    emit connectionStateChanged();
}

void SupabaseClient::get(const QString &tableOrPath,
                         const QUrlQuery &query,
                         ResponseCallback callback,
                         const QMap<QString, QString> &extraHeaders)
{
    sendRequest("GET", normalizeRestPath(tableOrPath), query, QByteArray(), std::move(callback), extraHeaders);
}

void SupabaseClient::post(const QString &tableOrPath,
                          const QJsonDocument &body,
                          ResponseCallback callback,
                          const QMap<QString, QString> &extraHeaders)
{
    const QByteArray payload = body.toJson(QJsonDocument::Compact);
    sendRequest("POST", normalizeRestPath(tableOrPath), QUrlQuery(), payload, std::move(callback), extraHeaders);
}

void SupabaseClient::patch(const QString &tableOrPath,
                           const QUrlQuery &query,
                           const QJsonDocument &body,
                           ResponseCallback callback,
                           const QMap<QString, QString> &extraHeaders)
{
    const QByteArray payload = body.toJson(QJsonDocument::Compact);
    sendRequest("PATCH", normalizeRestPath(tableOrPath), query, payload, std::move(callback), extraHeaders);
}

void SupabaseClient::del(const QString &tableOrPath,
                         const QUrlQuery &query,
                         ResponseCallback callback,
                         const QMap<QString, QString> &extraHeaders)
{
    sendRequest("DELETE", normalizeRestPath(tableOrPath), query, QByteArray(), std::move(callback), extraHeaders);
}

void SupabaseClient::sendRequest(const QByteArray &method,
                                 const QString &apiPath,
                                 const QUrlQuery &query,
                                 const QByteArray &body,
                                 ResponseCallback callback,
                                 const QMap<QString, QString> &extraHeaders)
{
    if (!m_config || !m_config->isConfigured()) {
        SupabaseResponse resp;
        resp.error.kind = SupabaseErrorKind::NotConfigured;
        resp.error.message = m_config
            ? m_config->statusMessage()
            : QStringLiteral("Supabase configuration manager is unavailable.");
        if (callback) {
            callback(resp);
        }
        return;
    }

    QUrl url(m_config->supabaseUrl() + apiPath);
    if (!query.isEmpty()) {
        url.setQuery(query);
    }

    if (!url.isValid() || url.scheme() != QLatin1String("https")) {
        SupabaseResponse resp;
        resp.error.kind = SupabaseErrorKind::NotConfigured;
        resp.error.message = QStringLiteral("Invalid or non-HTTPS Supabase endpoint URL.");
        if (callback) {
            callback(resp);
        }
        return;
    }

    const bool hasJsonBody = !body.isEmpty();
    const QNetworkRequest request = buildRequest(url, extraHeaders, hasJsonBody);

    beginRequest();
    auto timer = QSharedPointer<QElapsedTimer>::create();
    timer->start();

    QNetworkReply *reply = nullptr;
    if (method == "GET") {
        reply = m_network.get(request);
    } else if (method == "POST") {
        reply = m_network.post(request, body);
    } else if (method == "PATCH" || method == "DELETE") {
        reply = m_network.sendCustomRequest(request, method, hasJsonBody ? body : QByteArray());
    } else {
        reply = m_network.sendCustomRequest(request, method, hasJsonBody ? body : QByteArray());
    }

    // Per-request timeout guard
    auto timedOut = QSharedPointer<bool>::create(false);
    QTimer *timeoutTimer = new QTimer(reply);
    timeoutTimer->setSingleShot(true);
    timeoutTimer->setInterval(m_config->requestTimeoutMs());

    QPointer<QNetworkReply> safeReply(reply);
    connect(timeoutTimer, &QTimer::timeout, this, [safeReply, timedOut]() {
        if (safeReply && safeReply->isRunning()) {
            *timedOut = true;
            safeReply->abort();
        }
    });
    timeoutTimer->start();

    QPointer<SupabaseClient> self(this);
    connect(reply, &QNetworkReply::finished, this,
            [self, reply, timeoutTimer, timer, timedOut, callback = std::move(callback)]() {
        timeoutTimer->stop();
        reply->deleteLater();

        if (!self) {
            return;
        }

        SupabaseResponse resp;
        resp.durationMs = timer->elapsed();
        resp.httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        resp.contentRange = QString::fromUtf8(reply->rawHeader("Content-Range"));
        resp.rawBody = reply->readAll();

        const bool netOk = (reply->error() == QNetworkReply::NoError);
        const bool httpOk = (resp.httpStatus >= 200 && resp.httpStatus < 300);

        if (!*timedOut && netOk && httpOk) {
            resp.ok = true;
            if (!resp.rawBody.trimmed().isEmpty()) {
                QJsonParseError parseErr;
                const QJsonDocument parsed = QJsonDocument::fromJson(resp.rawBody, &parseErr);
                if (parseErr.error == QJsonParseError::NoError) {
                    resp.json = parsed;
                } else {
                    resp.ok = false;
                    resp.error.kind = SupabaseErrorKind::InvalidResponse;
                    resp.error.httpStatus = resp.httpStatus;
                    resp.error.message = QStringLiteral("Response was not valid JSON: %1")
                                             .arg(parseErr.errorString());
                }
            }
        } else {
            resp.ok = false;
            resp.error = self->parseError(reply, resp.httpStatus, resp.rawBody, *timedOut);

            // Emit hook for Stage B token refresh / forced re-login when a real user session expires
            if (resp.error.kind == SupabaseErrorKind::Unauthorized && !self->m_accessToken.isEmpty()) {
                emit self->sessionExpired();
            }
        }

        self->endRequest();

        if (callback) {
            callback(resp);
        }
    });
}

void SupabaseClient::reloadAndCheck()
{
    if (m_config) {
        m_config->reload();
    }
    checkConnection();
}

void SupabaseClient::checkConnection()
{
    // Re-check config automatically if it was missing when the app first launched
    if (m_config && !m_config->isConfigured()) {
        m_config->reload();
    }

    if (!m_config || !m_config->isConfigured()) {
        const QString msg = m_config
            ? m_config->statusMessage()
            : QStringLiteral("Missing AppConfig instance.");
        setConnectionStatus(
            false,
            false,
            QStringLiteral("Not Configured"),
            0,
            0,
            msg,
            msg
        );
        emit statusNotification(
            QStringLiteral("Supabase Not Configured"),
            msg,
            QStringLiteral("warning")
        );
        return;
    }

    setConnectionStatus(
        false,
        false,
        QStringLiteral("Checking..."),
        0,
        0,
        QStringLiteral("Sending safe read-only GET /rest/v1/departments?select=id&limit=1 ..."),
        QString()
    );

    // Safe read-only probe: fetches at most 1 department ID (no patient data)
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("select"), QStringLiteral("id"));
    query.addQueryItem(QStringLiteral("limit"), QStringLiteral("1"));

    const QMap<QString, QString> headers = {
        { QStringLiteral("Prefer"), QStringLiteral("count=exact") }
    };

    QPointer<SupabaseClient> self(this);
    get(QStringLiteral("departments"), query, [self](const SupabaseResponse &resp) {
        if (!self) {
            return;
        }

        const int latency = static_cast<int>(resp.durationMs);

        if (resp.ok) {
            const int returnedRows = resp.isArray() ? resp.asArray().size() : 0;
            const int exactCount = resp.totalCount();

            QString detail;
            if (exactCount == 0 && returnedRows == 0) {
                detail = QStringLiteral(
                    "HTTP %1 in %2 ms. Reachable! Returned 0 rows (RLS is active for unauthenticated callers — expected before Stage B sign-in)."
                ).arg(resp.httpStatus).arg(latency);
            } else {
                const int shown = (exactCount >= 0) ? exactCount : returnedRows;
                detail = QStringLiteral(
                    "HTTP %1 in %2 ms. Safe read succeeded on departments (accessible count: %3)."
                ).arg(resp.httpStatus).arg(latency).arg(shown);
            }

            self->setConnectionStatus(
                true,
                true,
                QStringLiteral("Connected"),
                resp.httpStatus,
                latency,
                detail,
                QString()
            );
            emit self->statusNotification(
                QStringLiteral("Supabase Connected"),
                detail,
                QStringLiteral("success")
            );
            return;
        }

        // If Supabase replies 401/403 without a signed-in user, the endpoint IS reachable
        // and actively protecting data via Auth/RLS. Report that honestly!
        if (resp.error.kind == SupabaseErrorKind::Unauthorized ||
            resp.error.kind == SupabaseErrorKind::Forbidden) {
            const QString detail = QStringLiteral(
                "HTTP %1 in %2 ms. Supabase endpoint is reachable and Auth/RLS rejected anonymous access as expected before Stage B login."
            ).arg(resp.httpStatus).arg(latency);

            self->setConnectionStatus(
                false,
                true,
                QStringLiteral("Reachable · Auth Required"),
                resp.httpStatus,
                latency,
                detail,
                resp.error.summary()
            );
            emit self->statusNotification(
                QStringLiteral("Supabase Reachable (RLS Active)"),
                detail,
                QStringLiteral("info")
            );
            return;
        }

        const QString errSummary = resp.error.summary();
        self->setConnectionStatus(
            false,
            false,
            QStringLiteral("Connection Failed"),
            resp.httpStatus,
            latency,
            errSummary,
            errSummary
        );
        emit self->statusNotification(
            QStringLiteral("Supabase Connection Failed"),
            errSummary,
            QStringLiteral("danger")
        );
    }, headers);
}
