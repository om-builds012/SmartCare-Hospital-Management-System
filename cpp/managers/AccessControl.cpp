#include "AccessControl.h"

AccessControl::AccessControl(QObject *parent)
    : QObject(parent)
{
    clearRole();
}

QStringList AccessControl::supportedRoles()
{
    return {
        QStringLiteral("Admin"),
        QStringLiteral("Doctor"),
        QStringLiteral("Receptionist"),
        QStringLiteral("Nurse"),
        QStringLiteral("Lab Technician"),
        QStringLiteral("Pharmacist"),
        QStringLiteral("Accountant")
    };
}

QString AccessControl::normalizeRole(const QString &rawRole)
{
    QString key = rawRole.trimmed().toLower();
    key.replace(QLatin1Char('-'), QLatin1Char('_'));
    key.replace(QLatin1Char(' '), QLatin1Char('_'));

    if (key == QLatin1String("admin") || key == QLatin1String("administrator") ||
        key == QLatin1String("super_admin")) {
        return QStringLiteral("Admin");
    }
    if (key == QLatin1String("doctor") || key == QLatin1String("physician")) {
        return QStringLiteral("Doctor");
    }
    if (key == QLatin1String("receptionist") || key == QLatin1String("front_desk")) {
        return QStringLiteral("Receptionist");
    }
    if (key == QLatin1String("nurse") || key == QLatin1String("nursing")) {
        return QStringLiteral("Nurse");
    }
    if (key == QLatin1String("lab_technician") || key == QLatin1String("lab_tech") ||
        key == QLatin1String("laboratory") || key == QLatin1String("labtechnician")) {
        return QStringLiteral("Lab Technician");
    }
    if (key == QLatin1String("pharmacist") || key == QLatin1String("pharmacy")) {
        return QStringLiteral("Pharmacist");
    }
    if (key == QLatin1String("accountant") || key == QLatin1String("billing") ||
        key == QLatin1String("finance")) {
        return QStringLiteral("Accountant");
    }

    return QString(); // Unrecognized role -> fail closed
}

void AccessControl::clearRole()
{
    m_currentRole = QStringLiteral("Unassigned");
    m_roleRecognized = false;
    m_allowedPages.clear();
    m_allowedActions.clear();
    m_permissionSummary = QStringLiteral("No active permissions. Sign in with an authorized account.");
    emit roleChanged();
}

void AccessControl::setRole(const QString &rawRole)
{
    const QString canonical = normalizeRole(rawRole);
    if (canonical.isEmpty()) {
        clearRole();
        m_currentRole = rawRole.trimmed().isEmpty()
            ? QStringLiteral("Unassigned")
            : rawRole.trimmed();
        m_permissionSummary = QStringLiteral(
            "Role '%1' is not recognized by SmartCare RBAC. All restricted modules remain blocked."
        ).arg(m_currentRole);
        emit roleChanged();
        return;
    }

    m_currentRole = canonical;
    m_roleRecognized = true;
    applyPolicyForRole(canonical);
    emit roleChanged();
}

