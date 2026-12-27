#include "ModuleService.h"
#include "ModuleSpecs.h"

#include "../api/SupabaseClient.h"

#include <QDateTime>
#include <QPointer>
#include <QRegularExpression>
#include <QSharedPointer>
#include <QUrlQuery>
#include <QUuid>

namespace {
const int kPageSize = 20;
const int kLimit = 200; // newest rows loaded per screen; search works within these

QString show(const QJsonValue &v)
{
    if (v.isBool())
        return v.toBool() ? "Yes" : "No";
    if (v.isDouble())
        return QString::number(v.toDouble(), 'f', v.toDouble() == qint64(v.toDouble()) ? 0 : 2);
    if (v.isArray()) { // child lines such as medicines or invoice items
        QStringList lines;
        for (const QJsonValue &item : v.toArray()) {
            QStringList parts;
            const QJsonObject o = item.toObject();
            for (const char *key : { "medicine_name", "lab_tests", "description", "dosage", "frequency", "duration",
                                     "quantity", "unit_price", "amount", "payment_method", "payment_reference",
                                     "status", "result", "instructions" }) {
                const QJsonValue part = o.value(key);
                const QString s = part.isObject() ? part.toObject().value("test_name").toString() : show(part);
                if (!s.isEmpty())
                    parts << (QString(key) == "quantity" ? "x" + s : s);
            }
            lines << parts.join(" ");
        }
        return lines.join("; ");
    }
    const QString s = v.toString();
    static const QRegularExpression stamp("^\\d{4}-\\d\\d-\\d\\dT");
    if (stamp.match(s).hasMatch())
        return QDateTime::fromString(s, Qt::ISODate).toLocalTime().toString("dd MMM yyyy, HH:mm");
    return s;
}

QJsonValue at(QJsonObject row, const QString &path)
{
    const QStringList keys = path.split('.');
    for (int i = 0; i + 1 < keys.size(); ++i)
        row = row.value(keys[i]).toObject();
    return row.value(keys.last());
}

// Text for a drop-down entry: every readable value except the id
QString labelOf(const QJsonObject &o)
{
    QStringList parts;
    for (auto it = o.begin(); it != o.end(); ++it) {
        if (it.key() == "id" || it.key().endsWith("_id"))
            continue;
        const QString s = it.value().isObject() ? labelOf(it.value().toObject()) : show(it.value());
        if (!s.isEmpty())
            parts << s;
    }
    return parts.join(", ");
}

QString letter(const QString &role)
{
    static const QMap<QString, QString> map = { { "Admin", "A" }, { "Receptionist", "R" }, { "Doctor", "D" },
        { "Nurse", "N" }, { "Lab Technician", "L" }, { "Pharmacist", "P" }, { "Accountant", "C" } };
    return map.value(role);
}

// The edit button's name for this row, or empty when editing makes no sense
QString editLabel(const QString &view, const QString &status)
{
    if (view == "appointments")
        return status == "scheduled" || status == "confirmed" ? "Reschedule" : QString();
    if (view == "admissions")
        return status == "admitted" ? "Transfer bed" : QString();
    return "Edit";
}
} // namespace

bool ModuleService::allowed(const QString &roles) const
{
    const QString l = letter(m_role);
    return m_isRealAuth && !l.isEmpty() && roles.contains(l);
}

void ModuleService::setSession(const QString &role, const QString &userId, bool isRealAuth)
{
    if (role == m_role && userId == m_userId && isRealAuth == m_isRealAuth)
        return;
    m_role = role;
    m_userId = userId;
    m_isRealAuth = isRealAuth;
    ++m_generation;
    ++m_formGeneration;
    m_data.clear();
    m_view.clear();
    m_doctorId.clear();
    m_formFields.clear();
    m_busy = false;
    emit changed();
    emit formChanged();

    if (isRealAuth && role == "Doctor") {
        QPointer<ModuleService> self(this);
        get("doctors", { { "select", "id" }, { "profile_id", "eq." + userId } },
            [self, userId](const QJsonArray &rows, int, const QString &) {
                if (self && self->m_userId == userId && !rows.isEmpty())
                    self->m_doctorId = rows.first().toObject().value("id").toString();
            });
    }
}

