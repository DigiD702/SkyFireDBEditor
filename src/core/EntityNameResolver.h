#ifndef SKYFIRE_DB_EDITOR_ENTITY_NAME_RESOLVER_H
#define SKYFIRE_DB_EDITOR_ENTITY_NAME_RESOLVER_H

#include "DatabaseConnection.h"

#include <QString>

class EntityNameResolver
{
public:
    static QString resolve(DatabaseConnection* connection, const QString& entityRef, int id);
    static QString wowheadUrl(const QString& entityRef, int id);
    static QString formatPreview(DatabaseConnection* connection, const QString& entityRef, int id);
};

#endif
