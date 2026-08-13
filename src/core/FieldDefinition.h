#ifndef SKYFIRE_DB_EDITOR_FIELD_DEFINITION_H
#define SKYFIRE_DB_EDITOR_FIELD_DEFINITION_H

#include <QString>

enum class FieldType
{
    Integer,
    Float,
    String
};

struct FieldDefinition
{
    QString name;
    FieldType type = FieldType::Integer;
    QString tooltip;
    QString group;
    QString optionGroup;
    QString flagGroup;
    QString entityRef;
    QString wikiHint;
    bool readOnly = false;
    bool primaryKey = false;
};

#endif
