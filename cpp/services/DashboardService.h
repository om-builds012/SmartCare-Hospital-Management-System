#pragma once

#include "../api/SupabaseTypes.h"

#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrlQuery>
#include <QVariantList>
#include <QVariantMap>

class SupabaseClient;

/**
 * @brief Asynchronous, role-aware live dashboard KPI service (Phase 2C).
 *
 * Security & honesty rules:
 * - Queries Supabase exclusively through SupabaseClient using the signed-in
 *   user's JWT and existing PostgreSQL Row Level Security (RLS) policies.
 * - Fetches only IDs/status/amount aggregates (no sensitive patient PII).
 * - Never fabricates numbers: empty tables report "0", RLS blocks report
 *   "RLS Blocked", schema/column mismatches report "Schema Check", and
 *   Preview Mode honestly shows "--" ("Preview Only").
 * - Runs all requests asynchronously so the Qt UI thread never blocks.
 */
class DashboardService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList kpiCards READ kpiCards NOTIFY dashboardChanged)
    Q_PROPERTY(bool isLoading READ isLoading NOTIFY loadingChanged)
    Q_PROPERTY(int errorCount READ errorCount NOTIFY dashboardChanged)
    Q_PROPERTY(QString globalError READ globalError NOTIFY dashboardChanged)
    Q_PROPERTY(QString lastUpdatedText READ lastUpdatedText NOTIFY dashboardChanged)
    Q_PROPERTY(QString roleDashboardTitle READ roleDashboardTitle NOTIFY dashboardChanged)
    Q_PROPERTY(QString statusSummary READ statusSummary NOTIFY dashboardChanged)
    Q_PROPERTY(QStringList diagnostics READ diagnostics NOTIFY dashboardChanged)

public:
    explicit DashboardService(SupabaseClient *supabase, QObject *parent = nullptr);

    QVariantList kpiCards() const { return m_kpiCards; }
    bool isLoading() const { return m_pendingRequests > 0; }
    int errorCount() const { return m_errorCount; }
    QString globalError() const { return m_globalError; }
    QString lastUpdatedText() const { return m_lastUpdatedText; }
    QString roleDashboardTitle() const { return m_roleDashboardTitle; }
    QString statusSummary() const { return m_statusSummary; }
    QStringList diagnostics() const { return m_diagnostics; }

    /**
     * @brief Configures active role/session context and builds matching KPI cards.
     * Triggers live queries immediately when `isRealAuth` is true.
     */
    void setSessionContext(const QString &role, const QString &userId, bool isRealAuth);

    /**
     * @brief Clears session context and resets dashboard cards on sign-out.
     */
    void clear();

    /**
     * @brief Manually refreshes live dashboard KPIs for the active role.
     * Safe to call from QML Refresh / Retry buttons.
     */
    Q_INVOKABLE void refresh();

signals:
    void dashboardChanged();
    void loadingChanged();

private:
    struct CardSpec {
        QString id;
        QString label;
        QString caption;
        QString iconName;
        QString accentColor;
        QString targetPage;
    };

    void buildCardsForRole(const QString &role, bool loadingState, bool previewMode);
    QVariantMap makeCardMap(const CardSpec &spec,
                            const QString &valueText,
                            const QString &caption,
                            const QString &badgeText,
                            const QString &badgeVariant) const;
    void updateCard(const QString &cardId,
                    const QString &valueText,
                    const QString &caption,
                    const QString &badgeText,
                    const QString &badgeVariant,
                    const QString &diagnosticNote = QString());
    void applyErrorToCard(const QString &cardId,
                          const QString &tableName,
                          const SupabaseResponse &resp);

    void beginRequest(int generation);
    void endRequest(int generation);
    void finishRefreshIfDone(int generation);

    // Reusable query helpers
    void fetchExactCount(int generation,
                         const QString &cardId,
                         const QString &table,
                         const QUrlQuery &filters,
                         const QString &successCaption);
    void fetchRevenueSum(int generation,
                         const QString &cardId,
                         const QString &table,
                         const QUrlQuery &filters,
                         const QString &successCaption);
    void fetchUniquePatientCountForDoctor(int generation,
                                          const QString &cardId,
                                          const QString &doctorId);
    void resolveDoctorAndFetch(int generation, int attemptIndex);

    // Role dispatchers
    void loadAdminDashboard(int generation);
    void loadDoctorDashboard(int generation, const QString &doctorId);
    void loadReceptionistDashboard(int generation);
    void loadNurseDashboard(int generation);
    void loadLabTechDashboard(int generation);
    void loadAccountantDashboard(int generation);
    void loadPharmacistDashboard(int generation);

    static QUrlQuery todayDateQuery(const QString &columnName);
    static QUrlQuery todayTimestampRangeQuery(const QString &columnName);

    SupabaseClient *m_supabase = nullptr;
    QString m_role;
    QString m_userId;
    QString m_resolvedDoctorId;
    bool m_isRealAuth = false;

    int m_generation = 0;
    int m_pendingRequests = 0;
    int m_errorCount = 0;
    QString m_globalError;
    QString m_lastUpdatedText;
    QString m_roleDashboardTitle = QStringLiteral("Hospital Overview");
    QString m_statusSummary;
    QStringList m_diagnostics;

    QVariantList m_kpiCards;
    QHash<QString, int> m_cardIndexById;
};