void ModuleService::get(const QString &table, const QList<QPair<QString, QString>> &params,
                        std::function<void(const QJsonArray &, int, const QString &)> done)
{
    QUrlQuery query;
    for (const auto &p : params)
        query.addQueryItem(p.first, p.second);
    QPointer<ModuleService> self(this);
    m_supabase->get(table, query, [self, done](const SupabaseResponse &resp) {
        if (self)
            done(resp.asArray(), resp.totalCount(), resp.ok ? QString() : resp.error.summary());
    }, { { "Prefer", "count=exact" } });
}

QVariantList ModuleService::tabs(const QString &pageId) const
{
    QVariantList out;
    for (const ViewSpec &spec : viewSpecs())
        if (spec.page == pageId && allowed(spec.readRoles))
            out << QVariantMap{ { "id", spec.id }, { "title", spec.title } };
    return out;
}

void ModuleService::open(const QString &viewId)
{
    if (viewId != m_view) {
        m_search.clear();
        m_status.clear();
        m_page = 0;
    }
    m_view = viewId;
    load();
}

void ModuleService::load()
{
    ++m_generation;
    m_data.clear();
    m_message.clear();
    const ViewSpec *spec = findView(m_view);
    if (!spec || !allowed(spec->readRoles)) {
        m_state = "noAccess";
        emit changed();
        return;
    }
    m_state = "loading";
    emit changed();
    if (spec->table.isEmpty())
        return loadReport(spec->id == "billsummary" || m_role != "Admin");

    QList<QPair<QString, QString>> params = { { "select", spec->select }, { "order", spec->order },
                                              { "limit", QString::number(kLimit) } };
    if (!m_status.isEmpty())
        params.append({ "status", "eq." + m_status });
    const int generation = m_generation;
    get(spec->table, params, [this, generation](const QJsonArray &rows, int total, const QString &error) {
        if (generation != m_generation)
            return;
        for (const QJsonValue &row : rows)
            m_data << row.toObject();
        m_state = !error.isEmpty() ? "error" : m_data.isEmpty() ? "empty" : "ready";
        m_message = !error.isEmpty() ? error
                    : total > kLimit ? QString("Showing the newest %1 of %2.").arg(kLimit).arg(total) : QString();
        emit changed();
    });
}

void ModuleService::loadReport(bool billingOnly)
{
    struct Metric { QString name, table, column, filter; };
    QList<Metric> metrics = {
        { "Invoices pending", "invoices", "status", "eq.pending" },
        { "Invoices partially paid", "invoices", "status", "eq.partially_paid" },
        { "Invoices paid", "invoices", "status", "eq.paid" } };
    if (!billingOnly) {
        const QDate today = QDate::currentDate();
        const QString month = QDateTime(QDate(today.year(), today.month(), 1), QTime(0, 0)).toUTC().toString(Qt::ISODate);
        metrics = QList<Metric>{
            { "Patients registered", "patients", "", "" }, { "Patients registered this month", "patients", "created_at", "gte." + month },
            { "Appointments", "appointments", "", "" }, { "Appointments completed", "appointments", "status", "eq.completed" },
            { "Appointments cancelled", "appointments", "status", "eq.cancelled" },
            { "Current admissions", "admissions", "status", "eq.admitted" }, { "Discharges", "admissions", "status", "eq.discharged" },
            { "Beds occupied", "beds", "status", "eq.occupied" }, { "Beds available", "beds", "status", "eq.available" },
            { "Lab orders", "lab_orders", "", "" }, { "Lab orders completed", "lab_orders", "status", "eq.completed" },
            { "Emergency cases open", "emergency_cases", "status", "eq.open" } } + metrics;
    }

    const int generation = m_generation;
    auto pending = QSharedPointer<int>::create(metrics.size() + (billingOnly ? 1 : 2));
    auto add = [this, pending](const QString &name, const QString &value) {
        m_data << QJsonObject{ { "m", name }, { "v", value } };
    };
    auto finish = [this, pending] {
        if (--*pending == 0) {
            m_state = "ready";
            emit changed();
        }
    };
    for (const Metric &metric : metrics) {
        QList<QPair<QString, QString>> params = { { "select", "id" }, { "limit", "1" } };
        if (!metric.column.isEmpty())
            params.append({ metric.column, metric.filter });
        get(metric.table, params, [this, generation, metric, add, finish](const QJsonArray &, int total, const QString &error) {
            if (generation != m_generation)
                return;
            add(metric.name, error.isEmpty() ? QString::number(total) : "Unavailable");
            finish();
        });
    }
    get("payments", { { "select", "amount" }, { "status", "eq.completed" }, { "limit", "1000" } },
        [this, generation, add, finish](const QJsonArray &rows, int total, const QString &error) {
            if (generation != m_generation)
                return;
            double sum = 0;
            for (const QJsonValue &row : rows)
                sum += row.toObject().value("amount").toDouble();
            add(total > rows.size() ? "Revenue received (partial total)" : "Revenue received",
                error.isEmpty() ? QString::number(sum, 'f', 2) : "Unavailable");
            finish();
        });
    if (billingOnly)
        return;
    get("appointments", { { "select", "doctors(profiles(full_name))" }, { "limit", "1000" } },
        [this, generation, add, finish](const QJsonArray &rows, int, const QString &) {
            if (generation != m_generation)
                return;
            QMap<QString, int> perDoctor;
            for (const QJsonValue &row : rows)
                ++perDoctor[at(row.toObject(), "doctors.profiles.full_name").toString()];
            for (auto it = perDoctor.begin(); it != perDoctor.end(); ++it)
                add("Appointments for " + it.key(), QString::number(it.value()));
            finish();
        });
}

