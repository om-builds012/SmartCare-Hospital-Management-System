#include "SupabaseClient.h"
#include "../utils/AppConfig.h"

SupabaseClient::SupabaseClient(AppConfig *config, QObject *parent)
    : QObject(parent)
    , m_config(config)
    , m_connectionState(QStringLiteral("Not Connected (Phase 2)"))
{
    Q_UNUSED(m_network);
}

void SupabaseClient::checkConnection()
{
    if (!m_config || !m_config->isConfigured()) {
        m_isConnected = false;
        m_connectionState = QStringLiteral("Not Configured (Phase 2)");
        emit connectionStateChanged();
        emit statusNotification(
            QStringLiteral("Supabase Setup Pending"),
            QStringLiteral("Database schema, Auth, and REST API calls are scheduled for Phase 2."),
            QStringLiteral("info")
        );
        return;
    }

    // Config file exists, but actual REST requests are intentionally implemented in Phase 2.
    m_isConnected = false;
    m_connectionState = QStringLiteral("Config Ready — Integration Pending Phase 2");
    emit connectionStateChanged();
    emit statusNotification(
        QStringLiteral("Phase 1 Foundation Active"),
        QStringLiteral("Your supabase.json file is valid. Live requests will be enabled in Phase 2."),
        QStringLiteral("info")
    );
}
