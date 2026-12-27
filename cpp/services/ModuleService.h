#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <functional>

class SupabaseClient;
struct ViewSpec;

/**
 * @brief Data service for every Phase 2 module except the patient directory.
 * Each screen is described by a ViewSpec (ModuleSpecs.cpp); this class loads,
 * validates and saves. Row Level Security and database triggers have the final say.
 */
class ModuleService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString view READ view NOTIFY changed)
    Q_PROPERTY(QStringList columns READ columns NOTIFY changed)
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)          // current page only
    Q_PROPERTY(QString state READ state NOTIFY changed)             // loading, ready, empty, error, noAccess
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(bool canCreate READ canCreate NOTIFY changed)
    Q_PROPERTY(QStringList statuses READ statuses NOTIFY changed)
    Q_PROPERTY(int page READ page NOTIFY changed)
    Q_PROPERTY(int pageCount READ pageCount NOTIFY changed)
    Q_PROPERTY(QString formTitle READ formTitle NOTIFY formChanged)
    Q_PROPERTY(QVariantList formFields READ formFields NOTIFY formChanged)
    Q_PROPERTY(QString formError READ formError NOTIFY statusChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY statusChanged)

public:
    explicit ModuleService(SupabaseClient *supabase, QObject *parent = nullptr)
        : QObject(parent), m_supabase(supabase) {}

    QString view() const { return m_view; }
    QStringList columns() const;
    QVariantList rows() const;
    QString state() const { return m_state; }
    QString message() const { return m_message; }
    bool canCreate() const;
    QStringList statuses() const;
    int page() const { return m_page; }
    int pageCount() const;
    QString formTitle() const { return m_formTitle; }
    QVariantList formFields() const { return m_formFields; }
    QString formError() const { return m_formError; }
    bool busy() const { return m_busy; }

    void setSession(const QString &role, const QString &userId, bool isRealAuth);

    Q_INVOKABLE QVariantList tabs(const QString &pageId) const;
    Q_INVOKABLE void open(const QString &viewId);
    Q_INVOKABLE void search(const QString &text);
    Q_INVOKABLE void filterStatus(const QString &status);
    Q_INVOKABLE void movePage(int step);
    Q_INVOKABLE void newRecord();
    /** An action button on a row: opens a form or applies a status change. */
    Q_INVOKABLE void act(const QString &rowId, const QString &action);
    Q_INVOKABLE void submit(const QVariantMap &values);

signals:
    void changed();
    void formChanged();
    void formRequested(); // a new form should be shown
    void statusChanged();
    void saved();

private:
    bool allowed(const QString &roles) const;
    void load();
    void loadReport(bool billingOnly);
    void buildForm(const ViewSpec &spec, const QStringList &fields, const QJsonObject &current, const QString &title);
    void write(const QString &table, const QString &id, const QJsonObject &body);
    void get(const QString &table, const QList<QPair<QString, QString>> &params,
             std::function<void(const QJsonArray &, int, const QString &)> done);
    QList<QJsonObject> filtered() const;
    void setFormError(const QString &text);

    SupabaseClient *m_supabase;
    QString m_role, m_userId, m_doctorId, m_view, m_state, m_message, m_search, m_status;
    bool m_isRealAuth = false, m_busy = false;
    int m_page = 0;
    int m_generation = 0, m_formGeneration = 0;
    QList<QJsonObject> m_data;

    // Open form
    QString m_formTitle, m_formError, m_formTable, m_formId;
    QStringList m_formSpecs;
    QJsonObject m_formFixed;
    QVariantList m_formFields;
};