QStringList ModuleService::columns() const
{
    QStringList out;
    if (const ViewSpec *spec = findView(m_view))
        for (const QString &c : spec->columns)
            out << c.section('=', 0, 0);
    return out;
}

QList<QJsonObject> ModuleService::filtered() const
{
    const ViewSpec *spec = findView(m_view);
    if (!spec || m_search.isEmpty())
        return m_data;
    QList<QJsonObject> out;
    for (const QJsonObject &row : m_data)
        for (const QString &c : spec->columns)
            if (show(at(row, c.section('=', 1))).contains(m_search, Qt::CaseInsensitive)) {
                out << row;
                break;
            }
    return out;
}

QVariantList ModuleService::rows() const
{
    QVariantList out;
    const ViewSpec *spec = findView(m_view);
    if (!spec)
        return out;
    const QList<QJsonObject> data = filtered();
    for (int i = m_page * kPageSize; i < data.size() && i < (m_page + 1) * kPageSize; ++i) {
        QStringList cells;
        for (const QString &c : spec->columns)
            cells << show(at(data[i], c.section('=', 1)));
        QStringList actions;
        for (const QString &a : spec->actions) {
            const QStringList p = a.split('|');
            if (allowed(p[1]) && p[2].split(',').contains(data[i].value("status").toString()))
                actions << p[0];
        }
        const QString edit = editLabel(spec->id, data[i].value("status").toString());
        if (allowed(spec->editRoles) && !edit.isEmpty())
            actions.prepend(edit);
        out << QVariantMap{ { "id", data[i].value("id").toString() }, { "cells", cells }, { "actions", actions } };
    }
    return out;
}

bool ModuleService::canCreate() const
{
    const ViewSpec *spec = findView(m_view);
    return spec && allowed(spec->createRoles);
}

QStringList ModuleService::statuses() const
{
    const ViewSpec *spec = findView(m_view);
    return spec ? spec->statuses : QStringList();
}

int ModuleService::pageCount() const { return qMax(1, (int(filtered().size()) + kPageSize - 1) / kPageSize); }

void ModuleService::search(const QString &text)
{
    m_search = text.trimmed();
    m_page = 0;
    emit changed();
}

void ModuleService::filterStatus(const QString &status)
{
    m_status = status;
    m_page = 0;
    load();
}

void ModuleService::movePage(int step)
{
    m_page = qBound(0, m_page + step, pageCount() - 1);
    emit changed();
}

void ModuleService::setFormError(const QString &text)
{
    m_formError = text;
    m_busy = false;
    emit statusChanged();
}

void ModuleService::newRecord()
{
    const ViewSpec *spec = findView(m_view);
    if (!spec || !allowed(spec->createRoles))
        return;
    m_formId.clear();
    m_formFixed = {};
    buildForm(*spec, spec->fields, {}, "New: " + spec->title);
}

