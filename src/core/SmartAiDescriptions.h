#ifndef SKYFIRE_DB_EDITOR_SMART_AI_DESCRIPTIONS_H
#define SKYFIRE_DB_EDITOR_SMART_AI_DESCRIPTIONS_H

#include <QString>

class SmartAiDescriptions
{
public:
    static QString eventDescription(int eventType);
    static QString actionDescription(int actionType);
    static QString targetDescription(int targetType);
};

#endif
