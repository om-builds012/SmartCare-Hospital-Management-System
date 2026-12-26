#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

/**
 * @brief Manages top horizontal navigation across all 14 SmartCare modules.
 *
 * Keeps page metadata, active route, parent dropdown group highlighting,
 * and back navigation history centralized in C++ instead of hardcoded across QML files.
 */
class NavigationManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString currentPageId READ currentPageId NOTIFY currentPageChanged)
    Q_PROPERTY(QVariantMap currentPageInfo READ currentPageInfo NOTIFY currentPageChanged)
    Q_PROPERTY(QVariantList primaryPages READ primaryPages CONSTANT)
    Q_PROPERTY(QVariantList groupedMenus READ groupedMenus CONSTANT)
    Q_PROPERTY(QVariantList allPages READ allPages CONSTANT)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY currentPageChanged)

public:
    explicit NavigationManager(QObject *parent = nullptr);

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
    Q_INVOKABLE QVariantMap pageInfoById(const QString &pageId) const;

signals:
    void currentPageChanged(const QString &pageId);

private:
    void buildNavigationCatalog();

    QString m_currentPageId = QStringLiteral("dashboard");
    QStringList m_history;
    QVariantList m_allPages;
    QVariantList m_primaryPages;
    QVariantList m_groupedMenus;
    QHash<QString, QVariantMap> m_pageLookup;
};
