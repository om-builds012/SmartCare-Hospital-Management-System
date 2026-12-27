#include "NavigationManager.h"
#include "AccessControl.h"

namespace {
QVariantMap makePage(const QString &id,
                     const QString &title,
                     const QString &shortLabel,
                     const QString &icon,
                     const QString &groupId,
                     const QString &groupLabel,
                     const QString &phase,
                     const QString &subtitle,
                     const QStringList &plannedFeatures)
{
    QVariantMap map;
    map.insert(QStringLiteral("id"), id);
    map.insert(QStringLiteral("title"), title);
    map.insert(QStringLiteral("shortLabel"), shortLabel);
    map.insert(QStringLiteral("icon"), icon);
    map.insert(QStringLiteral("groupId"), groupId);
    map.insert(QStringLiteral("groupLabel"), groupLabel);
    map.insert(QStringLiteral("phase"), phase);
    map.insert(QStringLiteral("subtitle"), subtitle);
    map.insert(QStringLiteral("plannedFeatures"), plannedFeatures);
    return map;
}
} // namespace

NavigationManager::NavigationManager(AccessControl *accessControl, QObject *parent)
    : QObject(parent)
    , m_accessControl(accessControl)
{
    buildNavigationCatalog();
    rebuildFilteredMenus();

    if (m_accessControl) {
        connect(m_accessControl, &AccessControl::roleChanged, this, [this]() {
            rebuildFilteredMenus();
            // Enforce RBAC immediately if the current page is no longer allowed
            if (!canAccessPage(m_currentPageId)) {
                m_history.clear();
                m_currentPageId = QStringLiteral("dashboard");
                emit currentPageChanged(m_currentPageId);
            }
        });
    }
}

void NavigationManager::buildNavigationCatalog()
{
    // All 14 required modules
    m_catalogPages = {
        makePage("dashboard", "Dashboard", "Dashboard", "dashboard", "primary", "Core", "",
                 "Centralized hospital overview, key metrics, appointments, and department status.",
                 {}),

        makePage("patients", "Patients", "Patients", "patients", "primary", "Core", "",
                 "Register patients, maintain complete profiles, and inspect linked medical histories.",
                 {}),

        makePage("doctors", "Doctors", "Doctors", "doctors", "primary", "Core", "",
                 "Manage specialist profiles, department assignments, and weekly availability schedules.",
                 {}),

        makePage("appointments", "Appointments", "Appointments", "appointments", "primary", "Core", "",
                 "Book, reschedule, and track patient appointments with double-booking prevention.",
                 {}),

        makePage("departments", "Departments", "Departments", "departments", "primary", "Core", "",
                 "Configure multi-specialty hospital departments, heads of department, and capacity.",
                 {}),

        makePage("opd", "OPD Management", "OPD", "opd", "clinical", "Clinical", "",
                 "Outpatient consultation workflows, clinical notes, diagnoses, and follow-up scheduling.",
                 {}),

        makePage("ipd", "IPD Management", "IPD", "ipd", "clinical", "Clinical", "",
                 "Inpatient admissions, ward/bed transfers, ongoing treatment plans, and discharges.",
                 {}),

        makePage("emergency", "Emergency", "Emergency", "emergency", "clinical", "Clinical", "",
                 "Rapid triage registration, priority color coding, and immediate doctor assignment.",
                 {}),

        makePage("laboratory", "Laboratory", "Laboratory", "laboratory", "operations", "Operations", "",
                 "Manage diagnostic test requests, sample statuses, lab results, and report delivery.",
                 {}),

        makePage("pharmacy", "Pharmacy", "Pharmacy", "pharmacy", "operations", "Operations", "",
                 "Dispense prescriptions written by doctors.",
                 {}),

        makePage("beds", "Beds & Wards", "Beds & Wards", "beds", "operations", "Operations", "",
                 "Monitor real-time bed availability across wards, reservations, and maintenance states.",
                 {}),

        makePage("billing", "Billing & Accounts", "Billing", "billing", "admin", "Admin", "",
                 "Generate itemized hospital invoices across consultation, lab, pharmacy, and room charges.",
                 {}),

        makePage("staff", "Staff Management", "Staff", "staff", "admin", "Admin", "",
                 "Manage non-doctor employees, designations, shifts, availability, and attendance.",
                 {}),

        makePage("reports", "Reports & Analytics", "Reports", "reports", "admin", "Admin", "",
                 "Analyze daily/monthly patient volume, revenue trends, occupancy, and department KPIs.",
                 {})
    };

    m_pageLookup.clear();
    for (const QVariant &item : m_catalogPages) {
        const QVariantMap map = item.toMap();
        m_pageLookup.insert(map.value(QStringLiteral("id")).toString(), map);
    }
}

