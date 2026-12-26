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
        makePage("dashboard", "Dashboard", "Dashboard", "dashboard", "primary", "Core", "Phase 1 & 2",
                 "Centralized hospital overview, key metrics, appointments, and department status.",
                 { "Live KPI counters connected to Supabase PostgreSQL",
                   "Appointment overview and recent activity feed",
                   "Department-wise occupancy and performance charts",
                   "Role-aware quick actions and system alerts" }),

        makePage("patients", "Patients", "Patients", "patients", "primary", "Core", "Phase 3",
                 "Register patients, maintain complete profiles, and inspect linked medical histories.",
                 { "New patient registration with unique Patient ID generation",
                   "Search and filter by name, ID, blood group, or phone",
                   "Medical history, allergies, and emergency contact details",
                   "Linked appointments, OPD/IPD admissions, and billing summary" }),

        makePage("doctors", "Doctors", "Doctors", "doctors", "primary", "Core", "Phase 3",
                 "Manage specialist profiles, department assignments, and weekly availability schedules.",
                 { "Add and update doctor profiles and specializations",
                   "Department assignment and consultation fee configuration",
                   "Weekly availability schedule and slot management",
                   "Appointment history and active workload overview" }),

        makePage("appointments", "Appointments", "Appointments", "appointments", "primary", "Core", "Phase 3",
                 "Book, reschedule, and track patient appointments with double-booking prevention.",
                 { "Real-time doctor availability checks before booking",
                   "Database-backed double-booking conflict prevention",
                   "Reschedule, cancel, check-in, and complete workflows",
                   "Status filtering across Scheduled, Confirmed, Completed, and Cancelled" }),

        makePage("departments", "Departments", "Departments", "departments", "primary", "Core", "Phase 3",
                 "Configure multi-specialty hospital departments, heads of department, and capacity.",
                 { "Manage 10+ specialties (Cardiology, Neurology, Orthopedics, Pediatrics, etc.)",
                   "Assign department heads, doctors, and room wings",
                   "Track active doctors, patients, and department performance",
                   "Admin controls for adding or updating hospital units" }),

        makePage("opd", "OPD Management", "OPD", "opd", "clinical", "Clinical", "Phase 3",
                 "Outpatient consultation workflows, clinical notes, diagnoses, and follow-up scheduling.",
                 { "OPD queue and doctor assignment",
                   "Consultation records and structured diagnosis notes",
                   "Digital prescriptions linked to Pharmacy inventory",
                   "One-click follow-up appointment scheduling" }),

        makePage("ipd", "IPD Management", "IPD", "ipd", "clinical", "Clinical", "Phase 4",
                 "Inpatient admissions, ward/bed transfers, ongoing treatment plans, and discharges.",
                 { "Admission workflow linked directly to live available beds",
                   "Attending doctor assignment and daily treatment notes",
                   "Ward transfer history and automatic bed status updates",
                   "Structured discharge summary and billing handoff" }),

        makePage("emergency", "Emergency", "Emergency", "emergency", "clinical", "Clinical", "Phase 4",
                 "Rapid triage registration, priority color coding, and immediate doctor assignment.",
                 { "Fast emergency patient registration and triage priority levels",
                   "On-duty emergency doctor assignment",
                   "Real-time case tracking (Critical, Urgent, Standard)",
                   "Direct escalation to IPD admission or operating unit" }),

        makePage("laboratory", "Laboratory", "Laboratory", "laboratory", "operations", "Operations", "Phase 4",
                 "Manage diagnostic test requests, sample statuses, lab results, and report delivery.",
                 { "Test categories and standardized diagnostic test catalog",
                   "Doctor-linked test requests and sample collection status",
                   "Structured result entry with reference ranges",
                   "Completed report management linked to patient records and billing" }),

        makePage("pharmacy", "Pharmacy", "Pharmacy", "pharmacy", "operations", "Operations", "Phase 4",
                 "Track medicine inventory, expiry alerts, low-stock thresholds, and prescription dispensing.",
                 { "Medicine catalog, categories, batch numbers, and stock levels",
                   "Automated expiry date tracking and low-stock notifications",
                   "Prescription-linked medicine dispensing workflow",
                   "Stock movement audit trail (medicine_transactions)" }),

        makePage("beds", "Beds & Wards", "Beds & Wards", "beds", "operations", "Operations", "Phase 4",
                 "Monitor real-time bed availability across wards, reservations, and maintenance states.",
                 { "Visual ward grid showing Available, Occupied, Reserved, and Maintenance beds",
                   "Ward capacity summaries (ICU, General, Private, Emergency)",
                   "Allocate and release beds with referential integrity",
                   "Prevent duplicate occupancy across concurrent admissions" }),

        makePage("billing", "Billing & Accounts", "Billing", "billing", "admin", "Admin", "Phase 5",
                 "Generate itemized hospital invoices across consultation, lab, pharmacy, and room charges.",
                 { "Automatic line-item aggregation from linked departments",
                   "Consultation, lab, pharmacy, room, and service charges",
                   "Payment tracking (Pending, Partial, Paid, Refunded)",
                   "Invoice preview and printable summary export" }),

        makePage("staff", "Staff Management", "Staff", "staff", "admin", "Admin", "Phase 5",
                 "Manage non-doctor employees, designations, shifts, availability, and attendance.",
                 { "Employee registration across nursing, lab, pharmacy, and admin teams",
                   "Department assignment and contact directory",
                   "Shift availability and duty roster tracking",
                   "Daily attendance records and status summaries" }),

        makePage("reports", "Reports & Analytics", "Reports", "reports", "admin", "Admin", "Phase 5",
                 "Analyze daily/monthly patient volume, revenue trends, occupancy, and department KPIs.",
                 { "Daily and monthly patient registration and visit trends",
                   "Revenue breakdown by department and payment status",
                   "Bed occupancy and turnaround utilization reports",
                   "Pharmacy inventory, low-stock, and expiry summaries" })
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
