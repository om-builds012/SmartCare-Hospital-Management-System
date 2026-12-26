#include "AppController.h"
#include "AccessControl.h"
#include "NavigationManager.h"
#include "../api/SupabaseClient.h"
#include "../services/AuthService.h"
#include "../services/DashboardService.h"
#include "../utils/AppConfig.h"

#include <QDateTime>
#include <QVariantMap>

AppController::AppController(AppConfig *config,
                             SupabaseClient *supabase,
                             AuthService *authService,
                             AccessControl *accessControl,
                             NavigationManager *navigationManager,
                             DashboardService *dashboardService,
                             QObject *parent)
    : QObject(parent)
    , m_config(config)
    , m_supabase(supabase)
    , m_authService(authService)
    , m_accessControl(accessControl)
    , m_navigationManager(navigationManager)
    , m_dashboardService(dashboardService)
{
    m_availableRoles = AccessControl::supportedRoles();

    buildStaticReferenceData();
    seedSystemNotifications();
    updateClock();

    if (m_supabase) {
        connect(m_supabase, &SupabaseClient::statusNotification,
                this, &AppController::addSystemNotification);
    }

    if (m_navigationManager) {
        connect(m_navigationManager, &NavigationManager::accessDenied,
                this, [this](const QString &, const QString &pageTitle, const QString &role) {
            emit toastRequested(
                QStringLiteral("Access Restricted"),
                QStringLiteral("Role '%1' does not have permission to open %2.").arg(role, pageTitle),
                QStringLiteral("danger")
            );
        });

        // Auto-refresh live dashboard whenever the user navigates back to it
        connect(m_navigationManager, &NavigationManager::currentPageChanged,
                this, [this](const QString &pageId) {
            if (pageId == QLatin1String("dashboard") && m_isRealAuth && m_dashboardService) {
                m_dashboardService->refresh();
            }
        });
    }

    if (m_authService) {
        connect(m_authService, &AuthService::stateChanged,
                this, &AppController::authStateChanged);

        connect(m_authService, &AuthService::signInSucceeded,
                this, [this](const AuthService::AuthenticatedProfile &profile) {
            clearError();
            if (m_accessControl) {
                m_accessControl->setRole(profile.role);
            }
            m_currentUserName = profile.fullName;
            m_currentUserEmail = profile.email;
            m_currentUserRole = m_accessControl ? m_accessControl->currentRole() : profile.role;
            m_userDepartmentId = profile.departmentId;
            if (m_navigationManager) {
                m_navigationManager->resetToDashboard();
            }

            m_isAuthenticated = true;
            m_isRealAuth = true;
            m_isPreviewMode = false;

            if (m_dashboardService) {
                m_dashboardService->setSessionContext(m_currentUserRole, profile.userId, true);
            }

            emit sessionChanged();
            addSystemNotification(
                QStringLiteral("Signed In via Supabase"),
                QStringLiteral("Authenticated as %1 (%2). Loaded %3 accessible modules.")
                    .arg(m_currentUserName, m_currentUserRole)
                    .arg(m_accessControl ? m_accessControl->allowedPageCount() : 0),
                QStringLiteral("success")
            );
        });

        connect(m_authService, &AuthService::signInFailed,
                this, [this](const QString &errorMessage) {
            setError(errorMessage);
        });

        connect(m_authService, &AuthService::signedOut,
                this, [this](const QString &reason) {
            clearLocalSession();
            if (!reason.isEmpty()) {
                setError(reason);
                emit toastRequested(QStringLiteral("Session Ended"), reason, QStringLiteral("warning"));
            }
        });
    }

    // Update live clock every 15 seconds (efficient & responsive)
    m_clockTimer.setInterval(15000);
    connect(&m_clockTimer, &QTimer::timeout, this, &AppController::updateClock);
    m_clockTimer.start();
}

bool AppController::isAuthBusy() const
{
    return m_authService ? m_authService->isBusy() : false;
}

QString AppController::authStatusMessage() const
{
    return m_authService ? m_authService->statusMessage() : QString();
}

QString AppController::appVersion() const
{
#ifdef SMARTCARE_VERSION
    return QStringLiteral(SMARTCARE_VERSION);
#else
    return QStringLiteral("0.1.0");
#endif
}

