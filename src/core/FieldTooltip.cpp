#include "FieldTooltip.h"

QString FieldTooltip::build(const FieldDefinition& field)
{
    QString tooltip = field.tooltip;
    if (!field.wikiHint.isEmpty())
    {
        if (!tooltip.isEmpty())
            tooltip += QStringLiteral("\n\n");
        tooltip += field.wikiHint;
    }
    return tooltip;
}