void ModuleService::act(const QString &rowId, const QString &action)
{
    const ViewSpec *spec = findView(m_view);
    if (!spec || m_busy)
        return;
    QJsonObject row;
    for (const QJsonObject &r : m_data)
        if (r.value("id").toString() == rowId)
            row = r;
    if (row.isEmpty())
        return;

    if (action == editLabel(spec->id, row.value("status").toString()) && allowed(spec->editRoles)) {
        m_formId = rowId;
        m_formFixed = {};
        return buildForm(*spec, spec->editFields, row, "Edit: " + spec->title);
    }
    for (const QString &a : spec->actions) {
        const QStringList p = a.split('|');
        if (p[0] != action || !allowed(p[1]))
            continue;
        if (p[3].startsWith('+')) {
            const ViewSpec *child = findView(p[3].mid(1).section(':', 0, 0));
            m_formId.clear();
            m_formFixed = { { p[3].section(':', 1), rowId } };
            return buildForm(*child, child->fields, {}, child->title);
        }
        m_formError.clear();
        m_busy = true;
        emit statusChanged();
        return write(spec->table, rowId, { { p[3].section('=', 0, 0), p[3].section('=', 1) } });
    }
}

void ModuleService::buildForm(const ViewSpec &spec, const QStringList &fields, const QJsonObject &current,
                              const QString &title)
{
    static const QMap<QString, QPair<QString, QString>> refs = { // name -> table, query
        { "patients", { "patients", "select=id,full_name,patient_code&order=full_name" } },
        { "doctors", { "doctors", "select=id,department_id,specialization,profiles(full_name)" } },
        { "doctor_profiles", { "profiles", "select=id,full_name&role=eq.doctor" } },
        { "departments", { "departments", "select=id,department_name&order=department_name" } },
        { "wards", { "wards", "select=id,ward_name" } },
        { "beds", { "beds", "select=id,bed_number,wards(ward_name)&status=eq.available" } },
        { "lab_tests", { "lab_tests", "select=id,test_name&is_active=is.true" } },
        { "medical_records", { "medical_records", "select=id,recorded_at,diagnosis,patients(full_name)" } },
        { "admissions", { "admissions", "select=id,admission_date,patients(full_name)" } } };

    const int generation = ++m_formGeneration;
    m_formTable = spec.table;
    m_formTitle = title;
    m_formError.clear();
    m_formSpecs.clear();
    m_formFields.clear();

    for (const QString &field : fields) {
        const QStringList p = field.split('|');
        QString type = p[2];
        if (type == "doctor" && m_role == "Doctor")
            continue; // filled in automatically
        if (type == "ref:admissions" && m_role == "Accountant")
            continue; // billing has no access to admissions
        m_formSpecs << field;

        QVariantList options;
        QString value;
        const QJsonValue old = current.value(p[0]);
        if (type == "bool") {
            for (const char *o : { "Yes", "No" })
                options << QVariantMap{ { "value", o }, { "label", o } };
            value = old.isBool() && !old.toBool() ? "No" : "Yes";
        } else if (type.startsWith("choice:")) {
            for (const QString &o : type.mid(7).split(','))
                options << QVariantMap{ { "value", o }, { "label", o } };
            value = old.toString();
        } else if (type == "datetime" && !old.toString().isEmpty()) {
            value = QDateTime::fromString(old.toString(), Qt::ISODate).toLocalTime().toString("yyyy-MM-dd HH:mm");
        } else {
            value = old.isDouble() ? QString::number(old.toDouble()) : old.toString();
        }
        const bool isRef = type.startsWith("ref:") || type == "doctor";
        m_formFields << QVariantMap{ { "key", p[0] }, { "label", p[1] }, { "value", value },
                                     { "choice", isRef || type == "bool" || type.startsWith("choice:") },
                                     { "options", options } };
    }
    emit statusChanged();
    emit formChanged();
    emit formRequested();

    for (int i = 0; i < m_formSpecs.size(); ++i) {
        const QString type = m_formSpecs[i].section('|', 2);
        if (!type.startsWith("ref:") && type != "doctor")
            continue;
        auto ref = refs.value(type == "doctor" ? "doctors" : type.mid(4));
        if (type == "ref:patients" && m_role == "Accountant")
            ref.first = "rpc/billing_patients"; // names and IDs only
        QList<QPair<QString, QString>> params = { { "limit", "500" } };
        for (const QString &part : ref.second.split('&'))
            params.append({ part.section('=', 0, 0), part.section('=', 1) });
        get(ref.first, params, [this, generation, i](const QJsonArray &rows, int, const QString &error) {
            if (generation != m_formGeneration)
                return;
            QVariantList options;
            for (const QJsonValue &row : rows)
                options << QVariantMap{ { "value", row.toObject().value("id").toString() },
                                        { "label", labelOf(row.toObject()) },
                                        { "group", row.toObject().value("department_id").toString() } };
            QVariantMap field = m_formFields[i].toMap();
            field["options"] = options;
            m_formFields[i] = field;
            if (!error.isEmpty())
                setFormError(error);
            emit formChanged();
        });
    }
}

