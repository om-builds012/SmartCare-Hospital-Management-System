#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

class SupabaseClient;

/**
 * @brief Patient directory service (Phase 2D, Stage 1): read-only list with
 *        server-side search, sorting and pagination.
 *
 * All requests use the signed-in user's JWT, so Row Level Security decides
 * which rows come back. Patient data is kept in memory only and never logged.
 */
class PatientService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList patients READ patients NOTIFY changed)
    // "noAccess", "preview", "loading", "ready", "empty" or "error"
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY changed)
    Q_PROPERTY(QString role READ role NOTIFY changed)
    Q_PROPERTY(QString searchText READ searchText NOTIFY changed)
    Q_PROPERTY(QString sortColumn READ sortColumn NOTIFY changed)
    Q_PROPERTY(bool sortAscending READ sortAscending NOTIFY changed)
    Q_PROPERTY(int page READ page NOTIFY changed)          // starts at 0
    Q_PROPERTY(int pageCount READ pageCount NOTIFY changed)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY changed)

public:
    static constexpr int PageSize = 20;

    explicit PatientService(SupabaseClient *supabase, QObject *parent = nullptr);

    QVariantList patients() const { return m_patients; }
    QString state() const { return m_state; }
    QString errorMessage() const { return m_errorMessage; }
    QString role() const { return m_role; }
    QString searchText() const { return m_searchText; }
    QString sortColumn() const { return m_sortColumn; }
    bool sortAscending() const { return m_sortAscending; }
    int page() const { return m_page; }
    int pageCount() const { return m_totalCount > 0 ? (m_totalCount + PageSize - 1) / PageSize : 1; }
    int totalCount() const { return m_totalCount; }

    /** Called on every session change. Clears cached patients if the user context changed. */
    void setSession(const QString &role, bool isRealAuth);

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void search(const QString &text);
    Q_INVOKABLE void sortBy(const QString &column);
    /** "Female", "Male", "Other", or empty for everyone. */
    Q_INVOKABLE void filterGender(const QString &gender);
    Q_INVOKABLE void nextPage();
    Q_INVOKABLE void previousPage();

signals:
    void changed();

private:
    bool roleCanRead() const;
    void resetResults();

    SupabaseClient *m_supabase = nullptr;
    QVariantList m_patients;
    QString m_state = QStringLiteral("noAccess");
    QString m_errorMessage;
    QString m_role;
    QString m_searchText;
    QString m_gender;
    QString m_sortColumn = QStringLiteral("full_name");
    bool m_sortAscending = true;
    bool m_isRealAuth = false;
    int m_page = 0;
    int m_totalCount = 0;
    int m_generation = 0; // lets us ignore replies that arrive too late
};
