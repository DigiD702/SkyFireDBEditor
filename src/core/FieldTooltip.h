#ifndef SKYFIRE_DB_EDITOR_FIELD_TOOLTIP_H
#define SKYFIRE_DB_EDITOR_FIELD_TOOLTIP_H

#include "FieldDefinition.h"

#include <QString>

class FieldTooltip
{
public:
    static QString build(const FieldDefinition& field);
};

#endif
