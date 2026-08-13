#ifndef SKYFIRE_DB_EDITOR_SMART_AI_OPTIONS_H
#define SKYFIRE_DB_EDITOR_SMART_AI_OPTIONS_H

#include "StaticFieldOptions.h"

class SmartAiOptions
{
public:
    static QVector<FieldOption> eventOptions();
    static QVector<FieldOption> actionOptions();
    static QVector<FieldOption> targetOptions();
    static QVector<FieldOption> labelForValue(const QString& group, int value);
};

#endif