void ModuleService::submit(const QVariantMap &values)
{
    if (m_busy)
        return;
    QJsonObject body = m_formFixed;
    for (const QString &field : m_formSpecs) {
        const QStringList p = field.split('|');
        const QString key = p[0], type = p[2];
        const QString name = QString(p[1]).section('*', 0, 0).section(" (", 0, 0);
        const QString v = values.value(key).toString().trimmed();
        if (v.isEmpty()) {
            if (p[1].contains('*'))
                return setFormError(name + " is required.");
            if (!m_formId.isEmpty())
                body[key] = QJsonValue(); // clearing a value while editing
            continue;                     // new rows keep the database default
        }
        if (!m_formId.isEmpty() && type == "datetime") {
            bool unchanged = false;
            for (const QVariant &f : m_formFields)
                unchanged = unchanged || (f.toMap().value("key") == key && f.toMap().value("value") == v);
            if (unchanged)
                continue;
        }
        if (type == "int" || type == "money") {
            bool ok = false;
            const double n = v.toDouble(&ok);
            const bool mustBePositive = key == "quantity" || key == "amount";
            if (!ok || n < 0 || (mustBePositive && n == 0) || (type == "int" && n != qint64(n)))
                return setFormError(name + " must be a valid number.");
            body[key] = n;
        } else if (type == "bool") {
            body[key] = v == "Yes";
        } else if (type == "datetime") {
            const QDateTime t = QDateTime::fromString(v, "yyyy-MM-dd HH:mm");
            if (!t.isValid())
                return setFormError("Write the date and time as YYYY-MM-DD HH:MM.");
            if (t < QDateTime::currentDateTime())
                return setFormError("Choose a time in the future.");
            body[key] = t.toUTC().toString(Qt::ISODate);
        } else {
            if (v.size() > (type == "text" ? 1000 : 100))
                return setFormError(name + " is too long.");
            body[key] = v;
        }
    }
    for (const QString &field : (findView(m_view) ? findView(m_view)->fields : QStringList())) {
        if (field.endsWith("|doctor") && m_role == "Doctor" && m_formId.isEmpty() && m_formFixed.isEmpty()) {
            if (m_doctorId.isEmpty())
                return setFormError("Your account is not linked to a doctor record.");
            body[field.section('|', 0, 0)] = m_doctorId;
        }
    }
    if (m_formTable == "profiles" && m_formId.isEmpty() && QUuid::fromString(body.value("id").toString()).isNull())
        return setFormError("Copy the User ID exactly from Supabase Authentication.");
    if (m_formTable == "lab_order_items" && body.contains("result"))
        body["completed_at"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    m_formError.clear();
    m_busy = true;
    emit statusChanged();
    write(m_formTable, m_formId, body);
}

void ModuleService::write(const QString &table, const QString &id, const QJsonObject &body)
{
    QPointer<ModuleService> self(this);
    const QString user = m_userId;
    auto done = [self, user](const SupabaseResponse &resp) {
        if (!self || self->m_userId != user)
            return;
        if (!resp.ok)
            return self->setFormError(resp.error.summary());
        if (resp.asArray().isEmpty())
            return self->setFormError("Nothing was saved. Your role may not allow this.");
        self->m_busy = false;
        emit self->statusChanged();
        emit self->saved();
        self->load();
    };
    const QMap<QString, QString> headers = { { "Prefer", "return=representation" } };
    if (id.isEmpty()) {
        m_supabase->post(table, QJsonDocument(body), done, headers);
    } else {
        QUrlQuery query;
        query.addQueryItem("id", "eq." + id);
        m_supabase->patch(table, query, QJsonDocument(body), done, headers);
    }
}
