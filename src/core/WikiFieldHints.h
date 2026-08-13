#ifndef SKYFIRE_DB_EDITOR_WIKI_FIELD_HINTS_H
#define SKYFIRE_DB_EDITOR_WIKI_FIELD_HINTS_H

#include "FieldDefinition.h"

#include <QString>
#include <QVector>

class WikiFieldHints
{
public:
    static QString wowheadEntityHint(const QString& entityRef);
    static QString flagGroupHint(const QString& flagGroup);
    static QString columnHint(const QString& tableName, const QString& columnName);
    static void applyToFields(const QString& tableName, QVector<FieldDefinition>& fields);
};

#endif
