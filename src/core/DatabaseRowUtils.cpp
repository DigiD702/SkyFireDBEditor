#include "DatabaseRowUtils.h"

#include <QSet>
#include <QtMath>

namespace DatabaseRowUtils
{
namespace
{
bool isNumericType(int typeId)
{
    return typeId == QMetaType::Int
        || typeId == QMetaType::UInt
        || typeId == QMetaType::LongLong
        || typeId == QMetaType::ULongLong
        || typeId == QMetaType::Double
        || typeId == QMetaType::Float;
}

bool isEffectivelyEmpty(const QVariant& value)
{
    return !value.isValid() || value.isNull() || (value.metaType().id() == QMetaType::QString && value.toString().isEmpty());
}
} // namespace

bool valuesEqual(const QVariant& left, const QVariant& right)
{
    if (left == right)
        return true;

    if (isEffectivelyEmpty(left) && isEffectivelyEmpty(right))
        return true;

    if (isNumericType(left.metaType().id()) && isNumericType(right.metaType().id()))
    {
        const double leftValue = left.toDouble();
        const double rightValue = right.toDouble();
        if (qIsNaN(leftValue) && qIsNaN(rightValue))
            return true;
        return qAbs(leftValue - rightValue) < 0.000001;
    }

    return left.toString() == right.toString();
}

bool rowsEqual(const DatabaseRow& left, const DatabaseRow& right)
{
    QSet<QString> keys;
    for (auto it = left.constBegin(); it != left.constEnd(); ++it)
        keys.insert(it.key());
    for (auto it = right.constBegin(); it != right.constEnd(); ++it)
        keys.insert(it.key());

    for (const QString& key : keys)
    {
        if (!valuesEqual(left.value(key), right.value(key)))
            return false;
    }

    return true;
}

bool rowVectorsEqual(const QVector<DatabaseRow>& left, const QVector<DatabaseRow>& right)
{
    if (left.size() != right.size())
        return false;

    for (int index = 0; index < left.size(); ++index)
    {
        if (!rowsEqual(left.at(index), right.at(index)))
            return false;
    }

    return true;
}

QVariant valueForColumn(const DatabaseRow& row, const QString& columnName)
{
    if (row.contains(columnName))
        return row.value(columnName);

    for (auto it = row.constBegin(); it != row.constEnd(); ++it)
    {
        if (it.key().compare(columnName, Qt::CaseInsensitive) == 0)
            return it.value();
    }

    return {};
}

DatabaseRow canonicalizeRow(const DatabaseRow& row, const QStringList& columnNames)
{
    DatabaseRow canonical;
    for (const QString& columnName : columnNames)
    {
        const QVariant value = valueForColumn(row, columnName);
        if (value.isValid())
            canonical.insert(columnName, value);
    }

    for (const QString& key : row.keys())
    {
        if (!canonical.contains(key))
            canonical.insert(key, row.value(key));
    }

    return canonical;
}
} // namespace DatabaseRowUtils
