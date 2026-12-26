#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

#include "api/SupabaseClient.h"
#include "managers/AccessControl.h"
#include "managers/AppController.h"
#include "managers/NavigationManager.h"
#include "services/AuthService.h"
#include "services/DashboardService.h"
#include "utils/AppConfig.h"

int main(int argc, char *argv[])
{
    // Initialize Qt GUI application
    QGuiApplication app(argc, argv);

    app.setApplicationName(QStringLiteral("SmartCare"));
    app.setOrganizationName(QStringLiteral("SmartCare Health Systems"));
    app.setApplicationDisplayName(QStringLiteral("SmartCare – Integrated Hospital Management System"));
#ifdef SMARTCARE_VERSION
    app.setApplicationVersion(QStringLiteral(SMARTCARE_VERSION));
#endif

    // Use the clean Basic style as a base so our custom medical design system applies consistently
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    // Core C++ backend services (owned via stack lifetime before engine)
    AppConfig appConfig;
    SupabaseClient supabaseClient(&appConfig);
    AuthService authService(&supabaseClient);
    AccessControl accessControl;
    NavigationManager navigationManager(&accessControl);
    DashboardService dashboardService(&supabaseClient);
    AppController appController(&appConfig, &supabaseClient, &authService, &accessControl, &navigationManager, &dashboardService);

    QQmlApplicationEngine engine;

    // Expose C++ controllers to QML (tokens and AuthService internals remain C++-only)
    engine.rootContext()->setContextProperty(QStringLiteral("appConfig"), &appConfig);
    engine.rootContext()->setContextProperty(QStringLiteral("supabaseClient"), &supabaseClient);
    engine.rootContext()->setContextProperty(QStringLiteral("accessControl"), &accessControl);
    engine.rootContext()->setContextProperty(QStringLiteral("navManager"), &navigationManager);
    engine.rootContext()->setContextProperty(QStringLiteral("dashboardService"), &dashboardService);
    engine.rootContext()->setContextProperty(QStringLiteral("appController"), &appController);

    // Load the main QML window (compatible across Qt 6.2+ through Qt 6.9+)
    const QUrl url(QStringLiteral("qrc:/SmartCare/main.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl) {
                QCoreApplication::exit(-1);
            }
        },
        Qt::QueuedConnection
    );

    engine.load(url);

    return app.exec();
}
