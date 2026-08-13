#include "EntitySearchQueries.h"

#include "DatabaseConnection.h"

namespace
{
QString numericLookup(const QString& table, const QString& idColumn, const QString& nameColumn, int id)
{
    return QStringLiteral("SELECT `%1`, `%2` FROM `%3` WHERE `%1` = %4 LIMIT 1")
        .arg(idColumn, nameColumn, table)
        .arg(id);
}

QString textLookup(
    const DatabaseConnection* connection,
    const QString& table,
    const QString& idColumn,
    const QString& nameColumn,
    const QString& filter)
{
    return QStringLiteral("SELECT `%1`, `%2` FROM `%3` WHERE `%2` LIKE '%%%4%%' ORDER BY `%1` LIMIT 50")
        .arg(idColumn, nameColumn, table, connection->escapeString(filter));
}

QString textContentSearch(
    const DatabaseConnection* connection,
    const QString& table,
    const QString& idColumn,
    const QString& previewColumn,
    const QString& filter)
{
    if (filter.isEmpty())
        return EntitySearchQueries::listingWithPreview(table, idColumn, previewColumn);

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
    {
        return QStringLiteral("SELECT `%1`, LEFT(`%2`, 80) AS name FROM `%3` WHERE `%1` = %4 LIMIT 1")
            .arg(idColumn, previewColumn, table)
            .arg(numericFilter);
    }

    return QStringLiteral(
               "SELECT `%1`, LEFT(`%2`, 80) AS name FROM `%3` "
               "WHERE CAST(`%1` AS CHAR) LIKE '%%%4%%' OR `%2` LIKE '%%%4%%' "
               "ORDER BY `%1` LIMIT 50")
        .arg(idColumn, previewColumn, table, connection->escapeString(filter));
}
} // namespace

QString EntitySearchQueries::listing(
    const QString& table,
    const QString& idColumn,
    const QString& nameColumn,
    int limit)
{
    return QStringLiteral("SELECT `%1`, `%2` FROM `%3` ORDER BY `%1` LIMIT %4")
        .arg(idColumn, nameColumn, table)
        .arg(limit);
}

QString EntitySearchQueries::listingWithPreview(
    const QString& table,
    const QString& idColumn,
    const QString& previewColumn,
    int limit)
{
    return QStringLiteral("SELECT `%1`, LEFT(`%2`, 80) AS name FROM `%3` ORDER BY `%1` LIMIT %4")
        .arg(idColumn, previewColumn, table)
        .arg(limit);
}

QString EntitySearchQueries::creature(const DatabaseConnection* connection, const QString& filter)
{
    if (filter.isEmpty())
        return listing(QStringLiteral("creature_template"), QStringLiteral("entry"), QStringLiteral("name"));

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
        return numericLookup(QStringLiteral("creature_template"), QStringLiteral("entry"), QStringLiteral("name"), numericFilter);

    return textLookup(connection, QStringLiteral("creature_template"), QStringLiteral("entry"), QStringLiteral("name"), filter);
}

QString EntitySearchQueries::item(const DatabaseConnection* connection, const QString& filter)
{
    if (filter.isEmpty())
        return listing(QStringLiteral("item_template"), QStringLiteral("entry"), QStringLiteral("name"));

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
        return numericLookup(QStringLiteral("item_template"), QStringLiteral("entry"), QStringLiteral("name"), numericFilter);

    return textLookup(connection, QStringLiteral("item_template"), QStringLiteral("entry"), QStringLiteral("name"), filter);
}

QString EntitySearchQueries::quest(const DatabaseConnection* connection, const QString& filter)
{
    if (filter.isEmpty())
        return listing(QStringLiteral("quest_template"), QStringLiteral("Id"), QStringLiteral("Title"));

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
        return numericLookup(QStringLiteral("quest_template"), QStringLiteral("Id"), QStringLiteral("Title"), numericFilter);

    return textLookup(connection, QStringLiteral("quest_template"), QStringLiteral("Id"), QStringLiteral("Title"), filter);
}

