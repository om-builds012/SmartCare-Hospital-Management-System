#include "PatientRecordService.h"

#include "../api/SupabaseClient.h"

#include <QDate>
#include <QDateTime>
#include <QJsonArray>
#include <QPointer>
#include <QRegularExpression>
#include <QUrlQuery>

static const QMap<QString, QString> kReturnRows = { { "Prefer", "return=representation" } };

void PatientRecordService::setSession(const QString &role, bool isRealAuth)
{
    if (role == m_role && isRealAuth == m_isRealAuth)
        return;
    m_role = role;
    m_isRealAuth = isRealAuth;
    reset();
}

void PatientRecordService::reset()
{
    ++m_generation; // late replies are ignored
    m_record.clear();
    m_history.clear();
    m_error.clear();
    m_warning.clear();
    m_busy = false;
    emit changed();
}

void PatientRecordService::fail(const QString &message)
{
    m_error = message;
    m_busy = false;
    emit changed();
}

void PatientRecordService::open(const QString &patientId)
{
    reset();
    if (!m_isRealAuth)
        return;
    m_busy = true;
    emit changed();

    QUrlQuery query;
    query.addQueryItem("select", "*");
    query.addQueryItem("id", "eq." + patientId);
    const int generation = m_generation;
    QPointer<PatientRecordService> self(this);
    m_supabase->get("patients", query, [self, generation](const SupabaseResponse &resp) {
        if (!self || generation != self->m_generation)
            return;
        if (!resp.ok)
            return self->fail(resp.error.summary());
        if (resp.asArray().isEmpty())
            return self->fail("This patient is not available to your account.");
        self->m_record = resp.asArray().first().toObject().toVariantMap();
        for (auto it = self->m_record.begin(); it != self->m_record.end(); ++it)
            if (it.value().isNull() || it.value().userType() == QMetaType::Nullptr)
                it.value() = QString();
        self->m_busy = false;
        emit self->changed();

        // Only ask for history that the role has a SELECT policy for.
        const bool clinical = self->m_role == "Admin" || self->m_role == "Doctor";
        self->loadHistory("appointments", "Appointment", "appointment_date", { "status", "reason" });
        self->loadHistory("admissions", "Admission", "admission_date", { "status", "admission_reason" });
        if (clinical) {
            self->loadHistory("lab_orders", "Lab order", "ordered_at", { "status" });
            self->loadHistory("medical_records", "Medical record", "recorded_at", { "diagnosis", "treatment" });
            self->loadHistory("prescriptions", "Prescription", "prescribed_at",
                              { "instructions", "prescription_items(medicine_name,dosage,frequency,duration)" });
        }
    });
}

void PatientRecordService::loadHistory(const QString &table, const QString &label,
                                       const QString &dateColumn, const QStringList &details)
{
    QUrlQuery query;
    query.addQueryItem("select", dateColumn + "," + details.join(','));
    query.addQueryItem("patient_id", "eq." + m_record.value("id").toString());
    query.addQueryItem("order", dateColumn + ".desc");
    query.addQueryItem("limit", "20"); // newest 20 per type

    const int generation = m_generation;
    QPointer<PatientRecordService> self(this);
    m_supabase->get(table, query, [self, generation, label, dateColumn, details](const SupabaseResponse &resp) {
        if (!self || generation != self->m_generation)
            return;
        // Medicine lines need their own permission: without it, still show the prescription.
        if (resp.httpStatus == 403 && details.last().startsWith("prescription_items(")) {
            self->loadHistory("prescriptions", label, dateColumn, details.mid(0, details.size() - 1));
            return;
        }
        // A failed request must not look like "no history".
        if (!resp.ok) {
            self->m_history.append(QVariantMap{ { "type", label }, { "date", "" },
                                                { "text", "Could not load: " + resp.error.summary() } });
        }
        for (const QJsonValue &value : resp.asArray()) {
            if (!resp.ok)
                break;
            const QJsonObject row = value.toObject();
            QStringList parts;
            for (const QString &column : details)
                if (!row.value(column).toString().isEmpty())
                    parts << row.value(column).toString();
            for (const QJsonValue &item : row.value("prescription_items").toArray()) {
                QStringList medicine;
                for (const char *key : { "medicine_name", "dosage", "frequency", "duration" })
                    if (!item.toObject().value(key).toString().isEmpty())
                        medicine << item.toObject().value(key).toString();
                parts << medicine.join(' ');
            }
            self->m_history.append(QVariantMap{ { "type", label },
                                                { "date", row.value(dateColumn).toString().left(10) },
                                                { "text", parts.join(", ") } });
        }
        emit self->changed();
    });
}

