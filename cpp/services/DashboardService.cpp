#include "DashboardService.h"
#include "../api/SupabaseClient.h"

#include <QDate>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointer>
#include <QSet>
#include <QTime>

DashboardService::DashboardService(SupabaseClient *supabase, QObject *parent)
    : QObject(parent)
    , m_supabase(supabase)
{
    clear();
}

void DashboardService::clear()
{
    ++m_generation;
    m_pendingRequests = 0;
    m_role.clear();
    m_userId.clear();
    m_resolvedDoctorId.clear();
    m_isRealAuth = false;
    m_errorCount = 0;
    m_globalError.clear();
    m_lastUpdatedText.clear();
    m_diagnostics.clear();
    m_roleDashboardTitle = QStringLiteral("Hospital Overview");
    m_statusSummary = QStringLiteral("Sign in to load live role-based hospital metrics.");
    m_kpiCards.clear();
    m_cardIndexById.clear();
    emit loadingChanged();
    emit dashboardChanged();
}

void DashboardService::setSessionContext(const QString &role, const QString &userId, bool isRealAuth)
{
    const bool userChanged = (m_userId != userId || m_role != role || m_isRealAuth != isRealAuth);
    m_role = role;
    m_userId = userId;
    m_isRealAuth = isRealAuth;
    if (userChanged) {
        m_resolvedDoctorId.clear();
    }

    if (!m_isRealAuth) {
        ++m_generation;
        m_pendingRequests = 0;
        m_errorCount = 0;
        m_globalError.clear();
        m_diagnostics.clear();
        m_lastUpdatedText.clear();
        buildCardsForRole(m_role, false, true);
        m_statusSummary = QStringLiteral("Preview mode — showing role layout only (no live database queries).");
        emit loadingChanged();
        emit dashboardChanged();
        return;
    }

    refresh();
}

QVariantMap DashboardService::makeCardMap(const CardSpec &spec,
                                          const QString &valueText,
                                          const QString &caption,
                                          const QString &badgeText,
                                          const QString &badgeVariant) const
{
    QVariantMap m;
    m.insert(QStringLiteral("id"), spec.id);
    m.insert(QStringLiteral("label"), spec.label);
    m.insert(QStringLiteral("valueText"), valueText);
    m.insert(QStringLiteral("caption"), caption);
    m.insert(QStringLiteral("iconName"), spec.iconName);
    m.insert(QStringLiteral("accentColor"), spec.accentColor);
    m.insert(QStringLiteral("targetPage"), spec.targetPage);
    m.insert(QStringLiteral("badgeText"), badgeText);
    m.insert(QStringLiteral("badgeVariant"), badgeVariant);
    m.insert(QStringLiteral("clickable"), !spec.targetPage.isEmpty());
    return m;
}

