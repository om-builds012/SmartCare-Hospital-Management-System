#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

class SupabaseClient;

/**
 * @brief Handles real Supabase Authentication (/auth/v1/...) and profile/role loading.
 *
 * Security rules:
 * - Access tokens, refresh tokens, and passwords stay strictly in memory.
 * - Tokens and passwords are NEVER exposed to QML, logged, or written to disk.
 * - Fails closed if the authenticated user has no readable `profiles` row,
 *   no recognized role, or an inactive account (`is_active == false`).
 * - Uses `GET /rest/v1/profiles?id=eq.<uid>&limit=1` (no invented column names
 *   in the SELECT list) and inspects the actual JSON keys returned by RLS.
 */
class AuthService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isBusy READ isBusy NOTIFY stateChanged)
    Q_PROPERTY(bool hasActiveSession READ hasActiveSession NOTIFY stateChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY stateChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY stateChanged)

public:
    struct AuthenticatedProfile {
        QString userId;
        QString email;
        QString fullName;
        QString role;
        QString departmentId;
        QStringList profileColumns; // column names only (never values)
    };

    explicit AuthService(SupabaseClient *supabase, QObject *parent = nullptr);
    ~AuthService() override;

    bool isBusy() const { return m_isBusy; }
    bool hasActiveSession() const { return !m_accessToken.isEmpty(); }
    QString lastError() const { return m_lastError; }
    QString statusMessage() const { return m_statusMessage; }

    void signIn(const QString &email, const QString &password);
    void signOut();
    void refreshSession();
    void clearError();

signals:
    void stateChanged();
    void signInSucceeded(const AuthService::AuthenticatedProfile &profile);
    void signInFailed(const QString &errorMessage);
    void signedOut(const QString &reason);

private:
    void fetchUserProfile(const QString &userId,
                          const QString &email,
                          const QString &authDisplayName);
    void scheduleTokenRefresh(int expiresInSeconds);
    void wipeTokens();
    void setBusy(bool busy, const QString &status = QString());
    void setFailure(const QString &message);
    QString friendlyAuthError(int httpStatus,
                              const QString &rawMessage,
                              const QString &fallback) const;

    SupabaseClient *m_supabase = nullptr;
    QTimer m_refreshTimer;

    // Sensitive session tokens — strictly kept in RAM only and cleared on logout/expiry
    QString m_accessToken;
    QString m_refreshToken;
    QString m_userId;
    QString m_userEmail;
    QString m_authDisplayName;

    bool m_isBusy = false;
    bool m_isRefreshing = false;
    QString m_lastError;
    QString m_statusMessage;
};