bool AppController::hasQuick3D() const
{
#if defined(SMARTCARE_HAS_QUICK3D) && (SMARTCARE_HAS_QUICK3D == 1)
    return true;
#else
    return false;
#endif
}

void AppController::updateClock()
{
    const QDateTime now = QDateTime::currentDateTime();
    m_currentDateText = now.toString(QStringLiteral("dddd, dd MMM yyyy"));
    m_currentTimeText = now.toString(QStringLiteral("hh:mm AP"));

    const int hour = now.time().hour();
    if (hour < 12) {
        m_greetingText = QStringLiteral("Good morning");
    } else if (hour < 17) {
        m_greetingText = QStringLiteral("Good afternoon");
    } else {
        m_greetingText = QStringLiteral("Good evening");
    }
    emit clockChanged();
}

void AppController::seedSystemNotifications()
{
    auto makeNote = [](const QString &title, const QString &message,
                       const QString &time, const QString &severity, bool unread) {
        QVariantMap m;
        m.insert(QStringLiteral("title"), title);
        m.insert(QStringLiteral("message"), message);
        m.insert(QStringLiteral("time"), time);
        m.insert(QStringLiteral("severity"), severity);
        m.insert(QStringLiteral("unread"), unread);
        return m;
    };

    m_notifications = {
        makeNote(
            QStringLiteral("Phase 2B Auth & RBAC Active"),
            QStringLiteral("Supabase email/password login, token refresh, profile role lookup, and RBAC route guards are enabled."),
            QStringLiteral("Stage B"),
            QStringLiteral("success"),
            true
        ),
        makeNote(
            m_config && m_config->isConfigured()
                ? QStringLiteral("Supabase Config Loaded")
                : QStringLiteral("Supabase Config Missing"),
            m_config ? m_config->statusMessage() : QStringLiteral("Add config/supabase.json to sign in with Supabase Auth."),
            QStringLiteral("Config"),
            m_config && m_config->isConfigured() ? QStringLiteral("info") : QStringLiteral("warning"),
            true
        ),
        makeNote(
            hasQuick3D() ? QStringLiteral("Qt Quick 3D Enabled") : QStringLiteral("2D Fallback Scene Active"),
            hasQuick3D()
                ? QStringLiteral("Welcome screen is rendering the interactive 3D medical emblem.")
                : QStringLiteral("Qt Quick 3D module not detected. Showing the animated 2D medical emblem instead."),
            QStringLiteral("Graphics"),
            QStringLiteral("info"),
            false
        )
    };
    emit notificationsChanged();
}

void AppController::buildStaticReferenceData()
{
    auto makeDept = [](const QString &name, const QString &code, const QString &accent) {
        QVariantMap d;
        d.insert(QStringLiteral("name"), name);
        d.insert(QStringLiteral("code"), code);
        d.insert(QStringLiteral("accent"), accent);
        return d;
    };

    // Required multi-specialty department catalog (reference labels, NOT fake patient stats)
    m_hospitalDepartments = {
        makeDept("Cardiology", "CARD", "#0D9488"),
        makeDept("Neurology", "NEUR", "#0284C7"),
        makeDept("Orthopedics", "ORTH", "#0F766E"),
        makeDept("Pediatrics", "PEDI", "#14B8A6"),
        makeDept("Dermatology", "DERM", "#0891B2"),
        makeDept("General Medicine", "GENM", "#1E40AF"),
        makeDept("Gynecology", "GYNE", "#0D9488"),
        makeDept("ENT", "ENT", "#2563EB"),
        makeDept("Ophthalmology", "OPHT", "#0F766E"),
        makeDept("Emergency Medicine", "EMER", "#DC2626")
    };

    auto makePhase = [](const QString &num, const QString &title, const QString &status) {
        QVariantMap p;
        p.insert(QStringLiteral("phase"), num);
        p.insert(QStringLiteral("title"), title);
        p.insert(QStringLiteral("status"), status);
        return p;
    };

    m_roadmapPhases = {
        makePhase("Phase 1", "Project Foundation & UI Shell", "Completed"),
        makePhase("Phase 2A", "Supabase Config & REST Client", "Completed"),
        makePhase("Phase 2B", "Supabase Auth & RBAC", "Completed"),
        makePhase("Phase 2C", "Live Dashboard KPI Integration", "In Progress"),
        makePhase("Phase 2D–E", "Patients, Doctors & Appointments", "Next"),
        makePhase("Phase 2F", "Clinical, Ops, Billing & Reports", "Planned")
    };
}

