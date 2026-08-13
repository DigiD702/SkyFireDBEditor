#ifndef SKYFIRE_DB_EDITOR_SMART_SCRIPT_COMMENT_H
#define SKYFIRE_DB_EDITOR_SMART_SCRIPT_COMMENT_H

#include "core/DatabaseConnection.h"

class SmartScriptComment
{
public:
    static QString generate(const DatabaseRow& row);
};

#endif
