#include "PatientService.h"

#include "../api/SupabaseClient.h"

#include <QDate>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointer>
#include <QUrlQuery>

PatientService::PatientService(SupabaseClient *supabase, QObject *parent)
    : QObject(parent), m_supabase(supabase)
{
}

// Matches the existing RLS SELECT policies on public.patients.
bool PatientService::roleCanRead() const
{
    return m_role == QLatin1String("Admin") || m_role == QLatin1String("Receptionist")
        || m_role == QLatin1String("Doctor") || m_role == QLatin1String("Nurse")
        || m_role == QLatin1String("Lab Technician") || m_role == QLatin1String("Pharmacist")
        || m_role == QLatin1String("Accountant");
}

void PatientService::resetResults()
{
    ++m_generation;
    m_patients.clear();
    m_errorMessage.clear();
    m_totalCount = 0;
}

void PatientService::setSession(const QString &role, bool isRealAuth)
{
    if (role == m_role && isRealAuth == m_isRealAuth) {
        return;
    }
    m_role = role;
    m_isRealAuth = isRealAuth;
    m_searchText.clear();
    m_gender.clear();
    m_sortColumn = QStringLiteral("full_name");
    m_sortAscending = true;
    m_page = 0;
    resetResults();
    m_state = QStringLiteral("noAccess");
    emit changed();
}

void PatientService::search(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed == m_searchText) {
        return;
    }
    m_searchText = trimmed;
    m_page = 0;
    refresh();
}

void PatientService::sortBy(const QString &column)
{
    // Only known columns may reach the query.
    if (column != QLatin1String("full_name") && column != QLatin1String("patient_code")
        && column != QLatin1String("created_at")) {
        return;
    }
    m_sortAscending = (column == m_sortColumn) ? !m_sortAscending : true;
    m_sortColumn = column;
    m_page = 0;
    refresh();
}

void PatientService::filterGender(const QString &gender)
{
    if (gender == m_gender) {
        return;
    }
    m_gender = gender;
    m_page = 0;
    refresh();
}

void PatientService::nextPage()
{
    if (m_page + 1 < pageCount()) {
        ++m_page;
        refresh();
    }
}

void PatientService::previousPage()
{
    if (m_page > 0) {
        --m_page;
        refresh();
    }
}

void PatientService::refresh()
{
    ++m_generation;
    m_errorMessage.clear();

    if (!m_isRealAuth || !roleCanRead() || !m_supabase) {
        resetResults();
        // Preview mode never queries the database.
        m_state = (!m_isRealAuth && roleCanRead()) ? QStringLiteral("preview")
                                                   : QStringLiteral("noAccess");
        emit changed();
        return;
    }

    m_state = QStringLiteral("loading");
    emit changed();

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("select"),
                       QStringLiteral("id,patient_code,full_name,date_of_birth,gender,phone,created_at"));
    // "id" is a tie-breaker so rows do not jump between pages.
    query.addQueryItem(QStringLiteral("order"),
                       m_sortColumn + (m_sortAscending ? QStringLiteral(".asc") : QStringLiteral(".desc"))
                           + QStringLiteral(",id.asc"));
    query.addQueryItem(QStringLiteral("limit"), QString::number(PageSize));
    query.addQueryItem(QStringLiteral("offset"), QString::number(m_page * PageSize));

    if (!m_gender.isEmpty()) {
        query.addQueryItem(QStringLiteral("gender"), QStringLiteral("eq.") + m_gender);
    }

    if (!m_searchText.isEmpty()) {
        // Quote the term so commas and brackets are treated as ordinary text.
        QString term = m_searchText;
        term.remove(QLatin1Char('*'));
        term.remove(QLatin1Char('%'));
        term.replace(QLatin1String("\\"), QLatin1String("\\\\"));
        term.replace(QLatin1String("\""), QLatin1String("\\\""));
        // QUrlQuery leaves "+" as is and the server would read it as a space.
        term.replace(QLatin1String("+"), QLatin1String("%2B"));
        const QString pattern = QStringLiteral("\"*") + term + QStringLiteral("*\"");
        query.addQueryItem(QStringLiteral("or"),
                           QStringLiteral("(full_name.ilike.") + pattern
                               + QStringLiteral(",patient_code.ilike.") + pattern
                               + QStringLiteral(",phone.ilike.") + pattern + QStringLiteral(")"));
    }

    const int generation = m_generation;
    QPointer<PatientService> self(this);
    m_supabase->get(QStringLiteral("patients"), query, [self, generation](const SupabaseResponse &resp) {
        if (!self || generation != self->m_generation) {
            return;
        }

        // The requested page no longer exists (rows were removed): go back to page 1.
        if (resp.httpStatus == 416 && self->m_page > 0) {
            self->m_page = 0;
            self->refresh();
            return;
        }

        if (!resp.ok || !resp.isArray()) {
            self->m_patients.clear();
            self->m_totalCount = 0;
            self->m_errorMessage = resp.error.hasError() ? resp.error.summary()
                                                         : QStringLiteral("Unexpected server response.");
            self->m_state = QStringLiteral("error");
            emit self->changed();
            return;
        }

        QVariantList rows;
        const QDate today = QDate::currentDate();
        const QJsonArray array = resp.asArray();
        for (const QJsonValue &value : array) {
            const QJsonObject obj = value.toObject();

            QString age;
            const QDate dob = QDate::fromString(obj.value(QStringLiteral("date_of_birth")).toString(), Qt::ISODate);
            if (dob.isValid() && dob <= today) {
                int years = today.year() - dob.year();
                if (today.month() < dob.month() || (today.month() == dob.month() && today.day() < dob.day())) {
                    --years;
                }
                age = years < 1 ? QStringLiteral("Under 1 yr") : QStringLiteral("%1 yrs").arg(years);
            }

            const QDateTime created = QDateTime::fromString(
                obj.value(QStringLiteral("created_at")).toString().left(19), Qt::ISODate);
            QDateTime createdUtc = created;
            createdUtc.setTimeSpec(Qt::UTC); // Supabase returns timestamps in UTC

            QVariantMap row;
            row.insert(QStringLiteral("id"), obj.value(QStringLiteral("id")).toString());
            row.insert(QStringLiteral("code"), obj.value(QStringLiteral("patient_code")).toString());
            row.insert(QStringLiteral("name"), obj.value(QStringLiteral("full_name")).toString());
            row.insert(QStringLiteral("phone"), obj.value(QStringLiteral("phone")).toString());
            row.insert(QStringLiteral("gender"), obj.value(QStringLiteral("gender")).toString());
            row.insert(QStringLiteral("age"), age);
            row.insert(QStringLiteral("registered"),
                       createdUtc.isValid() ? createdUtc.toLocalTime().toString(QStringLiteral("dd MMM yyyy"))
                                            : QString());
            rows.append(row);
        }

        const int total = resp.totalCount();
        self->m_totalCount = total >= 0 ? total : rows.size();
        self->m_patients = rows;
        self->m_state = rows.isEmpty() ? QStringLiteral("empty") : QStringLiteral("ready");
        emit self->changed();
    }, { { QStringLiteral("Prefer"), QStringLiteral("count=exact") } });
}
