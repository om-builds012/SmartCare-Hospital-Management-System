#pragma once

#include <QObject>
#include <QString>

/**
 * @brief Loads non-secret client configuration from config/supabase.json.
 *
 * Security rules:
 * - SmartCare desktop clients ONLY use the Supabase project URL and the
 *   publishable key (sb_publishable_... or legacy anon JWT).
 * - Any config containing a service_role or sb_secret_ key is rejected.
 * - Full API keys are NEVER logged or exposed to QML properties.
 */
class AppConfig : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isConfigured READ isConfigured NOTIFY configChanged)
    Q_PROPERTY(QString supabaseUrl READ supabaseUrl NOTIFY configChanged)
    Q_PROPERTY(QString keyTypeLabel READ keyTypeLabel NOTIFY configChanged)
    Q_PROPERTY(int requestTimeoutMs READ requestTimeoutMs NOTIFY configChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY configChanged)
    Q_PROPERTY(QString configFilePath READ configFilePath NOTIFY configChanged)

public:
    explicit AppConfig(QObject *parent = nullptr);

    Q_INVOKABLE bool reload();

    bool isConfigured() const { return m_isConfigured; }
    QString supabaseUrl() const { return m_supabaseUrl; }
    QString publishableKey() const { return m_publishableKey; }
    QString keyTypeLabel() const { return m_keyTypeLabel; }
    int requestTimeoutMs() const { return m_requestTimeoutMs; }
    QString statusMessage() const { return m_statusMessage; }
    QString configFilePath() const { return m_configFilePath; }

    /**
     * @brief Returns true when the loaded key is a legacy 3-part JWT (eyJ...).
     * Modern opaque sb_publishable_... keys return false.
     */
    bool isLegacyJwtKey() const;

signals:
    void configChanged();

private:
    QString locateConfigFile() const;
    bool looksLikeSecretKey(const QString &key) const;

    bool m_isConfigured = false;
    QString m_supabaseUrl;
    QString m_publishableKey;
    QString m_keyTypeLabel = QStringLiteral("None");
    int m_requestTimeoutMs = 15000;
    QString m_statusMessage;
    QString m_configFilePath;
};
