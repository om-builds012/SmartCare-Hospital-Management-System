#include "AuthService.h"
#include "../api/SupabaseClient.h"
#include "../managers/AccessControl.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QUrlQuery>

AuthService::AuthService(SupabaseClient *supabase, QObject *parent)
    : QObject(parent)
    , m_supabase(supabase)
{
    m_refreshTimer.setSingleShot(true);
    connect(&m_refreshTimer, &QTimer::timeout, this, &AuthService::refreshSession);

    if (m_supabase) {
        // Attempt silent token refresh if an authenticated request returns 401
        connect(m_supabase, &SupabaseClient::sessionExpired, this, [this]() {
            if (!m_refreshToken.isEmpty() && !m_isRefreshing) {
                refreshSession();
            } else if (!m_accessToken.isEmpty()) {
                wipeTokens();
                emit signedOut(QStringLiteral("Your session has expired. Please sign in again."));
            }
        });
    }
}

AuthService::~AuthService()
{
    wipeTokens();
}

void AuthService::wipeTokens()
{
    m_refreshTimer.stop();

    // Best-effort overwrite in memory before releasing buffers
    m_accessToken.fill(QChar('\0'));
    m_accessToken.clear();
    m_refreshToken.fill(QChar('\0'));
    m_refreshToken.clear();
    m_userId.clear();
    m_userEmail.clear();
    m_authDisplayName.clear();
    m_isRefreshing = false;

    if (m_supabase) {
        m_supabase->clearAccessToken();
    }
}

void AuthService::setBusy(bool busy, const QString &status)
{
    m_isBusy = busy;
    m_statusMessage = status;
    emit stateChanged();
}

void AuthService::clearError()
{
    if (!m_lastError.isEmpty()) {
        m_lastError.clear();
        emit stateChanged();
    }
}

void AuthService::setFailure(const QString &message)
{
    m_isBusy = false;
    m_lastError = message;
    m_statusMessage.clear();
    emit stateChanged();
    emit signInFailed(message);
}

QString AuthService::friendlyAuthError(int httpStatus,
                                       const QString &rawMessage,
                                       const QString &fallback) const
{
    const QString lower = rawMessage.toLower();
    if (lower.contains(QStringLiteral("invalid login credentials")) ||
        lower.contains(QStringLiteral("invalid_grant"))) {
        return QStringLiteral("Incorrect email or password.");
    }
    if (lower.contains(QStringLiteral("email not confirmed"))) {
        return QStringLiteral("Email not confirmed yet. Confirm the user in Supabase Auth before signing in.");
    }
    if (lower.contains(QStringLiteral("user is banned")) ||
        lower.contains(QStringLiteral("user disabled"))) {
        return QStringLiteral("This account has been disabled. Contact the hospital administrator.");
    }
    if (httpStatus == 429 || lower.contains(QStringLiteral("rate limit"))) {
        return QStringLiteral("Too many sign-in attempts. Please wait a moment and try again.");
    }
    if (httpStatus == 0) {
        return fallback.isEmpty()
            ? QStringLiteral("Unable to reach Supabase Auth. Check your internet connection and config/supabase.json.")
            : fallback;
    }
    return fallback.isEmpty()
        ? QStringLiteral("Authentication failed (HTTP %1).").arg(httpStatus)
        : fallback;
}

void AuthService::scheduleTokenRefresh(int expiresInSeconds)
{
    // Refresh 60 seconds before expiry, bounded safely to [30s, 3600s]
    const int leadSeconds = qMax(30, expiresInSeconds - 60);
    const int intervalMs = qBound(30000, leadSeconds * 1000, 3600 * 1000);
    m_refreshTimer.start(intervalMs);
}

