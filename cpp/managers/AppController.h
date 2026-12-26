#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

class AppConfig;
class SupabaseClient;

/**
 * @brief Coordinates application-level session state, clock display,
 *        notifications popover items, and Phase 1 UI preview login.
 */
class AppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isAuthenticated READ isAuthenticated NOTIFY sessionChanged)
    Q_PROPERTY(bool isPreviewMode READ isPreviewMode NOTIFY sessionChanged)
    Q_PROPERTY(QString currentUserName READ currentUserName NOTIFY sessionChanged)
    Q_PROPERTY(QString currentUserEmail READ currentUserEmail NOTIFY sessionChanged)
    Q_PROPERTY(QString currentUserRole READ currentUserRole NOTIFY sessionChanged)
    Q_PROPERTY(QString currentDateText READ currentDateText NOTIFY clockChanged)
    Q_PROPERTY(QString currentTimeText READ currentTimeText NOTIFY clockChanged)
    Q_PROPERTY(QString greetingText READ greetingText NOTIFY clockChanged)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString currentPhaseLabel READ currentPhaseLabel CONSTANT)
    Q_PROPERTY(bool hasQuick3D READ hasQuick3D CONSTANT)
    Q_PROPERTY(QStringList availableRoles READ availableRoles CONSTANT)
    Q_PROPERTY(QVariantList notifications READ notifications NOTIFY notificationsChanged)
    Q_PROPERTY(int unreadNotificationCount READ unreadNotificationCount NOTIFY notificationsChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QVariantList hospitalDepartments READ hospitalDepartments CONSTANT)
    Q_PROPERTY(QVariantList roadmapPhases READ roadmapPhases CONSTANT)

public:
    explicit AppController(AppConfig *config,
                           SupabaseClient *supabase,
                           QObject *parent = nullptr);

    bool isAuthenticated() const { return m_isAuthenticated; }
    bool isPreviewMode() const { return m_isPreviewMode; }
    QString currentUserName() const { return m_currentUserName; }
    QString currentUserEmail() const { return m_currentUserEmail; }
    QString currentUserRole() const { return m_currentUserRole; }
    QString currentDateText() const { return m_currentDateText; }
    QString currentTimeText() const { return m_currentTimeText; }
    QString greetingText() const { return m_greetingText; }
    QString appVersion() const;
    QString currentPhaseLabel() const { return QStringLiteral("Phase 1 – Foundation"); }
    bool hasQuick3D() const;
    QStringList availableRoles() const { return m_availableRoles; }
    QVariantList notifications() const { return m_notifications; }
    int unreadNotificationCount() const;
    QString lastError() const { return m_lastError; }
    QVariantList hospitalDepartments() const { return m_hospitalDepartments; }
    QVariantList roadmapPhases() const { return m_roadmapPhases; }

    /**
     * @brief Validates login form inputs and enters Phase 1 UI Preview Mode.
     * Real Supabase Auth verification will replace this in Phase 2.
     */
    Q_INVOKABLE bool signInPreview(const QString &email,
                                   const QString &password,
                                   const QString &selectedRole);

    /**
     * @brief Quick-entry preview helper for testing the dashboard UI directly.
     */
    Q_INVOKABLE void enterUiPreview(const QString &selectedRole);

    Q_INVOKABLE void signOut();
    Q_INVOKABLE void markAllNotificationsRead();
    Q_INVOKABLE void addSystemNotification(const QString &title,
                                           const QString &message,
                                           const QString &severity = QStringLiteral("info"));
    Q_INVOKABLE void clearError();

signals:
    void sessionChanged();
    void clockChanged();
    void notificationsChanged();
    void lastErrorChanged();
    void toastRequested(const QString &title, const QString &message, const QString &severity);

private slots:
    void updateClock();

private:
    void seedSystemNotifications();
    void buildStaticReferenceData();
    void setError(const QString &message);

    AppConfig *m_config = nullptr;
    SupabaseClient *m_supabase = nullptr;
    QTimer m_clockTimer;

    bool m_isAuthenticated = false;
    bool m_isPreviewMode = false;
    QString m_currentUserName;
    QString m_currentUserEmail;
    QString m_currentUserRole = QStringLiteral("Admin");
    QString m_currentDateText;
    QString m_currentTimeText;
    QString m_greetingText;
    QString m_lastError;

    QStringList m_availableRoles;
    QVariantList m_notifications;
    QVariantList m_hospitalDepartments;
    QVariantList m_roadmapPhases;
};