int AppController::unreadNotificationCount() const
{
    int count = 0;
    for (const QVariant &item : m_notifications) {
        if (item.toMap().value(QStringLiteral("unread")).toBool()) {
            ++count;
        }
    }
    return count;
}

void AppController::setError(const QString &message)
{
    m_lastError = message;
    emit lastErrorChanged();
}

void AppController::clearError()
{
    if (!m_lastError.isEmpty()) {
        m_lastError.clear();
        emit lastErrorChanged();
    }
}

void AppController::signInWithSupabase(const QString &email, const QString &password)
{
    clearError();
    if (!m_config || !m_config->isConfigured()) {
        if (m_config) {
            m_config->reload();
        }
    }
    if (!m_config || !m_config->isConfigured()) {
        setError(m_config
                     ? m_config->statusMessage()
                     : QStringLiteral("Supabase configuration is missing."));
        return;
    }

    if (!m_authService) {
        setError(QStringLiteral("Authentication service is unavailable."));
        return;
    }

    m_authService->signIn(email, password);
}

void AppController::enterUiPreview(const QString &selectedRole)
{
    clearError();
    // Ensure no stale real auth token remains active during offline preview
    if (m_authService && m_authService->hasActiveSession()) {
        m_authService->signOut();
    }

    if (m_accessControl) {
        m_accessControl->setRole(selectedRole);
    }
    m_currentUserRole = m_accessControl ? m_accessControl->currentRole() : QStringLiteral("Unassigned");
    m_currentUserName = QStringLiteral("UI Preview (%1)").arg(m_currentUserRole);
    m_currentUserEmail = QStringLiteral("preview@smartcare.local");
    m_userDepartmentId.clear();
    m_isAuthenticated = true;
    m_isRealAuth = false;
    m_isPreviewMode = true;

    if (m_navigationManager) {
        m_navigationManager->resetToDashboard();
    }

    if (m_dashboardService) {
        m_dashboardService->setSessionContext(m_currentUserRole, QString(), false);
    }

    emit sessionChanged();
    emit toastRequested(
        QStringLiteral("Development Preview Mode"),
        QStringLiteral("Not signed in to Supabase Auth. Viewing RBAC layout for role '%1'.").arg(m_currentUserRole),
        QStringLiteral("warning")
    );
}

void AppController::clearLocalSession()
{
    if (m_dashboardService) {
        m_dashboardService->clear();
    }
    if (m_accessControl) {
        m_accessControl->clearRole();
    }
    if (m_navigationManager) {
        m_navigationManager->resetToDashboard();
    }
    m_isAuthenticated = false;
    m_isRealAuth = false;
    m_isPreviewMode = false;
    m_currentUserName.clear();
    m_currentUserEmail.clear();
    m_currentUserRole = QStringLiteral("Unassigned");
    m_userDepartmentId.clear();
    emit sessionChanged();
}

void AppController::signOut()
{
    clearError();
    if (m_isRealAuth && m_authService) {
        m_authService->signOut();
    }
    clearLocalSession();
}

void AppController::markAllNotificationsRead()
{
    bool changed = false;
    for (int i = 0; i < m_notifications.size(); ++i) {
        QVariantMap item = m_notifications[i].toMap();
        if (item.value(QStringLiteral("unread")).toBool()) {
            item.insert(QStringLiteral("unread"), false);
            m_notifications[i] = item;
            changed = true;
        }
    }
    if (changed) {
        emit notificationsChanged();
    }
}

void AppController::addSystemNotification(const QString &title,
                                          const QString &message,
                                          const QString &severity)
{
    QVariantMap m;
    m.insert(QStringLiteral("title"), title);
    m.insert(QStringLiteral("message"), message);
    m.insert(QStringLiteral("time"), QDateTime::currentDateTime().toString(QStringLiteral("hh:mm AP")));
    m.insert(QStringLiteral("severity"), severity);
    m.insert(QStringLiteral("unread"), true);

    m_notifications.prepend(m);
    while (m_notifications.size() > 15) {
        m_notifications.removeLast();
    }
    emit notificationsChanged();
    emit toastRequested(title, message, severity);
}
