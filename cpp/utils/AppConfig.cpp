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
    // Search next to executable first, then current working directory
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        QDir(appDir).filePath(QStringLiteral("config/supabase.json")),
        QDir(QDir::currentPath()).filePath(QStringLiteral("config/supabase.json")),
        QDir(appDir).filePath(QStringLiteral("../config/supabase.json"))
    };

    for (const QString &path : candidates) {
        if (QFileInfo::exists(path)) {
            return QFileInfo(path).absoluteFilePath();
        }
    }
    return QDir(QDir::currentPath()).filePath(QStringLiteral("config/supabase.json"));
}

bool AppConfig::looksLikeServiceRoleKey(const QString &key) const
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
    m_requestTimeoutMs = 15000;
    m_configFilePath = locateConfigFile();

    QFile file(m_configFilePath);
    if (!file.exists()) {
        m_statusMessage = QStringLiteral("No config/supabase.json found yet (planned for Phase 2).");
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

    // Refuse any config that includes a secret/service_role key
    if (obj.contains(QStringLiteral("service_role_key")) ||
        obj.contains(QStringLiteral("supabase_service_role_key"))) {
        m_statusMessage = QStringLiteral("Security block: Remove service_role keys from desktop config.");
        emit configChanged();
        return false;
    }

    const QString url = obj.value(QStringLiteral("supabase_url")).toString().trimmed();
    const QString key = obj.value(QStringLiteral("supabase_publishable_key")).toString().trimmed();
    const int timeout = obj.value(QStringLiteral("request_timeout_ms")).toInt(15000);

    if (url.isEmpty() || key.isEmpty() ||
        url.contains(QStringLiteral("YOUR_PROJECT_ID")) ||
        key.contains(QStringLiteral("YOUR_SUPABASE_"))) {
        m_statusMessage = QStringLiteral("Placeholder values detected in supabase.json (configure in Phase 2).");
        emit configChanged();
        return false;
    }

    if (!url.startsWith(QStringLiteral("https://"))) {
        m_statusMessage = QStringLiteral("Supabase URL must start with https://");
        emit configChanged();
        return false;
    }

    if (looksLikeServiceRoleKey(key)) {
        m_statusMessage = QStringLiteral("Security block: service_role JWT detected. Use the publishable/anon key only.");
        emit configChanged();
        return false;
    }

    m_supabaseUrl = url;
    m_publishableKey = key;
    m_requestTimeoutMs = qBound(3000, timeout, 60000);
    m_isConfigured = true;
    m_statusMessage = QStringLiteral("Configuration loaded (REST client activates in Phase 2).");
    emit configChanged();
    return true;
}