void DashboardService::buildCardsForRole(const QString &role, bool loadingState, bool previewMode)
{
    QList<CardSpec> specs;

    if (role == QLatin1String("Admin")) {
        m_roleDashboardTitle = QStringLiteral("Administrator Live Overview");
        specs = {
            { "total_patients", "Total Registered Patients", "Table: patients", "patients", "#0D9488", "patients" },
            { "total_doctors", "Total Doctors", "Table: doctors", "doctors", "#0284C7", "doctors" },
            { "appointments_today", "Appointments Today", "Table: appointments", "appointments", "#0F766E", "appointments" },
            { "current_admissions", "Currently Admitted Patients", "Table: admissions", "ipd", "#2563EB", "ipd" },
            { "available_beds", "Available Beds", "Table: beds (available)", "beds", "#10B981", "beds" },
            { "occupied_beds", "Occupied Beds", "Table: beds (occupied)", "emergency", "#EF4444", "beds" },
            { "pending_lab_orders", "Pending Lab Orders", "Table: lab_orders (requested)", "laboratory", "#0891B2", "laboratory" },
            { "total_revenue", "Total Revenue", "Completed payments sum", "billing", "#0D9488", "billing" }
        };
    } else if (role == QLatin1String("Doctor")) {
        m_roleDashboardTitle = QStringLiteral("Doctor Clinical Overview");
        specs = {
            { "doc_appointments_today", "Assigned Appointments Today", "Your schedule for today", "appointments", "#0D9488", "appointments" },
            { "doc_assigned_patients", "Total Assigned Patients", "Unique patients in appointments", "patients", "#0284C7", "patients" },
            { "doc_pending_labs", "Pending Lab Requests", "Your pending lab_orders", "laboratory", "#0891B2", "laboratory" },
            { "doc_medical_records", "Recent Medical Records", "Records linked to you", "opd", "#0F766E", "opd" }
        };
    } else if (role == QLatin1String("Receptionist")) {
        m_roleDashboardTitle = QStringLiteral("Front Desk Overview");
        specs = {
            { "total_patients", "Total Registered Patients", "Table: patients", "patients", "#0D9488", "patients" },
            { "appointments_today", "Today's Appointments", "Table: appointments", "appointments", "#0284C7", "appointments" },
            { "registrations_today", "Today's New Registrations", "Created today (patients)", "patients", "#10B981", "patients" },
            { "available_beds", "Available Beds", "Table: beds (available)", "beds", "#0F766E", "beds" }
        };
    } else if (role == QLatin1String("Nurse")) {
        m_roleDashboardTitle = QStringLiteral("Nursing Station Overview");
        specs = {
            { "current_admissions", "Current Admissions", "Table: admissions (admitted)", "ipd", "#2563EB", "ipd" },
            { "occupied_beds", "Occupied Beds", "Table: beds (occupied)", "beds", "#EF4444", "beds" },
            { "open_emergencies", "Open Emergency Cases", "Table: emergency_cases", "emergency", "#F59E0B", "emergency" }
        };
    } else if (role == QLatin1String("Lab Technician")) {
        m_roleDashboardTitle = QStringLiteral("Laboratory Queue Overview");
        specs = {
            { "lab_pending", "Pending Lab Orders", "Status: requested", "laboratory", "#F59E0B", "laboratory" },
            { "lab_processing", "Processing Lab Orders", "Status: processing", "laboratory", "#0284C7", "laboratory" },
            { "lab_completed", "Completed Lab Orders", "Status: completed", "laboratory", "#10B981", "laboratory" }
        };
    } else if (role == QLatin1String("Accountant")) {
        m_roleDashboardTitle = QStringLiteral("Billing & Accounts Overview");
        specs = {
            { "total_invoices", "Total Invoices", "Table: invoices", "billing", "#0F766E", "billing" },
            { "pending_invoices", "Pending Invoices", "Status: pending", "billing", "#F59E0B", "billing" },
            { "completed_payments", "Completed Payments", "Status: completed", "billing", "#10B981", "billing" },
            { "total_revenue", "Revenue Summary", "Completed payments sum", "reports", "#0D9488", "reports" }
        };
    } else if (role == QLatin1String("Pharmacist")) {
        m_roleDashboardTitle = QStringLiteral("Pharmacy Overview");
        specs = {
            { "rx_available", "Prescriptions Available", "Table: prescriptions", "pharmacy", "#0D9488", "pharmacy" }
        };
    } else {
        m_roleDashboardTitle = QStringLiteral("Hospital Overview");
    }

    m_kpiCards.clear();
    m_cardIndexById.clear();

    const QString initialVal = loadingState ? QStringLiteral("...") : QStringLiteral("--");
    const QString initialBadge = previewMode
        ? QStringLiteral("Preview Only")
        : (loadingState ? QStringLiteral("Loading") : QStringLiteral("Idle"));
    const QString initialVariant = previewMode ? QStringLiteral("warning") : QStringLiteral("info");

    for (int i = 0; i < specs.size(); ++i) {
        const CardSpec &s = specs.at(i);
        const QString cap = previewMode
            ? QStringLiteral("Sign in with Supabase Auth to load live data")
            : s.caption;
        m_kpiCards.append(makeCardMap(s, initialVal, cap, initialBadge, initialVariant));
        m_cardIndexById.insert(s.id, i);
    }
}

