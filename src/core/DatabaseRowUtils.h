#ifndef SKYFIRE_DB_EDITOR_DATABASE_ROW_UTILS_H
#define SKYFIRE_DB_EDITOR_DATABASE_ROW_UTILS_H

#include "DatabaseConnection.h"

#include <QStringList>
#include <QVector>

namespace DatabaseRowUtils
{
bool valuesEqual(const QVariant& left, const QVariant& right);
bool rowsEqual(const DatabaseRow& left, const DatabaseRow& right);
bool rowVectorsEqual(const QVector<DatabaseRow>& left, const QVector<DatabaseRow>& right);
QVariant valueForColumn(const DatabaseRow& row, const QString& columnName);
DatabaseRow canonicalizeRow(const DatabaseRow& row, const QStringList& columnNames);
} // namespace DatabaseRowUtils

#endif
