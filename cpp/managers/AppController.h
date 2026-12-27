#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

class AccessControl;
class AppConfig;
class AuthService;
class DashboardService;
class NavigationManager;
class SupabaseClient;

/**
 * @brief Coordinates application-level session state (Real Supabase Auth vs
 *        Development Preview Mode), clock display, notifications, and RBAC wiring.
 */
class AppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isAuthenticated READ isAuthenticated NOTIFY sessionChanged)
    Q_PROPERTY(bool isRealAuth READ isRealAuth NOTIFY sessionChanged)
    Q_PROPERTY(bool isPreviewMode READ isPreviewMode NOTIFY sessionChanged)
    Q_PROPERTY(bool isAuthBusy READ isAuthBusy NOTIFY authStateChanged)
    Q_PROPERTY(QString authStatusMessage READ authStatusMessage NOTIFY authStateChanged)
    Q_PROPERTY(QString currentUserName READ currentUserName NOTIFY sessionChanged)
    Q_PROPERTY(QString currentUserEmail READ currentUserEmail NOTIFY sessionChanged)
    Q_PROPERTY(QString currentUserRole READ currentUserRole NOTIFY sessionChanged)
    Q_PROPERTY(QString userDepartmentId READ userDepartmentId NOTIFY sessionChanged)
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
                           AuthService *authService,
                           AccessControl *accessControl,
                           NavigationManager *navigationManager,
                           DashboardService *dashboardService,
                           QObject *parent = nullptr);

    bool isAuthenticated() const { return m_isAuthenticated; }
    bool isRealAuth() const { return m_isRealAuth; }
    bool isPreviewMode() const { return m_isPreviewMode; }
    bool isAuthBusy() const;
    QString authStatusMessage() const;
    QString currentUserName() const { return m_currentUserName; }
    QString currentUserId() const { return m_currentUserId; } // C++ only
    QString currentUserEmail() const { return m_currentUserEmail; }
    QString currentUserRole() const { return m_currentUserRole; }
    QString userDepartmentId() const { return m_userDepartmentId; }
    QString currentDateText() const { return m_currentDateText; }
    QString currentTimeText() const { return m_currentTimeText; }
    QString greetingText() const { return m_greetingText; }
    QString appVersion() const;
    QString currentPhaseLabel() const { return QStringLiteral("Hospital Management"); }
    bool hasQuick3D() const;
    QStringList availableRoles() const { return m_availableRoles; }
    QVariantList notifications() const { return m_notifications; }
    int unreadNotificationCount() const;
    QString lastError() const { return m_lastError; }
    QVariantList hospitalDepartments() const { return m_hospitalDepartments; }
    QVariantList roadmapPhases() const { return m_roadmapPhases; }

    /**
     * @brief Performs real Supabase Auth email/password sign-in and loads the user's
     *        role from `public.profiles` under Row Level Security.
     */
    Q_INVOKABLE void signInWithSupabase(const QString &email, const QString &password);

    /**
     * @brief Development-only offline UI Preview entry. Never creates fake auth tokens
     *        and is clearly badged as Preview Mode throughout the app.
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
    void authStateChanged();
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
    void clearLocalSession();

    AppConfig *m_config = nullptr;
    SupabaseClient *m_supabase = nullptr;
    AuthService *m_authService = nullptr;
    AccessControl *m_accessControl = nullptr;
    NavigationManager *m_navigationManager = nullptr;
    DashboardService *m_dashboardService = nullptr;
    QTimer m_clockTimer;

    bool m_isAuthenticated = false;
    bool m_isRealAuth = false;
    bool m_isPreviewMode = false;
    QString m_currentUserId;
    QString m_currentUserName;
    QString m_currentUserEmail;
    QString m_currentUserRole = QStringLiteral("Unassigned");
    QString m_userDepartmentId;
    QString m_currentDateText;
    QString m_currentTimeText;
    QString m_greetingText;
    QString m_lastError;

    QStringList m_availableRoles;
    QVariantList m_notifications;
    QVariantList m_hospitalDepartments;
    QVariantList m_roadmapPhases;
};
