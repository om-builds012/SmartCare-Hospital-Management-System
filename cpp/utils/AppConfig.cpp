#include "AppConfig.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>

AppConfig::AppConfig(QObject *parent)
    : QObject(parent)
{
    reload();
}

QString AppConfig::locateConfigFile() const
{
    // Search next to executable, working directory, and parent project folder
    // (covers Qt Creator / Ninja build/SmartCare.exe and multi-config build/Debug/)
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        QDir(appDir).filePath(QStringLiteral("config/supabase.json")),
        QDir(QDir::currentPath()).filePath(QStringLiteral("config/supabase.json")),
        QDir(appDir).filePath(QStringLiteral("../config/supabase.json")),
        QDir(appDir).filePath(QStringLiteral("../../config/supabase.json"))
    };

    for (const QString &path : candidates) {
        if (QFileInfo::exists(path)) {
            return QFileInfo(path).absoluteFilePath();
        }
    }
    return QDir(QDir::currentPath()).filePath(QStringLiteral("config/supabase.json"));
}

bool AppConfig::isLegacyJwtKey() const
{
    return m_publishableKey.startsWith(QStringLiteral("eyJ")) &&
           m_publishableKey.split(QLatin1Char('.')).size() == 3;
}

bool AppConfig::looksLikeSecretKey(const QString &key) const
{
    const QString lower = key.toLower();
    if (lower.contains(QStringLiteral("service_role")) ||
        lower.startsWith(QStringLiteral("sb_secret_"))) {
        return true;
    }

    // Best-effort check for legacy JWT payload containing "role":"service_role"
    const QStringList parts = key.split(QLatin1Char('.'));
    if (parts.size() == 3) {
        const QByteArray payload = QByteArray::fromBase64(
            parts.at(1).toUtf8(),
            QByteArray::Base64UrlEncoding
        );
        if (payload.toLower().contains("service_role")) {
            return true;
        }
    }
    return false;
}

bool AppConfig::reload()
{
    m_isConfigured = false;
    m_supabaseUrl.clear();
    m_publishableKey.clear();
    m_keyTypeLabel = QStringLiteral("None");
    m_requestTimeoutMs = 15000;
    m_configFilePath = locateConfigFile();

    QFile file(m_configFilePath);
    if (!file.exists()) {
        m_statusMessage = QStringLiteral(
            "config/supabase.json not found. Copy config/supabase.example.json to config/supabase.json."
        );
        emit configChanged();
        return false;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        m_statusMessage = QStringLiteral("Could not open configuration file: %1").arg(file.errorString());
        emit configChanged();
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        m_statusMessage = QStringLiteral("Invalid JSON in supabase.json: %1").arg(parseError.errorString());
        emit configChanged();
        return false;
    }

    const QJsonObject obj = doc.object();

    // Hard security block against accidental secret/service_role key fields
    static const QStringList forbiddenFields = {
        QStringLiteral("service_role_key"),
        QStringLiteral("supabase_service_role_key"),
        QStringLiteral("secret_key"),
        QStringLiteral("supabase_secret_key")
    };
    for (const QString &field : forbiddenFields) {
        if (obj.contains(field)) {
            m_statusMessage = QStringLiteral(
                "Security block: Remove secret/service_role key field '%1' from desktop config."
            ).arg(field);
            emit configChanged();
            return false;
        }
    }

    QString url = obj.value(QStringLiteral("supabase_url")).toString().trimmed();
    while (url.endsWith(QLatin1Char('/'))) {
        url.chop(1);
    }

    // Prefer supabase_publishable_key; allow supabase_anon_key as legacy fallback alias
    QString key = obj.value(QStringLiteral("supabase_publishable_key")).toString().trimmed();
    if (key.isEmpty()) {
        key = obj.value(QStringLiteral("supabase_anon_key")).toString().trimmed();
    }

    const int timeout = obj.value(QStringLiteral("request_timeout_ms")).toInt(15000);

    if (url.isEmpty() || key.isEmpty() ||
        url.contains(QStringLiteral("YOUR_PROJECT_ID")) ||
        key.contains(QStringLiteral("YOUR_KEY_HERE")) ||
        key.contains(QStringLiteral("YOUR_SUPABASE_"))) {
        m_statusMessage = QStringLiteral("Placeholder values detected in config/supabase.json.");
        emit configChanged();
        return false;
    }

    if (!url.startsWith(QStringLiteral("https://"))) {
        m_statusMessage = QStringLiteral("Supabase URL must start with https://");
        emit configChanged();
        return false;
    }

    if (looksLikeSecretKey(key)) {
        m_statusMessage = QStringLiteral(
            "Security block: Secret/service_role key detected. Use the publishable key only."
        );
        emit configChanged();
        return false;
    }

    m_supabaseUrl = url;
    m_publishableKey = key;
    m_requestTimeoutMs = qBound(3000, timeout, 60000);

    if (key.startsWith(QStringLiteral("sb_publishable_"))) {
        m_keyTypeLabel = QStringLiteral("Publishable (sb_publishable_...)");
    } else if (isLegacyJwtKey()) {
        m_keyTypeLabel = QStringLiteral("Legacy Anon JWT");
    } else {
        m_keyTypeLabel = QStringLiteral("Custom Public Key");
    }

    m_isConfigured = true;
    m_statusMessage = QStringLiteral("Configuration loaded securely (%1).").arg(m_keyTypeLabel);
    emit configChanged();
    return true;
}