void DashboardService::updateCard(const QString &cardId,
                                  const QString &valueText,
                                  const QString &caption,
                                  const QString &badgeText,
                                  const QString &badgeVariant,
                                  const QString &diagnosticNote)
{
    if (!m_cardIndexById.contains(cardId)) {
        return;
    }

    const int idx = m_cardIndexById.value(cardId);
    QVariantMap card = m_kpiCards.at(idx).toMap();
    card.insert(QStringLiteral("valueText"), valueText);
    card.insert(QStringLiteral("caption"), caption);
    card.insert(QStringLiteral("badgeText"), badgeText);
    card.insert(QStringLiteral("badgeVariant"), badgeVariant);
    m_kpiCards[idx] = card;

    if (!diagnosticNote.isEmpty()) {
        ++m_errorCount;
        m_diagnostics.append(diagnosticNote);
    }

    emit dashboardChanged();
}

void DashboardService::applyErrorToCard(const QString &cardId,
                                        const QString &tableName,
                                        const SupabaseResponse &resp)
{
    QString badge = QStringLiteral("Error");
    QString variant = QStringLiteral("danger");
    QString reason;

    if (resp.error.kind == SupabaseErrorKind::Unauthorized ||
        resp.error.kind == SupabaseErrorKind::Forbidden) {
        badge = QStringLiteral("RLS Blocked");
        variant = QStringLiteral("warning");
        reason = QStringLiteral("%1: blocked by RLS/permissions (HTTP %2).")
                     .arg(tableName).arg(resp.httpStatus);
    } else if (resp.error.kind == SupabaseErrorKind::Timeout ||
               resp.error.kind == SupabaseErrorKind::NetworkError) {
        badge = QStringLiteral("Network Err");
        reason = QStringLiteral("%1: %2").arg(tableName, resp.error.kindLabel());
    } else if (resp.httpStatus == 400 || resp.httpStatus == 404) {
        badge = QStringLiteral("Schema Check");
        variant = QStringLiteral("warning");
        const QString codePart = resp.error.code.isEmpty()
            ? QStringLiteral("HTTP %1").arg(resp.httpStatus)
            : resp.error.code;
        reason = QStringLiteral("%1 (%2): %3").arg(tableName, codePart, resp.error.message);
    } else {
        reason = QStringLiteral("%1: %2").arg(tableName, resp.error.summary());
    }

    updateCard(cardId, QStringLiteral("--"), reason, badge, variant, reason);
}

void DashboardService::beginRequest(int generation)
{
    if (generation != m_generation) {
        return;
    }
    const bool wasLoading = isLoading();
    ++m_pendingRequests;
    if (!wasLoading) {
        emit loadingChanged();
    }
}

void DashboardService::endRequest(int generation)
{
    if (generation != m_generation) {
        return;
    }
    if (m_pendingRequests > 0) {
        --m_pendingRequests;
        if (m_pendingRequests == 0) {
            emit loadingChanged();
            finishRefreshIfDone(generation);
        }
    }
}

void DashboardService::finishRefreshIfDone(int generation)
{
    if (generation != m_generation || m_pendingRequests > 0) {
        return;
    }

    m_lastUpdatedText = QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss AP"));
    if (m_errorCount == 0 && m_globalError.isEmpty()) {
        m_statusSummary = QStringLiteral("All %1 metrics synced live from Supabase.")
                              .arg(m_kpiCards.size());
    } else {
        m_statusSummary = QStringLiteral("Completed with %1 warning(s)/error(s). Inspect details below.")
                              .arg(m_errorCount);
    }
    emit dashboardChanged();
}

QUrlQuery DashboardService::todayDateQuery(const QString &columnName)
{
    QUrlQuery q;
    const QString today = QDate::currentDate().toString(Qt::ISODate);
    q.addQueryItem(columnName, QStringLiteral("eq.") + today);
    return q;
}

QUrlQuery DashboardService::todayTimestampRangeQuery(const QString &columnName)
{
    QUrlQuery q;
    const QDate today = QDate::currentDate();
    const QString startIso = QDateTime(today, QTime(0, 0, 0)).toUTC().toString(Qt::ISODate);
    const QString endIso = QDateTime(today.addDays(1), QTime(0, 0, 0)).toUTC().toString(Qt::ISODate);
    q.addQueryItem(columnName, QStringLiteral("gte.") + startIso);
    q.addQueryItem(columnName, QStringLiteral("lt.") + endIso);
    return q;
}