void PatientRecordService::save(const QString &id, const QVariantMap &form, bool allowDuplicate)
{
    if (m_busy || !canEdit())
        return;
    m_error.clear();
    m_warning.clear();

    auto text = [&form](const char *key) { return form.value(key).toString().trimmed(); };
    auto phoneOf = [&text](const char *key) { return text(key).remove(QRegularExpression("[\\s\\-()]")); };
    static const QRegularExpression phoneRule("^\\+?\\d{7,15}$");
    static const QRegularExpression emailRule("^[^@\\s]+@[^@\\s]+\\.[^@\\s]+$");

    const QString name = text("full_name").simplified();
    const QString phone = phoneOf("phone");
    const QString emergencyPhone = phoneOf("emergency_contact_phone");
    const QString email = text("email");
    const QString dobText = text("date_of_birth");
    const QDate dob = QDate::fromString(dobText, "yyyy-MM-dd");

    if (name.size() < 2 || name.size() > 100)
        return fail("Enter the full name (2 to 100 characters).");
    if (!phoneRule.match(phone).hasMatch())
        return fail("Enter a phone number with 7 to 15 digits.");
    if (!emergencyPhone.isEmpty() && !phoneRule.match(emergencyPhone).hasMatch())
        return fail("Emergency phone must have 7 to 15 digits.");
    if (!email.isEmpty() && !emailRule.match(email).hasMatch())
        return fail("Enter a valid email address, or leave it blank.");
    if (!dobText.isEmpty() && (!dob.isValid() || dob > QDate::currentDate() || dob.year() < 1900))
        return fail("Date of birth must be a past date written as YYYY-MM-DD.");

    auto orNull = [](const QString &v) { return v.isEmpty() ? QJsonValue() : QJsonValue(v); };
    const QJsonObject body{
        { "full_name", name }, { "phone", phone },
        { "date_of_birth", orNull(dobText) }, { "email", orNull(email) },
        { "gender", orNull(text("gender")) }, { "blood_group", orNull(text("blood_group")) },
        { "address", orNull(text("address")) },
        { "emergency_contact_name", orNull(text("emergency_contact_name")) },
        { "emergency_contact_phone", orNull(emergencyPhone) } };

    m_busy = true;
    emit changed();
    if (allowDuplicate)
        return write(id, body);

    QUrlQuery query;
    query.addQueryItem("select", "patient_code,full_name");
    query.addQueryItem("phone", "eq." + QString(phone).replace("+", "%2B"));
    if (!id.isEmpty())
        query.addQueryItem("id", "neq." + id);
    query.addQueryItem("limit", "1");

    const int generation = m_generation;
    QPointer<PatientRecordService> self(this);
    m_supabase->get("patients", query, [self, generation, id, body](const SupabaseResponse &resp) {
        if (!self || generation != self->m_generation)
            return;
        if (!resp.ok)
            return self->fail(resp.error.summary());
        if (resp.asArray().isEmpty())
            return self->write(id, body);
        const QJsonObject other = resp.asArray().first().toObject();
        self->m_warning = QString("This phone number is already used by %1 (%2).")
                              .arg(other.value("full_name").toString(), other.value("patient_code").toString());
        self->m_busy = false;
        emit self->changed();
    });
}

void PatientRecordService::write(const QString &id, const QJsonObject &body)
{
    const int generation = m_generation;
    QPointer<PatientRecordService> self(this);
    auto done = [self, generation](const SupabaseResponse &resp) {
        if (!self || generation != self->m_generation)
            return;
        if (!resp.ok)
            return self->fail(resp.error.summary());
        // RLS can silently update zero rows: that is not a success.
        if (resp.asArray().isEmpty())
            return self->fail("Nothing was saved. Your account may not be allowed to do this.");
        self->m_busy = false;
        emit self->saved(resp.asArray().first().toObject().value("id").toString());
    };

    if (id.isEmpty()) {
        m_supabase->post("patients", QJsonDocument(body), done, kReturnRows);
    } else {
        QUrlQuery query;
        query.addQueryItem("id", "eq." + id);
        m_supabase->patch("patients", query, QJsonDocument(body), done, kReturnRows);
    }
}
