#ifndef SKYFIRE_DB_EDITOR_ENTITY_SEARCH_QUERIES_H
#define SKYFIRE_DB_EDITOR_ENTITY_SEARCH_QUERIES_H

#include <QString>

class DatabaseConnection;

class EntitySearchQueries
{
public:
    static constexpr int DefaultListingLimit = 50;

    static QString listing(
        const QString& table,
        const QString& idColumn,
        const QString& nameColumn,
        int limit = DefaultListingLimit);
    static QString listingWithPreview(
        const QString& table,
        const QString& idColumn,
        const QString& previewColumn,
        int limit = DefaultListingLimit);

    static QString creature(const DatabaseConnection* connection, const QString& filter);
    static QString item(const DatabaseConnection* connection, const QString& filter);
    static QString quest(const DatabaseConnection* connection, const QString& filter);
    static QString gameobject(const DatabaseConnection* connection, const QString& filter);
    static QString referenceLoot(const DatabaseConnection* connection, const QString& filter);
    static QString lootTemplate(const DatabaseConnection* connection, const QString& tableName, const QString& filter);
    static QString skyfireString(const DatabaseConnection* connection, const QString& filter);
    static QString npcText(const DatabaseConnection* connection, const QString& filter);
    static QString pageText(const DatabaseConnection* connection, const QString& filter);
    static QString spellDbc(const DatabaseConnection* connection, const QString& filter);
    static QString gameTele(const DatabaseConnection* connection, const QString& filter);
    static QString waypointDataPath(const DatabaseConnection* connection, const QString& filter);
    static QString smartAiWaypointPath(const DatabaseConnection* connection, const QString& filter);
    static QString waypointScriptId(const DatabaseConnection* connection, const QString& filter);
};

#endif