void DashboardService::refresh()
{
    if (!m_isRealAuth || !m_supabase) {
        m_errorCount = 0;
        m_globalError.clear();
        m_diagnostics.clear();
        buildCardsForRole(m_role, false, true);
        m_statusSummary = QStringLiteral("Sign in with Supabase Auth to load live database statistics.");
        emit dashboardChanged();
        return;
    }

    const int gen = ++m_generation;
    m_pendingRequests = 0;
    m_errorCount = 0;
    m_globalError.clear();
    m_diagnostics.clear();
    buildCardsForRole(m_role, true, false);
    m_statusSummary = QStringLiteral("Fetching live statistics from Supabase...");
    emit dashboardChanged();

    if (m_role == QLatin1String("Admin")) {
        loadAdminDashboard(gen);
    } else if (m_role == QLatin1String("Doctor")) {
        if (!m_resolvedDoctorId.isEmpty()) {
            loadDoctorDashboard(gen, m_resolvedDoctorId);
        } else {
            resolveDoctorAndFetch(gen, 0);
        }
    } else if (m_role == QLatin1String("Receptionist")) {
        loadReceptionistDashboard(gen);
    } else if (m_role == QLatin1String("Nurse")) {
        loadNurseDashboard(gen);
    } else if (m_role == QLatin1String("Lab Technician")) {
        loadLabTechDashboard(gen);
    } else if (m_role == QLatin1String("Accountant")) {
        loadAccountantDashboard(gen);
    } else if (m_role == QLatin1String("Pharmacist")) {
        loadPharmacistDashboard(gen);
    } else {
        m_globalError = QStringLiteral("No dashboard configured for role '%1'.").arg(m_role);
        finishRefreshIfDone(gen);
    }
}

void DashboardService::fetchExactCount(int generation,
                                       const QString &cardId,
                                       const QString &table,
                                       const QUrlQuery &filters,
                                       const QString &successCaption)
{
    QUrlQuery query = filters;
    query.addQueryItem(QStringLiteral("select"), QStringLiteral("id"));
    query.addQueryItem(QStringLiteral("limit"), QStringLiteral("1"));

    const QMap<QString, QString> headers = {
        { QStringLiteral("Prefer"), QStringLiteral("count=exact") }
    };

    beginRequest(generation);
    QPointer<DashboardService> self(this);
    m_supabase->get(table, query, [self, generation, cardId, table, successCaption](const SupabaseResponse &resp) {
        if (!self || generation != self->m_generation) {
            return;
        }

        if (resp.ok) {
            int count = resp.totalCount();
            if (count < 0) {
                count = resp.isArray() ? resp.asArray().size() : 0;
            }
            const QString badge = (count == 0) ? QStringLiteral("Empty") : QStringLiteral("Live");
            const QString variant = (count == 0) ? QStringLiteral("neutral") : QStringLiteral("success");
            self->updateCard(cardId, QString::number(count), successCaption, badge, variant);
        } else {
            self->applyErrorToCard(cardId, table, resp);
        }

        self->endRequest(generation);
    }, headers);
}

void DashboardService::fetchRevenueSum(int generation,
                                       const QString &cardId,
                                       const QString &table,
                                       const QUrlQuery &filters,
                                       const QString &successCaption)
{
    QUrlQuery query = filters;
    query.addQueryItem(QStringLiteral("select"), QStringLiteral("amount"));

    beginRequest(generation);
    QPointer<DashboardService> self(this);
    m_supabase->get(table, query, [self, generation, cardId, table, successCaption](const SupabaseResponse &resp) {
        if (!self || generation != self->m_generation) {
            return;
        }

        if (resp.ok && resp.isArray()) {
            double total = 0.0;
            const QJsonArray rows = resp.asArray();
            for (const QJsonValue &val : rows) {
                const QJsonObject obj = val.toObject();
                const QJsonValue amt = obj.value(QStringLiteral("amount"));
                if (amt.isDouble()) {
                    total += amt.toDouble();
                } else if (amt.isString()) {
                    total += amt.toString().toDouble();
                }
            }

            const QString formatted = QString::number(total, 'f', 2);
            const QString cap = QStringLiteral("%1 (%2 payment(s))").arg(successCaption).arg(rows.size());
            const QString badge = rows.isEmpty() ? QStringLiteral("Empty") : QStringLiteral("Live");
            const QString variant = rows.isEmpty() ? QStringLiteral("neutral") : QStringLiteral("success");
            self->updateCard(cardId, formatted, cap, badge, variant);
        } else {
            self->applyErrorToCard(cardId, table, resp);
        }

        self->endRequest(generation);
    });
}

