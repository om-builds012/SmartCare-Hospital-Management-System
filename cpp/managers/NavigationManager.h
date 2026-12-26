#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class AccessControl;

/**
 * @brief Manages top horizontal navigation across all 14 SmartCare modules.
 *
 * Keeps page metadata, active route, parent dropdown group highlighting,
 * back navigation history, and RBAC route guards centralized in C++.
 */
class NavigationManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString currentPageId READ currentPageId NOTIFY currentPageChanged)
    Q_PROPERTY(QVariantMap currentPageInfo READ currentPageInfo NOTIFY currentPageChanged)
    Q_PROPERTY(QVariantList primaryPages READ primaryPages NOTIFY navigationChanged)
    Q_PROPERTY(QVariantList groupedMenus READ groupedMenus NOTIFY navigationChanged)
    Q_PROPERTY(QVariantList allPages READ allPages NOTIFY navigationChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY currentPageChanged)

public:
    explicit NavigationManager(AccessControl *accessControl = nullptr,
                               QObject *parent = nullptr);

    QString currentPageId() const { return m_currentPageId; }
    QVariantMap currentPageInfo() const;
    QVariantList primaryPages() const { return m_primaryPages; }
    QVariantList groupedMenus() const { return m_groupedMenus; }
    QVariantList allPages() const { return m_allPages; }
    bool canGoBack() const { return !m_history.isEmpty(); }

    Q_INVOKABLE void navigateTo(const QString &pageId);
    Q_INVOKABLE void goBack();
    Q_INVOKABLE void resetToDashboard();
    Q_INVOKABLE bool isGroupActive(const QString &groupId) const;
    Q_INVOKABLE bool canAccessPage(const QString &pageId) const;
    Q_INVOKABLE QVariantMap pageInfoById(const QString &pageId) const;

signals:
    void currentPageChanged(const QString &pageId);
    void navigationChanged();
    void accessDenied(const QString &pageId, const QString &pageTitle, const QString &role);

private:
    void buildNavigationCatalog();
    void rebuildFilteredMenus();

    AccessControl *m_accessControl = nullptr;
    QString m_currentPageId = QStringLiteral("dashboard");
    QStringList m_history;
    QVariantList m_catalogPages;
    QVariantList m_allPages;
    QVariantList m_primaryPages;
    QVariantList m_groupedMenus;
    QHash<QString, QVariantMap> m_pageLookup;
};
