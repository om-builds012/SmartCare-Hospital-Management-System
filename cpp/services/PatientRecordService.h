#pragma once

#include <QJsonObject>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

class SupabaseClient;

/** @brief One patient's profile, history, registration and editing. RLS has the final say. */
class PatientRecordService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap record READ record NOTIFY changed)
    Q_PROPERTY(QVariantList history READ history NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString warning READ warning NOTIFY changed) // duplicate phone
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool canEdit READ canEdit NOTIFY changed)

public:
    explicit PatientRecordService(SupabaseClient *supabase, QObject *parent = nullptr)
        : QObject(parent), m_supabase(supabase) {}

    QVariantMap record() const { return m_record; }
    QVariantList history() const { return m_history; }
    QString error() const { return m_error; }
    QString warning() const { return m_warning; }
    bool busy() const { return m_busy; }
    bool canEdit() const { return m_isRealAuth && (m_role == "Admin" || m_role == "Receptionist"); }

    void setSession(const QString &role, bool isRealAuth);

    Q_INVOKABLE void open(const QString &patientId);
    Q_INVOKABLE void reset();
    /** An empty id registers a new patient. */
    Q_INVOKABLE void save(const QString &id, const QVariantMap &form, bool allowDuplicate);

signals:
    void changed();
    void saved(const QString &patientId);

private:
    void fail(const QString &message);
    void write(const QString &id, const QJsonObject &body);
    void loadHistory(const QString &table, const QString &label, const QString &dateColumn,
                     const QStringList &details);

    SupabaseClient *m_supabase;
    QVariantMap m_record;
    QVariantList m_history;
    QString m_error, m_warning, m_role;
    bool m_busy = false;
    bool m_isRealAuth = false;
    int m_generation = 0;
};
