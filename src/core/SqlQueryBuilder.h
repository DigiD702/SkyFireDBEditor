#ifndef SKYFIRE_DB_EDITOR_SQL_QUERY_BUILDER_H
#define SKYFIRE_DB_EDITOR_SQL_QUERY_BUILDER_H

#include "DatabaseConnection.h"
#include "FieldDefinition.h"

#include <QString>
#include <QStringList>
#include <QVector>

class SqlQueryBuilder
{
public:
    static QString buildDiffUpdate(
        const QString& table,
        const QString& idColumn,
        const QVariant& idValue,
        const DatabaseRow& original,
        const DatabaseRow& current,
        const DatabaseConnection* connection);

    static QString buildDiffUpdateWithKeys(
        const QString& table,
        const DatabaseRow& keyColumns,
        const DatabaseRow& original,
        const DatabaseRow& current,
        const DatabaseConnection* connection);

    static QString buildFullInsert(
        const QString& table,
        const DatabaseRow& row,
        const DatabaseConnection* connection,
        const QStringList& preferredColumnOrder = QStringList());

    static QString buildFullReplace(
        const QString& table,
        const QString& idColumn,
        const QVariant& idValue,
        const DatabaseRow& row,
        const DatabaseConnection* connection,
        const QStringList& preferredColumnOrder = QStringList());

    static QString formatValue(const QVariant& value, const DatabaseConnection* connection);

    static QStringList buildColumnOrder(const DatabaseRow& row, const QStringList& preferredOrder);

    static QStringList columnOrderFromFields(
        const DatabaseRow& row,
        const QVector<FieldDefinition>& fields,
        bool includeReadOnly = false,
        bool includeDisplaySuffixFields = false);
};

#endif