void AuthService::signIn(const QString &email, const QString &password)
{
    if (m_isBusy) {
        return;
    }

    clearError();
    wipeTokens();

    if (!m_supabase) {
        setFailure(QStringLiteral("Supabase client is not initialized."));
        return;
    }

    const QString trimmedEmail = email.trimmed();
    if (trimmedEmail.isEmpty() || !trimmedEmail.contains(QLatin1Char('@'))) {
        setFailure(QStringLiteral("Please enter a valid email address."));
        return;
    }

    if (password.length() < 6) {
        setFailure(QStringLiteral("Password must be at least 6 characters long."));
        return;
    }

    QJsonObject payload;
    payload.insert(QStringLiteral("email"), trimmedEmail);
    payload.insert(QStringLiteral("password"), password);

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("password"));

    setBusy(true, QStringLiteral("Signing in with Supabase Auth..."));

    QPointer<AuthService> self(this);
    m_supabase->sendRequest(
        "POST",
        QStringLiteral("/auth/v1/token"),
        query,
        QJsonDocument(payload).toJson(QJsonDocument::Compact),
        [self, trimmedEmail](const SupabaseResponse &resp) {
            if (!self) {
                return;
            }

            if (!resp.ok) {
                const QString msg = self->friendlyAuthError(
                    resp.httpStatus,
                    resp.error.message,
                    resp.error.summary()
                );
                self->setFailure(msg);
                return;
            }

            const QJsonObject obj = resp.asObject();
            const QString accessToken = obj.value(QStringLiteral("access_token")).toString();
            const QString refreshToken = obj.value(QStringLiteral("refresh_token")).toString();
            const int expiresIn = obj.value(QStringLiteral("expires_in")).toInt(3600);
            const QJsonObject userObj = obj.value(QStringLiteral("user")).toObject();
            const QString userId = userObj.value(QStringLiteral("id")).toString();
            const QString userEmail = userObj.value(QStringLiteral("email")).toString(trimmedEmail);

            QString metaName;
            const QJsonObject meta = userObj.value(QStringLiteral("user_metadata")).toObject();
            if (meta.contains(QStringLiteral("full_name"))) {
                metaName = meta.value(QStringLiteral("full_name")).toString().trimmed();
            } else if (meta.contains(QStringLiteral("name"))) {
                metaName = meta.value(QStringLiteral("name")).toString().trimmed();
            }

            if (accessToken.isEmpty() || userId.isEmpty()) {
                self->setFailure(QStringLiteral("Supabase Auth response was missing session token or user ID."));
                return;
            }

            self->m_accessToken = accessToken;
            self->m_refreshToken = refreshToken;
            self->m_userId = userId;
            self->m_userEmail = userEmail;
            self->m_authDisplayName = metaName;

            self->m_supabase->setAccessToken(accessToken);
            self->scheduleTokenRefresh(expiresIn);

            // Step 2: Load the user's profile and role from public.profiles under RLS
            self->setBusy(true, QStringLiteral("Loading user profile and role permissions..."));
            self->fetchUserProfile(userId, userEmail, metaName);
        }
    );
}

void AuthService::fetchUserProfile(const QString &userId,
                                   const QString &email,
                                   const QString &authDisplayName)
{
    if (!m_supabase) {
        wipeTokens();
        setFailure(QStringLiteral("Supabase client unavailable while loading profile."));
        return;
    }

    // Use default select=* (no invented column names) so PostgREST returns the user's
    // actual columns permitted by Row Level Security.
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("id"), QStringLiteral("eq.") + userId);
    query.addQueryItem(QStringLiteral("limit"), QStringLiteral("1"));

    QPointer<AuthService> self(this);
    m_supabase->get(QStringLiteral("profiles"), query,
                    [self, userId, email, authDisplayName](const SupabaseResponse &resp) {
        if (!self) {
            return;
        }

        if (!resp.ok) {
            // Fail closed: revoke session quietly without emitting signedOut (user never finished sign-in)
            if (self->m_supabase && !self->m_accessToken.isEmpty()) {
                self->m_supabase->sendRequest("POST", QStringLiteral("/auth/v1/logout"),
                                              QUrlQuery(), QByteArray("{}"),
                                              [](const SupabaseResponse &) {});
            }
            self->wipeTokens();
            self->setFailure(QStringLiteral(
                "Signed in, but could not read your profile from `profiles` (%1). "
                "Verify SELECT grant and RLS policy allowing authenticated users to read their own profile."
            ).arg(resp.error.summary()));
            return;
        }

        const QJsonArray rows = resp.asArray();
        if (rows.isEmpty() || !rows.first().isObject()) {
            if (self->m_supabase && !self->m_accessToken.isEmpty()) {
                self->m_supabase->sendRequest("POST", QStringLiteral("/auth/v1/logout"),
                                              QUrlQuery(), QByteArray("{}"),
                                              [](const SupabaseResponse &) {});
            }
            self->wipeTokens();
            self->setFailure(QStringLiteral(
                "No profile record found in `public.profiles` for your user ID. "
                "Create a matching row in Supabase before signing in."
            ));
            return;
        }

        const QJsonObject prof = rows.first().toObject();
        const QStringList columns = prof.keys();

        // Respect account activation flag if the schema provides `is_active`
        if (prof.contains(QStringLiteral("is_active")) &&
            prof.value(QStringLiteral("is_active")).isBool() &&
            !prof.value(QStringLiteral("is_active")).toBool()) {
            if (self->m_supabase && !self->m_accessToken.isEmpty()) {
                self->m_supabase->sendRequest("POST", QStringLiteral("/auth/v1/logout"),
                                              QUrlQuery(), QByteArray("{}"),
                                              [](const SupabaseResponse &) {});
            }
            self->wipeTokens();
            self->setFailure(QStringLiteral("Your SmartCare account is deactivated. Contact an administrator."));
            return;
        }

        // Inspect actual role column dynamically
        QString rawRole;
        for (const QString &candidate : { QStringLiteral("role"),
                                          QStringLiteral("user_role"),
                                          QStringLiteral("role_name") }) {
            if (prof.contains(candidate) && prof.value(candidate).isString()) {
                rawRole = prof.value(candidate).toString().trimmed();
                if (!rawRole.isEmpty()) {
                    break;
                }
            }
        }

        if (rawRole.isEmpty()) {
            if (self->m_supabase && !self->m_accessToken.isEmpty()) {
                self->m_supabase->sendRequest("POST", QStringLiteral("/auth/v1/logout"),
                                              QUrlQuery(), QByteArray("{}"),
                                              [](const SupabaseResponse &) {});
            }
            self->wipeTokens();
            self->setFailure(QStringLiteral(
                "Profile row loaded, but no role value was found (expected column: role / user_role / role_name; "
                "actual columns: %1)."
            ).arg(columns.join(QStringLiteral(", "))));
            return;
        }

        // Validate role against SmartCare RBAC matrix (fail closed for unknown roles)
        const QString normalizedRole = AccessControl::normalizeRole(rawRole);
        if (normalizedRole.isEmpty()) {
            if (self->m_supabase && !self->m_accessToken.isEmpty()) {
                self->m_supabase->sendRequest("POST", QStringLiteral("/auth/v1/logout"),
                                              QUrlQuery(), QByteArray("{}"),
                                              [](const SupabaseResponse &) {});
            }
            self->wipeTokens();
            self->setFailure(QStringLiteral(
                "Role '%1' from your profile is not supported by SmartCare RBAC. Contact an administrator."
            ).arg(rawRole));
            return;
        }

        // Inspect display name column dynamically
        QString fullName;
        for (const QString &candidate : { QStringLiteral("full_name"),
                                          QStringLiteral("name"),
                                          QStringLiteral("display_name") }) {
            if (prof.contains(candidate) && prof.value(candidate).isString()) {
                fullName = prof.value(candidate).toString().trimmed();
                if (!fullName.isEmpty()) {
                    break;
                }
            }
        }
        if (fullName.isEmpty()) {
            fullName = authDisplayName;
        }
        if (fullName.isEmpty()) {
            QString prefix = email.section(QLatin1Char('@'), 0, 0);
            prefix.replace(QLatin1Char('.'), QLatin1Char(' '));
            prefix.replace(QLatin1Char('_'), QLatin1Char(' '));
            if (!prefix.isEmpty()) {
                prefix[0] = prefix[0].toUpper();
            }
            fullName = prefix.isEmpty() ? QStringLiteral("SmartCare User") : prefix;
        }

        AuthenticatedProfile out;
        out.userId = userId;
        out.email = email;
        out.fullName = fullName;
        out.role = normalizedRole;
        out.departmentId = prof.value(QStringLiteral("department_id")).toString();
        out.profileColumns = columns;

        self->m_isBusy = false;
        self->m_lastError.clear();
        self->m_statusMessage = QStringLiteral("Authenticated as %1 (%2).").arg(fullName, normalizedRole);
        emit self->stateChanged();
        emit self->signInSucceeded(out);
    });
}

