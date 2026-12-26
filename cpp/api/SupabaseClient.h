#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>

class AppConfig;

/**
 * @brief Central HTTP client for Supabase Auth & PostgREST APIs.
 *
 * Phase 1 Status: Architectural scaffold only.
 * Actual HTTP authentication, token refresh, CRUD helpers, and RLS-backed
 * queries will be implemented in Phase 2.
 */
class SupabaseClient : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString connectionState READ connectionState NOTIFY connectionStateChanged)
    Q_PROPERTY(bool isConnected READ isConnected NOTIFY connectionStateChanged)

public:
    explicit SupabaseClient(AppConfig *config, QObject *parent = nullptr);

    QString connectionState() const { return m_connectionState; }
    bool isConnected() const { return m_isConnected; }

    /**
     * @brief Future Phase 2 entry point to verify connectivity to Supabase.
     * In Phase 1 it honestly reports that integration is pending Phase 2.
     */
    Q_INVOKABLE void checkConnection();

signals:
    void connectionStateChanged();
    void statusNotification(const QString &title, const QString &message, const QString &severity);

private:
    AppConfig *m_config = nullptr;
    QNetworkAccessManager m_network;
    QString m_connectionState;
    bool m_isConnected = false;
};