void DashboardService::fetchUniquePatientCountForDoctor(int generation,
                                                        const QString &cardId,
                                                        const QString &doctorId)
{
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("select"), QStringLiteral("patient_id"));
    query.addQueryItem(QStringLiteral("doctor_id"), QStringLiteral("eq.") + doctorId);

    beginRequest(generation);
    QPointer<DashboardService> self(this);
    m_supabase->get(QStringLiteral("appointments"), query,
                    [self, generation, cardId](const SupabaseResponse &resp) {
        if (!self || generation != self->m_generation) {
            return;
        }

        if (resp.ok && resp.isArray()) {
            QSet<QString> uniqueIds;
            for (const QJsonValue &val : resp.asArray()) {
                const QString pid = val.toObject().value(QStringLiteral("patient_id")).toString();
                if (!pid.isEmpty()) {
                    uniqueIds.insert(pid);
                }
            }
            const int count = uniqueIds.size();
            const QString badge = (count == 0) ? QStringLiteral("Empty") : QStringLiteral("Live");
            const QString variant = (count == 0) ? QStringLiteral("neutral") : QStringLiteral("success");
            self->updateCard(cardId,
                             QString::number(count),
                             QStringLiteral("Unique patients assigned via appointments"),
                             badge,
                             variant);
        } else {
            self->applyErrorToCard(cardId, QStringLiteral("appointments"), resp);
        }

        self->endRequest(generation);
    });
}

void DashboardService::resolveDoctorAndFetch(int generation, int attemptIndex)
{
    // Try standard linking columns in order without inventing hidden schemas
    static const QStringList linkColumns = {
        QStringLiteral("profile_id"),
        QStringLiteral("user_id"),
        QStringLiteral("id")
    };

    if (attemptIndex >= linkColumns.size()) {
        const QString msg = QStringLiteral(
            "No matching row found in `doctors` for this account (checked profile_id, user_id, id)."
        );
        m_globalError = msg;
        for (const QString &cid : { QStringLiteral("doc_appointments_today"),
                                    QStringLiteral("doc_assigned_patients"),
                                    QStringLiteral("doc_pending_labs"),
                                    QStringLiteral("doc_medical_records") }) {
            updateCard(cid, QStringLiteral("--"), msg, QStringLiteral("Unlinked"), QStringLiteral("warning"));
        }
        ++m_errorCount;
        m_diagnostics.append(msg);
        finishRefreshIfDone(generation);
        return;
    }

    const QString col = linkColumns.at(attemptIndex);
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("select"), QStringLiteral("id"));
    query.addQueryItem(col, QStringLiteral("eq.") + m_userId);
    query.addQueryItem(QStringLiteral("limit"), QStringLiteral("1"));

    beginRequest(generation);
    QPointer<DashboardService> self(this);
    m_supabase->get(QStringLiteral("doctors"), query,
                    [self, generation, attemptIndex, col](const SupabaseResponse &resp) {
        if (!self || generation != self->m_generation) {
            return;
        }

        if (resp.ok && resp.isArray() && !resp.asArray().isEmpty()) {
            const QString docId = resp.asArray().first().toObject().value(QStringLiteral("id")).toString();
            if (!docId.isEmpty()) {
                self->m_resolvedDoctorId = docId;
                self->loadDoctorDashboard(generation, docId);
                self->endRequest(generation);
                return;
            }
        }

        // If column doesn't exist (400 / 42703) or returned empty, try next standard link column
        if (resp.error.kind == SupabaseErrorKind::Unauthorized ||
            resp.error.kind == SupabaseErrorKind::Forbidden ||
            resp.error.kind == SupabaseErrorKind::NetworkError ||
            resp.error.kind == SupabaseErrorKind::Timeout) {
            self->m_globalError = QStringLiteral("Could not query `doctors`: %1").arg(resp.error.summary());
            for (const QString &cid : { QStringLiteral("doc_appointments_today"),
                                        QStringLiteral("doc_assigned_patients"),
                                        QStringLiteral("doc_pending_labs"),
                                        QStringLiteral("doc_medical_records") }) {
                self->applyErrorToCard(cid, QStringLiteral("doctors"), resp);
            }
            self->endRequest(generation);
            return;
        }

        // Note: fall through to next link column check
        Q_UNUSED(col);
        self->resolveDoctorAndFetch(generation, attemptIndex + 1);
        self->endRequest(generation);
    });
}