QString EntitySearchQueries::gameobject(const DatabaseConnection* connection, const QString& filter)
{
    if (filter.isEmpty())
        return listing(QStringLiteral("gameobject_template"), QStringLiteral("entry"), QStringLiteral("name"));

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
        return numericLookup(QStringLiteral("gameobject_template"), QStringLiteral("entry"), QStringLiteral("name"), numericFilter);

    return textLookup(connection, QStringLiteral("gameobject_template"), QStringLiteral("entry"), QStringLiteral("name"), filter);
}

QString EntitySearchQueries::lootTemplate(const DatabaseConnection* connection, const QString& tableName, const QString& filter)
{
    if (filter.isEmpty())
    {
        return QStringLiteral(
                   "SELECT lt.entry, CONCAT(COUNT(*), ' loot rows') AS name "
                   "FROM `%1` lt "
                   "GROUP BY lt.entry "
                   "ORDER BY lt.entry "
                   "LIMIT %2")
            .arg(tableName)
            .arg(DefaultListingLimit);
    }

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
    {
        return QStringLiteral(
                   "SELECT lt.entry, CONCAT(COUNT(*), ' loot rows') AS name "
                   "FROM `%1` lt "
                   "WHERE lt.entry = %2 "
                   "GROUP BY lt.entry "
                   "LIMIT 1")
            .arg(tableName)
            .arg(numericFilter);
    }

    return QStringLiteral(
               "SELECT lt.entry, CONCAT(COUNT(*), ' loot rows') AS name "
               "FROM `%1` lt "
               "WHERE CAST(lt.entry AS CHAR) LIKE '%%%2%%' "
               "GROUP BY lt.entry "
               "ORDER BY lt.entry "
               "LIMIT %3")
        .arg(tableName, connection->escapeString(filter))
        .arg(DefaultListingLimit);
}

QString EntitySearchQueries::referenceLoot(const DatabaseConnection* connection, const QString& filter)
{
    return lootTemplate(connection, QStringLiteral("reference_loot_template"), filter);
}

QString EntitySearchQueries::skyfireString(const DatabaseConnection* connection, const QString& filter)
{
    return textContentSearch(
        connection,
        QStringLiteral("skyfire_string"),
        QStringLiteral("entry"),
        QStringLiteral("content_default"),
        filter);
}

QString EntitySearchQueries::npcText(const DatabaseConnection* connection, const QString& filter)
{
    return textContentSearch(
        connection,
        QStringLiteral("npc_text"),
        QStringLiteral("ID"),
        QStringLiteral("text0_0"),
        filter);
}

QString EntitySearchQueries::pageText(const DatabaseConnection* connection, const QString& filter)
{
    return textContentSearch(
        connection,
        QStringLiteral("page_text"),
        QStringLiteral("entry"),
        QStringLiteral("text"),
        filter);
}

QString EntitySearchQueries::spellDbc(const DatabaseConnection* connection, const QString& filter)
{
    if (filter.isEmpty())
        return listingWithPreview(QStringLiteral("spell_dbc"), QStringLiteral("Id"), QStringLiteral("Comment"));

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
    {
        return QStringLiteral(
                   "SELECT Id, LEFT(Comment, 80) AS name FROM spell_dbc WHERE Id = %1 "
                   "UNION ALL "
                   "SELECT %1 AS Id, '(create new override)' AS name "
                   "WHERE NOT EXISTS (SELECT 1 FROM spell_dbc WHERE Id = %1) "
                   "LIMIT 1")
            .arg(numericFilter);
    }

    return QStringLiteral(
               "SELECT Id, LEFT(Comment, 80) AS name FROM spell_dbc "
               "WHERE CAST(Id AS CHAR) LIKE '%%%1%%' OR Comment LIKE '%%%1%%' "
               "ORDER BY Id LIMIT %2")
        .arg(connection->escapeString(filter))
        .arg(DefaultListingLimit);
}

