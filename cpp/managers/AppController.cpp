#include "AppController.h"
#include "../api/SupabaseClient.h"
#include "../utils/AppConfig.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QVariantMap>

AppController::AppController(AppConfig *config,
                             SupabaseClient *supabase,
                             QObject *parent)
    : QObject(parent)
    , m_config(config)
    , m_supabase(supabase)
{
    m_availableRoles = {
        QStringLiteral("Admin"),
        QStringLiteral("Doctor"),
        QStringLiteral("Receptionist"),
        QStringLiteral("Nurse"),
        QStringLiteral("Lab Technician"),
        QStringLiteral("Pharmacist"),
        QStringLiteral("Accountant")
    };

    buildStaticReferenceData();
    seedSystemNotifications();
    updateClock();

    if (m_supabase) {
        connect(m_supabase, &SupabaseClient::statusNotification,
                this, &AppController::addSystemNotification);
    }

    // Update live clock every 15 seconds (efficient & responsive)
    m_clockTimer.setInterval(15000);
    connect(&m_clockTimer, &QTimer::timeout, this, &AppController::updateClock);
    m_clockTimer.start();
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
            QStringLiteral("Phase 1 Foundation Ready"),
            QStringLiteral("Top navigation, theme system, login screen, and dashboard shell are active."),
            QStringLiteral("System"),
            QStringLiteral("success"),
            true
        ),
        makeNote(
            QStringLiteral("Database Not Connected"),
            QStringLiteral("Live hospital metrics will load once Supabase PostgreSQL is connected in Phase 2."),
            QStringLiteral("Phase 2"),
            QStringLiteral("warning"),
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
        makePhase("Phase 2", "Supabase Schema, Auth & RLS", "Next"),
        makePhase("Phase 3", "Patients, Doctors, Appointments & OPD", "Planned"),
        makePhase("Phase 4", "IPD, Emergency, Beds, Lab & Pharmacy", "Planned"),
        makePhase("Phase 5", "Billing, Staff & Reports Analytics", "Planned"),
        makePhase("Phase 6", "Polish, Security Audit & Testing", "Planned")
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

bool AppController::signInPreview(const QString &email,
                                  const QString &password,
                                  const QString &selectedRole)
{
    clearError();
    const QString trimmedEmail = email.trimmed();

    static const QRegularExpression emailRegex(
        QStringLiteral("^[^\\s@]+@[^\\s@]+\\.[^\\s@]+$")
    );

    if (trimmedEmail.isEmpty() || !emailRegex.match(trimmedEmail).hasMatch()) {
        setError(QStringLiteral("Please enter a valid email address."));
        return false;
    }

    if (password.length() < 6) {
        setError(QStringLiteral("Password must be at least 6 characters long."));
        return false;
    }

    // Derive a friendly display name from the email prefix
    QString rawName = trimmedEmail.section(QLatin1Char('@'), 0, 0);
    rawName.replace(QLatin1Char('.'), QLatin1Char(' '));
    rawName.replace(QLatin1Char('_'), QLatin1Char(' '));
    if (!rawName.isEmpty()) {
        rawName[0] = rawName[0].toUpper();
    }

    m_currentUserEmail = trimmedEmail;
    m_currentUserName = rawName.isEmpty() ? QStringLiteral("Preview User") : rawName;
    m_currentUserRole = m_availableRoles.contains(selectedRole)
        ? selectedRole
        : QStringLiteral("Admin");
    m_isAuthenticated = true;
    m_isPreviewMode = true;

    emit sessionChanged();
    emit toastRequested(
        QStringLiteral("Entered UI Preview Mode"),
        QStringLiteral("Supabase Auth will validate real accounts in Phase 2."),
        QStringLiteral("info")
    );
    return true;
}

void AppController::enterUiPreview(const QString &selectedRole)
{
    clearError();
    m_currentUserRole = m_availableRoles.contains(selectedRole)
        ? selectedRole
        : QStringLiteral("Admin");
    m_currentUserName = QStringLiteral("UI Preview (%1)").arg(m_currentUserRole);
    m_currentUserEmail = QStringLiteral("preview@smartcare.local");
    m_isAuthenticated = true;
    m_isPreviewMode = true;

    emit sessionChanged();
    emit toastRequested(
        QStringLiteral("Phase 1 UI Preview"),
        QStringLiteral("No real database is connected yet. KPI cards intentionally show '--'."),
        QStringLiteral("warning")
    );
}

void AppController::signOut()
{
    clearError();
    m_isAuthenticated = false;
    m_isPreviewMode = false;
    m_currentUserName.clear();
    m_currentUserEmail.clear();
    emit sessionChanged();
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