void AccessControl::applyPolicyForRole(const QString &canonicalRole)
{
    m_allowedPages.clear();
    m_allowedActions.clear();

    if (canonicalRole == QLatin1String("Admin")) {
        m_allowedPages = {
            "dashboard", "patients", "doctors", "appointments", "departments",
            "opd", "ipd", "emergency", "laboratory", "pharmacy", "beds",
            "billing", "staff", "reports"
        };
        m_allowedActions = {
            "admin.all", "patients.view", "patients.create", "patients.edit",
            "doctors.manage", "departments.manage", "appointments.view",
            "appointments.create", "appointments.update_status",
            "opd.manage", "ipd.manage", "emergency.manage",
            "lab.view", "lab.manage_orders", "pharmacy.view", "pharmacy.dispense",
            "beds.view", "beds.allocate", "billing.view", "billing.manage",
            "staff.manage", "reports.view"
        };
        m_permissionSummary = QStringLiteral("Full administrative access across all 14 hospital modules.");
    } else if (canonicalRole == QLatin1String("Doctor")) {
        m_allowedPages = {
            "dashboard", "patients", "doctors", "appointments", "departments",
            "opd", "ipd", "emergency", "laboratory", "pharmacy", "beds"
        };
        m_allowedActions = {
            "patients.view", "patients.edit", "appointments.view",
            "appointments.update_status", "opd.manage", "ipd.manage",
            "emergency.manage", "lab.view", "lab.request", "pharmacy.view",
            "prescriptions.create", "beds.view"
        };
        m_permissionSummary = QStringLiteral("Clinical access: patients, appointments, OPD/IPD, emergency, labs, prescriptions, beds.");
    } else if (canonicalRole == QLatin1String("Receptionist")) {
        m_allowedPages = {
            "dashboard", "patients", "doctors", "appointments", "departments",
            "opd", "emergency", "beds", "billing"
        };
        m_allowedActions = {
            "patients.view", "patients.create", "patients.edit",
            "appointments.view", "appointments.create", "appointments.update_status",
            "emergency.register", "beds.view", "billing.view", "billing.manage"
        };
        m_permissionSummary = QStringLiteral("Front-desk access: patient registration, appointments, triage intake, beds & desk billing.");
    } else if (canonicalRole == QLatin1String("Nurse")) {
        m_allowedPages = {
            "dashboard", "patients", "doctors", "appointments", "departments",
            "opd", "ipd", "emergency", "laboratory", "beds"
        };
        m_allowedActions = {
            "patients.view", "appointments.view", "opd.view", "ipd.manage",
            "emergency.manage", "lab.view", "beds.view", "beds.allocate"
        };
        m_permissionSummary = QStringLiteral("Nursing access: patients, OPD/IPD care, emergency, lab viewing, and bed allocation.");
    } else if (canonicalRole == QLatin1String("Lab Technician")) {
        m_allowedPages = {
            "dashboard", "patients", "departments", "laboratory"
        };
        m_allowedActions = {
            "patients.view", "lab.view", "lab.manage_orders", "lab.enter_results"
        };
        m_permissionSummary = QStringLiteral("Laboratory access: diagnostic orders, sample status, and result entry.");
    } else if (canonicalRole == QLatin1String("Pharmacist")) {
        m_allowedPages = {
            "dashboard", "patients", "departments", "pharmacy", "billing"
        };
        m_allowedActions = {
            "patients.view", "pharmacy.view", "pharmacy.dispense", "billing.view"
        };
        m_permissionSummary = QStringLiteral("Pharmacy access: inventory, prescriptions dispensing, and pharmacy billing view.");
    } else if (canonicalRole == QLatin1String("Accountant")) {
        m_allowedPages = {
            "dashboard", "patients", "departments", "billing", "reports"
        };
        m_allowedActions = {
            "patients.view", "billing.view", "billing.manage", "reports.view"
        };
        m_permissionSummary = QStringLiteral("Finance access: invoices, payments, and financial analytics reports.");
    }
}

QString AccessControl::roleBadgeVariant() const
{
    if (!m_roleRecognized) {
        return QStringLiteral("danger");
    }
    if (m_currentRole == QLatin1String("Admin")) return QStringLiteral("navy");
    if (m_currentRole == QLatin1String("Doctor")) return QStringLiteral("teal");
    if (m_currentRole == QLatin1String("Nurse")) return QStringLiteral("success");
    if (m_currentRole == QLatin1String("Receptionist")) return QStringLiteral("info");
    if (m_currentRole == QLatin1String("Lab Technician")) return QStringLiteral("info");
    if (m_currentRole == QLatin1String("Pharmacist")) return QStringLiteral("warning");
    return QStringLiteral("neutral");
}

QStringList AccessControl::allowedPageIds() const
{
    QStringList list = m_allowedPages.values();
    list.sort();
    return list;
}

bool AccessControl::canAccessPage(const QString &pageId) const
{
    if (!m_roleRecognized) {
        return false;
    }
    return m_allowedPages.contains(pageId);
}

bool AccessControl::canPerformAction(const QString &actionKey) const
{
    if (!m_roleRecognized) {
        return false;
    }
    return m_allowedActions.contains(QStringLiteral("admin.all")) ||
           m_allowedActions.contains(actionKey);
}