void AuthService::refreshSession()
{
    if (m_isRefreshing || m_refreshToken.isEmpty() || !m_supabase) {
        return;
    }

    m_isRefreshing = true;

    QJsonObject payload;
    payload.insert(QStringLiteral("refresh_token"), m_refreshToken);

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("refresh_token"));

    QPointer<AuthService> self(this);
    m_supabase->sendRequest(
        "POST",
        QStringLiteral("/auth/v1/token"),
        query,
        QJsonDocument(payload).toJson(QJsonDocument::Compact),
        [self](const SupabaseResponse &resp) {
            if (!self) {
                return;
            }
            self->m_isRefreshing = false;

            if (!resp.ok) {
                self->wipeTokens();
                emit self->stateChanged();
                emit self->signedOut(QStringLiteral("Your session expired. Please sign in again."));
                return;
            }

            const QJsonObject obj = resp.asObject();
            const QString newAccess = obj.value(QStringLiteral("access_token")).toString();
            const QString newRefresh = obj.value(QStringLiteral("refresh_token")).toString();
            const int expiresIn = obj.value(QStringLiteral("expires_in")).toInt(3600);

            if (newAccess.isEmpty()) {
                self->wipeTokens();
                emit self->stateChanged();
                emit self->signedOut(QStringLiteral("Session refresh failed. Please sign in again."));
                return;
            }

            self->m_accessToken = newAccess;
            if (!newRefresh.isEmpty()) {
                self->m_refreshToken = newRefresh;
            }
            self->m_supabase->setAccessToken(newAccess);
            self->scheduleTokenRefresh(expiresIn);
        }
    );
}

void AuthService::signOut()
{
    const bool hadToken = !m_accessToken.isEmpty();

    if (hadToken && m_supabase) {
        // Best-effort server-side revocation while token is still attached
        m_supabase->sendRequest(
            "POST",
            QStringLiteral("/auth/v1/logout"),
            QUrlQuery(),
            QByteArray("{}"),
            [](const SupabaseResponse &) {
                // Local cleanup already runs immediately below
            }
        );
    }

    wipeTokens();
    m_isBusy = false;
    m_statusMessage.clear();
    emit stateChanged();
    if (hadToken) {
        emit signedOut(QString());
    }
}