void NavigationManager::rebuildFilteredMenus()
{
    m_allPages.clear();
    m_primaryPages.clear();
    QVariantList clinicalItems;
    QVariantList operationsItems;
    QVariantList adminItems;

    for (const QVariant &item : m_catalogPages) {
        const QVariantMap map = item.toMap();
        const QString id = map.value(QStringLiteral("id")).toString();

        // Hide navigation items the active role cannot access
        if (!canAccessPage(id)) {
            continue;
        }

        const QString groupId = map.value(QStringLiteral("groupId")).toString();
        m_allPages.append(map);

        if (groupId == QLatin1String("primary")) {
            m_primaryPages.append(map);
        } else if (groupId == QLatin1String("clinical")) {
            clinicalItems.append(map);
        } else if (groupId == QLatin1String("operations")) {
            operationsItems.append(map);
        } else if (groupId == QLatin1String("admin")) {
            adminItems.append(map);
        }
    }

    auto makeGroup = [](const QString &id, const QString &label, const QString &icon, const QVariantList &items) {
        QVariantMap g;
        g.insert(QStringLiteral("id"), id);
        g.insert(QStringLiteral("label"), label);
        g.insert(QStringLiteral("icon"), icon);
        g.insert(QStringLiteral("items"), items);
        return g;
    };

    m_groupedMenus.clear();
    if (!clinicalItems.isEmpty()) {
        m_groupedMenus.append(makeGroup(QStringLiteral("clinical"), QStringLiteral("Clinical"), QStringLiteral("opd"), clinicalItems));
    }
    if (!operationsItems.isEmpty()) {
        m_groupedMenus.append(makeGroup(QStringLiteral("operations"), QStringLiteral("Operations"), QStringLiteral("beds"), operationsItems));
    }
    if (!adminItems.isEmpty()) {
        m_groupedMenus.append(makeGroup(QStringLiteral("admin"), QStringLiteral("Admin"), QStringLiteral("reports"), adminItems));
    }

    emit navigationChanged();
}

bool NavigationManager::canAccessPage(const QString &pageId) const
{
    if (!m_accessControl) {
        return true;
    }
    return m_accessControl->canAccessPage(pageId);
}

QVariantMap NavigationManager::currentPageInfo() const
{
    return pageInfoById(m_currentPageId);
}

QVariantMap NavigationManager::pageInfoById(const QString &pageId) const
{
    if (m_pageLookup.contains(pageId)) {
        return m_pageLookup.value(pageId);
    }
    return m_pageLookup.value(QStringLiteral("dashboard"));
}

void NavigationManager::navigateTo(const QString &pageId)
{
    if (!m_pageLookup.contains(pageId)) {
        return;
    }

    // Hard route protection: block unauthorized navigation even if triggered programmatically
    if (!canAccessPage(pageId)) {
        const QString title = m_pageLookup.value(pageId).value(QStringLiteral("title")).toString();
        const QString role = m_accessControl ? m_accessControl->currentRole() : QStringLiteral("Unassigned");
        emit accessDenied(pageId, title, role);
        return;
    }

    if (pageId == m_currentPageId) {
        return;
    }

    // Keep history bounded to avoid unbounded growth
    if (m_history.size() >= 25) {
        m_history.removeFirst();
    }
    m_history.append(m_currentPageId);
    m_currentPageId = pageId;
    emit currentPageChanged(m_currentPageId);
}

void NavigationManager::goBack()
{
    while (!m_history.isEmpty()) {
        const QString previous = m_history.takeLast();
        if (canAccessPage(previous)) {
            m_currentPageId = previous;
            emit currentPageChanged(m_currentPageId);
            return;
        }
    }
}

void NavigationManager::resetToDashboard()
{
    m_history.clear();
    m_currentPageId = QStringLiteral("dashboard");
    emit currentPageChanged(m_currentPageId);
}

bool NavigationManager::isGroupActive(const QString &groupId) const
{
    const QVariantMap info = currentPageInfo();
    return info.value(QStringLiteral("groupId")).toString() == groupId;
}