void DashboardService::loadAdminDashboard(int generation)
{
    fetchExactCount(generation, QStringLiteral("total_patients"),
                    QStringLiteral("patients"), QUrlQuery(),
                    QStringLiteral("Live count from patients"));

    fetchExactCount(generation, QStringLiteral("total_doctors"),
                    QStringLiteral("doctors"), QUrlQuery(),
                    QStringLiteral("Live count from doctors"));

    fetchExactCount(generation, QStringLiteral("appointments_today"),
                    QStringLiteral("appointments"), todayTimestampRangeQuery(QStringLiteral("appointment_date")),
                    QStringLiteral("Scheduled for %1").arg(QDate::currentDate().toString(Qt::ISODate)));

    QUrlQuery admittedFilter;
    admittedFilter.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.admitted"));
    fetchExactCount(generation, QStringLiteral("current_admissions"),
                    QStringLiteral("admissions"), admittedFilter,
                    QStringLiteral("Active admissions (status=admitted)"));

    QUrlQuery availBedFilter;
    availBedFilter.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.available"));
    fetchExactCount(generation, QStringLiteral("available_beds"),
                    QStringLiteral("beds"), availBedFilter,
                    QStringLiteral("Ready beds (status=available)"));

    QUrlQuery occBedFilter;
    occBedFilter.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.occupied"));
    fetchExactCount(generation, QStringLiteral("occupied_beds"),
                    QStringLiteral("beds"), occBedFilter,
                    QStringLiteral("Occupied beds (status=occupied)"));

    QUrlQuery pendingLabFilter;
    pendingLabFilter.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.requested"));
    fetchExactCount(generation, QStringLiteral("pending_lab_orders"),
                    QStringLiteral("lab_orders"), pendingLabFilter,
                    QStringLiteral("Pending orders in lab_orders"));

    QUrlQuery revenueFilter;
    revenueFilter.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.completed"));
    fetchRevenueSum(generation, QStringLiteral("total_revenue"),
                    QStringLiteral("payments"), revenueFilter,
                    QStringLiteral("Completed payments total"));
}

void DashboardService::loadDoctorDashboard(int generation, const QString &doctorId)
{
    QUrlQuery apptToday = todayTimestampRangeQuery(QStringLiteral("appointment_date"));
    apptToday.addQueryItem(QStringLiteral("doctor_id"), QStringLiteral("eq.") + doctorId);
    fetchExactCount(generation, QStringLiteral("doc_appointments_today"),
                    QStringLiteral("appointments"), apptToday,
                    QStringLiteral("Assigned to you for today"));

    fetchUniquePatientCountForDoctor(generation, QStringLiteral("doc_assigned_patients"), doctorId);

    QUrlQuery pendingLabs;
    pendingLabs.addQueryItem(QStringLiteral("doctor_id"), QStringLiteral("eq.") + doctorId);
    pendingLabs.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.requested"));
    fetchExactCount(generation, QStringLiteral("doc_pending_labs"),
                    QStringLiteral("lab_orders"), pendingLabs,
                    QStringLiteral("Your pending lab orders"));

    QUrlQuery docRecords;
    docRecords.addQueryItem(QStringLiteral("doctor_id"), QStringLiteral("eq.") + doctorId);
    fetchExactCount(generation, QStringLiteral("doc_medical_records"),
                    QStringLiteral("medical_records"), docRecords,
                    QStringLiteral("Medical records linked to you"));
}

