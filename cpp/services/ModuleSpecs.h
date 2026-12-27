#pragma once
#include <QList>
#include <QString>
#include <QStringList>

/**
 * One screen. Role letters: A admin, R receptionist, D doctor, N nurse,
 * L lab technician, P pharmacist, C accountant. They mirror the RLS policies.
 * Field: "column|Label|type" (a trailing * on the label means required).
 * Action: "Label|roles|allowed statuses|column=value"  or  "Label|roles|statuses|+childView:foreignKey".
 */
struct ViewSpec {
    QString id, page, title, table, select, order;
    QStringList columns;            // "Heading=json.path"
    QString readRoles, createRoles, editRoles;
    QStringList fields, editFields, actions, statuses;
};

const QList<ViewSpec> &viewSpecs();
const ViewSpec *findView(const QString &id);
