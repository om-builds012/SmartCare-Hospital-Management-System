#pragma once

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

/**
 * @brief Centralized Role-Based Access Control (RBAC) policy engine.
 *
 * Security principle: FAIL CLOSED.
 * Any unrecognized or missing role receives ZERO module access until the user
 * signs in with a valid, supported role from the Supabase `profiles` table.
 *
 * Note: Client-side RBAC improves UX and guards routes/actions, while Supabase
 * PostgreSQL Row Level Security (RLS) remains the authoritative server-side barrier.
 */
class AccessControl : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString currentRole READ currentRole NOTIFY roleChanged)
    Q_PROPERTY(QString roleBadgeVariant READ roleBadgeVariant NOTIFY roleChanged)
    Q_PROPERTY(bool isRoleRecognized READ isRoleRecognized NOTIFY roleChanged)
    Q_PROPERTY(int allowedPageCount READ allowedPageCount NOTIFY roleChanged)
    Q_PROPERTY(QStringList allowedPageIds READ allowedPageIds NOTIFY roleChanged)
    Q_PROPERTY(QString permissionSummary READ permissionSummary NOTIFY roleChanged)

public:
    explicit AccessControl(QObject *parent = nullptr);

    /**
     * @brief Normalizes a raw role string from Supabase (e.g. "lab_tech", "DOCTOR",
     *        "Lab Technician") into the canonical display role name.
     *        Returns empty string if unrecognized.
     */
    static QString normalizeRole(const QString &rawRole);

    /**
     * @brief Sets the active role. Passing an empty or unrecognized role clears
     *        all permissions (fail-closed).
     */
    void setRole(const QString &rawRole);
    void clearRole();

    QString currentRole() const { return m_currentRole; }
    QString roleBadgeVariant() const;
    bool isRoleRecognized() const { return m_roleRecognized; }
    int allowedPageCount() const { return m_allowedPages.size(); }
    QStringList allowedPageIds() const;
    QString permissionSummary() const { return m_permissionSummary; }

    /**
     * @brief Checks whether the active role is allowed to open a navigation module.
     */
    Q_INVOKABLE bool canAccessPage(const QString &pageId) const;

    /**
     * @brief Checks whether the active role is allowed to execute a protected action
     *        (e.g., "patients.create", "lab.manage_orders", "pharmacy.dispense").
     */
    Q_INVOKABLE bool canPerformAction(const QString &actionKey) const;

    /**
     * @brief Returns all canonical roles supported by SmartCare RBAC.
     */
    static QStringList supportedRoles();

signals:
    void roleChanged();

private:
    void applyPolicyForRole(const QString &canonicalRole);

    QString m_currentRole = QStringLiteral("Unassigned");
    bool m_roleRecognized = false;
    QSet<QString> m_allowedPages;
    QSet<QString> m_allowedActions;
    QString m_permissionSummary;
};