QString EntitySearchQueries::gameTele(const DatabaseConnection* connection, const QString& filter)
{
    if (filter.isEmpty())
        return listing(QStringLiteral("game_tele"), QStringLiteral("id"), QStringLiteral("name"));

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
        return numericLookup(QStringLiteral("game_tele"), QStringLiteral("id"), QStringLiteral("name"), numericFilter);

    return textLookup(connection, QStringLiteral("game_tele"), QStringLiteral("id"), QStringLiteral("name"), filter);
}

QString EntitySearchQueries::waypointDataPath(const DatabaseConnection* connection, const QString& filter)
{
    if (filter.isEmpty())
    {
        return QStringLiteral(
            "SELECT id AS entry, CONCAT(COUNT(*), ' points') AS name "
            "FROM waypoint_data GROUP BY id ORDER BY id LIMIT %1")
            .arg(DefaultListingLimit);
    }

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
    {
        return QStringLiteral(
                   "SELECT id AS entry, CONCAT(COUNT(*), ' points') AS name "
                   "FROM waypoint_data WHERE id = %1 GROUP BY id LIMIT 1")
            .arg(numericFilter);
    }

    return QStringLiteral(
               "SELECT id AS entry, CONCAT(COUNT(*), ' points') AS name "
               "FROM waypoint_data WHERE CAST(id AS CHAR) LIKE '%%%1%%' "
               "GROUP BY id ORDER BY id LIMIT 50")
        .arg(connection->escapeString(filter));
}

QString EntitySearchQueries::smartAiWaypointPath(const DatabaseConnection* connection, const QString& filter)
{
    if (filter.isEmpty())
    {
        return QStringLiteral(
            "SELECT entry, CONCAT(COUNT(*), ' points', "
            "IFNULL(CONCAT(' — ', LEFT(MAX(point_comment), 40)), '')) AS name "
            "FROM waypoints GROUP BY entry ORDER BY entry LIMIT %1")
            .arg(DefaultListingLimit);
    }

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
    {
        return QStringLiteral(
                   "SELECT entry, CONCAT(COUNT(*), ' points', "
                   "IFNULL(CONCAT(' — ', LEFT(MAX(point_comment), 40)), '')) AS name "
                   "FROM waypoints WHERE entry = %1 GROUP BY entry LIMIT 1")
            .arg(numericFilter);
    }

    return QStringLiteral(
               "SELECT entry, CONCAT(COUNT(*), ' points', "
               "IFNULL(CONCAT(' — ', LEFT(MAX(point_comment), 40)), '')) AS name "
               "FROM waypoints WHERE CAST(entry AS CHAR) LIKE '%%%1%%' "
               "OR point_comment LIKE '%%%1%%' "
               "GROUP BY entry ORDER BY entry LIMIT 50")
        .arg(connection->escapeString(filter));
}

QString EntitySearchQueries::waypointScriptId(const DatabaseConnection* connection, const QString& filter)
{
    if (filter.isEmpty())
    {
        return QStringLiteral(
            "SELECT id AS entry, CONCAT(COUNT(*), ' commands') AS name "
            "FROM waypoint_scripts GROUP BY id ORDER BY id LIMIT %1")
            .arg(DefaultListingLimit);
    }

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
    {
        return QStringLiteral(
                   "SELECT id AS entry, CONCAT(COUNT(*), ' commands') AS name "
                   "FROM waypoint_scripts WHERE id = %1 GROUP BY id LIMIT 1")
            .arg(numericFilter);
    }

    return QStringLiteral(
               "SELECT id AS entry, CONCAT(COUNT(*), ' commands') AS name "
               "FROM waypoint_scripts WHERE CAST(id AS CHAR) LIKE '%%%1%%' "
               "GROUP BY id ORDER BY id LIMIT 50")
        .arg(connection->escapeString(filter));
}