void DashboardService::loadReceptionistDashboard(int generation)
{
    fetchExactCount(generation, QStringLiteral("total_patients"),
                    QStringLiteral("patients"), QUrlQuery(),
                    QStringLiteral("Live count from patients"));

    fetchExactCount(generation, QStringLiteral("appointments_today"),
                    QStringLiteral("appointments"), todayTimestampRangeQuery(QStringLiteral("appointment_date")),
                    QStringLiteral("Scheduled for %1").arg(QDate::currentDate().toString(Qt::ISODate)));

    fetchExactCount(generation, QStringLiteral("registrations_today"),
                    QStringLiteral("patients"), todayTimestampRangeQuery(QStringLiteral("created_at")),
                    QStringLiteral("New patients created today"));

    QUrlQuery availBedFilter;
    availBedFilter.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.available"));
    fetchExactCount(generation, QStringLiteral("available_beds"),
                    QStringLiteral("beds"), availBedFilter,
                    QStringLiteral("Ready beds (status=available)"));
}

void DashboardService::loadNurseDashboard(int generation)
{
    QUrlQuery admittedFilter;
    admittedFilter.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.admitted"));
    fetchExactCount(generation, QStringLiteral("current_admissions"),
                    QStringLiteral("admissions"), admittedFilter,
                    QStringLiteral("Active admissions (status=admitted)"));

    QUrlQuery occBedFilter;
    occBedFilter.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.occupied"));
    fetchExactCount(generation, QStringLiteral("occupied_beds"),
                    QStringLiteral("beds"), occBedFilter,
                    QStringLiteral("Occupied beds (status=occupied)"));

    QUrlQuery openEmergFilter;
    openEmergFilter.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.open"));
    fetchExactCount(generation, QStringLiteral("open_emergencies"),
                    QStringLiteral("emergency_cases"), openEmergFilter,
                    QStringLiteral("Open cases in emergency_cases"));
}

void DashboardService::loadLabTechDashboard(int generation)
{
    QUrlQuery pending;
    pending.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.requested"));
    fetchExactCount(generation, QStringLiteral("lab_pending"),
                    QStringLiteral("lab_orders"), pending,
                    QStringLiteral("Orders awaiting processing"));

    QUrlQuery processing;
    processing.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.processing"));
    fetchExactCount(generation, QStringLiteral("lab_processing"),
                    QStringLiteral("lab_orders"), processing,
                    QStringLiteral("Orders currently processing"));

    QUrlQuery completed;
    completed.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.completed"));
    fetchExactCount(generation, QStringLiteral("lab_completed"),
                    QStringLiteral("lab_orders"), completed,
                    QStringLiteral("Completed diagnostic orders"));
}

void DashboardService::loadAccountantDashboard(int generation)
{
    fetchExactCount(generation, QStringLiteral("total_invoices"),
                    QStringLiteral("invoices"), QUrlQuery(),
                    QStringLiteral("Live count from invoices"));

    QUrlQuery pendingInv;
    pendingInv.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.pending"));
    fetchExactCount(generation, QStringLiteral("pending_invoices"),
                    QStringLiteral("invoices"), pendingInv,
                    QStringLiteral("Invoices awaiting payment"));

    QUrlQuery completedPay;
    completedPay.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.completed"));
    fetchExactCount(generation, QStringLiteral("completed_payments"),
                    QStringLiteral("payments"), completedPay,
                    QStringLiteral("Completed payment records"));

    QUrlQuery revenueFilter;
    revenueFilter.addQueryItem(QStringLiteral("status"), QStringLiteral("eq.completed"));
    fetchRevenueSum(generation, QStringLiteral("total_revenue"),
                    QStringLiteral("payments"), revenueFilter,
                    QStringLiteral("Completed payments total"));
}

void DashboardService::loadPharmacistDashboard(int generation)
{
    fetchExactCount(generation, QStringLiteral("rx_available"),
                    QStringLiteral("prescriptions"), QUrlQuery(),
                    QStringLiteral("Records accessible under RLS in prescriptions"));
}
