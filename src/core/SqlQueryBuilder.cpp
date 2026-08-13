#include "SqlQueryBuilder.h"

#include <QRegularExpression>
#include <QSet>

QStringList SqlQueryBuilder::buildColumnOrder(const DatabaseRow& row, const QStringList& preferredOrder)
{
    QStringList columns;
    QSet<QString> seen;

    for (const QString& column : preferredOrder)
    {
        if (!row.contains(column) || seen.contains(column))
            continue;

        columns << column;
        seen.insert(column);
    }

    for (auto it = row.constBegin(); it != row.constEnd(); ++it)
    {
        if (seen.contains(it.key()))
            continue;

        columns << it.key();
        seen.insert(it.key());
    }

    return columns;
}

QStringList SqlQueryBuilder::columnOrderFromFields(
    const DatabaseRow& row,
    const QVector<FieldDefinition>& fields,
    bool includeReadOnly,
    bool includeDisplaySuffixFields)
{
    QStringList preferred;
    preferred.reserve(fields.size());

    for (const FieldDefinition& field : fields)
    {
        if (!includeReadOnly && field.readOnly)
            continue;
        if (!includeDisplaySuffixFields
            && (field.name.endsWith(QStringLiteral("_preview")) || field.name.endsWith(QStringLiteral("_name"))))
        {
            continue;
        }

        preferred << field.name;
    }

    return buildColumnOrder(row, preferred);
}

QString SqlQueryBuilder::formatValue(const QVariant& value, const DatabaseConnection* connection)
{
    if (!value.isValid() || value.isNull())
        return QStringLiteral("NULL");

    switch (value.metaType().id())
    {
        case QMetaType::Bool:
            return value.toBool() ? QStringLiteral("1") : QStringLiteral("0");
        case QMetaType::Int:
        case QMetaType::UInt:
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            return QString::number(value.toLongLong());
        case QMetaType::Double:
            return QString::number(value.toDouble(), 'f', 6).remove(QRegularExpression("\\.?0+$"));
        default:
            break;
    }

    const QString stringValue = value.toString();
    if (connection)
        return QStringLiteral("'%1'").arg(connection->escapeString(stringValue));
    return QStringLiteral("'%1'").arg(stringValue);
}

QString SqlQueryBuilder::buildDiffUpdate(
    const QString& table,
    const QString& idColumn,
    const QVariant& idValue,
    const DatabaseRow& original,
    const DatabaseRow& current,
    const DatabaseConnection* connection)
{
    QStringList setClauses;
    for (auto it = current.constBegin(); it != current.constEnd(); ++it)
    {
        if (it.key() == idColumn)
            continue;

        const QVariant originalValue = original.value(it.key());
        if (originalValue == it.value())
            continue;

        setClauses << QStringLiteral("`%1` = %2").arg(it.key(), formatValue(it.value(), connection));
    }

    if (setClauses.isEmpty())
        return QString();

    return QStringLiteral("UPDATE `%1` SET %2 WHERE `%3` = %4;")
        .arg(table, setClauses.join(QStringLiteral(", ")), idColumn, formatValue(idValue, connection));
}

QString SqlQueryBuilder::buildDiffUpdateWithKeys(
    const QString& table,
    const DatabaseRow& keyColumns,
    const DatabaseRow& original,
    const DatabaseRow& current,
    const DatabaseConnection* connection)
{
    QStringList setClauses;
    for (auto it = current.constBegin(); it != current.constEnd(); ++it)
    {
        if (keyColumns.contains(it.key()))
            continue;

        const QVariant originalValue = original.value(it.key());
        if (originalValue == it.value())
            continue;

        setClauses << QStringLiteral("`%1` = %2").arg(it.key(), formatValue(it.value(), connection));
    }

    if (setClauses.isEmpty())
        return QString();

    QStringList whereClauses;
    for (auto it = keyColumns.constBegin(); it != keyColumns.constEnd(); ++it)
        whereClauses << QStringLiteral("`%1` = %2").arg(it.key(), formatValue(it.value(), connection));

    return QStringLiteral("UPDATE `%1` SET %2 WHERE %3;")
        .arg(table, setClauses.join(QStringLiteral(", ")), whereClauses.join(QStringLiteral(" AND ")));
}

QString SqlQueryBuilder::buildFullInsert(
    const QString& table,
    const DatabaseRow& row,
    const DatabaseConnection* connection,
    const QStringList& preferredColumnOrder)
{
    const QStringList columns = buildColumnOrder(row, preferredColumnOrder);
    QStringList values;
    values.reserve(columns.size());

    for (const QString& column : columns)
        values << formatValue(row.value(column), connection);

    QStringList quotedColumns;
    quotedColumns.reserve(columns.size());
    for (const QString& column : columns)
        quotedColumns << QStringLiteral("`%1`").arg(column);

    return QStringLiteral("INSERT INTO `%1` (%2) VALUES (%3);")
        .arg(table, quotedColumns.join(QStringLiteral(", ")), values.join(QStringLiteral(", ")));
}

QString SqlQueryBuilder::buildFullReplace(
    const QString& table,
    const QString& idColumn,
    const QVariant& idValue,
    const DatabaseRow& row,
    const DatabaseConnection* connection,
    const QStringList& preferredColumnOrder)
{
    const QString deleteQuery = QStringLiteral("DELETE FROM `%1` WHERE `%2` = %3;")
        .arg(table, idColumn, formatValue(idValue, connection));
    return deleteQuery + QStringLiteral("\n") + buildFullInsert(table, row, connection, preferredColumnOrder);
}
