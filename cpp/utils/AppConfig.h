#pragma once

#include <QObject>
#include <QString>

/**
 * @brief Loads non-secret client configuration from config/supabase.json.
 *
 * Security rule: SmartCare desktop clients ONLY use the Supabase project URL
 * and the publishable (anon) key. If a config accidentally contains a
 * "service_role" key field or token, loading is rejected with a clear error.
 *
 * Note: Database connectivity is implemented in Phase 2.
 */
class AppConfig : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isConfigured READ isConfigured NOTIFY configChanged)
    Q_PROPERTY(QString supabaseUrl READ supabaseUrl NOTIFY configChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY configChanged)
    Q_PROPERTY(QString configFilePath READ configFilePath NOTIFY configChanged)

public:
    explicit AppConfig(QObject *parent = nullptr);

    Q_INVOKABLE bool reload();

    bool isConfigured() const { return m_isConfigured; }
    QString supabaseUrl() const { return m_supabaseUrl; }
    QString publishableKey() const { return m_publishableKey; }
    int requestTimeoutMs() const { return m_requestTimeoutMs; }
    QString statusMessage() const { return m_statusMessage; }
    QString configFilePath() const { return m_configFilePath; }

signals:
    void configChanged();

private:
    QString locateConfigFile() const;
    bool looksLikeServiceRoleKey(const QString &key) const;

    bool m_isConfigured = false;
    QString m_supabaseUrl;
    QString m_publishableKey;
    int m_requestTimeoutMs = 15000;
    QString m_statusMessage;
    QString m_configFilePath;
};
