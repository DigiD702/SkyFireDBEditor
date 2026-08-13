#include "UnusedGuidFinder.h"

#include <algorithm>

namespace
{
QString mainTableFor(SpawnGuidTable table)
{
    return table == SpawnGuidTable::Creature ? QStringLiteral("creature") : QStringLiteral("gameobject");
}

quint32 toUInt(const QVariant& value)
{
    return value.toUInt();
}
} // namespace

QStringList UnusedGuidFinder::guidTablesFor(SpawnGuidTable table, bool strictCheck)
{
    if (table == SpawnGuidTable::Creature)
    {
        QStringList tables = {QStringLiteral("creature")};
        if (!strictCheck)
            return tables;

        tables << QStringLiteral("creature_addon")
               << QStringLiteral("creature_transport")
               << QStringLiteral("game_event_creature")
               << QStringLiteral("game_event_model_equip")
               << QStringLiteral("game_event_npc_vendor")
               << QStringLiteral("game_event_npcflag")
               << QStringLiteral("pool_creature")
               << QStringLiteral("vehicle_accessory")
               << QStringLiteral("waypoint_scripts");
        return tables;
    }

    QStringList tables = {QStringLiteral("gameobject")};
    if (!strictCheck)
        return tables;

    tables << QStringLiteral("game_event_gameobject") << QStringLiteral("pool_gameobject");
    return tables;
}

quint32 UnusedGuidFinder::defaultStartGuid(SpawnGuidTable table)
{
    return table == SpawnGuidTable::Creature ? 100000u : 200000u;
}

GuidTableStats UnusedGuidFinder::tableStats(DatabaseConnection* connection, SpawnGuidTable table, QString* errorMessage)
{
    GuidTableStats stats;
    if (!connection || !connection->isConnected())
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Not connected to a database.");
        return stats;
    }

    const QString mainTable = mainTableFor(table);
    const DatabaseResult result = connection->query(
        QStringLiteral("SELECT MIN(guid) AS min_guid, MAX(guid) AS max_guid, COUNT(*) AS row_count FROM `%1`")
            .arg(mainTable),
        errorMessage);

    if (result.isEmpty())
        return stats;

    const DatabaseRow& row = result.first();
    stats.minGuid = toUInt(row.value(QStringLiteral("min_guid")));
    stats.maxGuid = toUInt(row.value(QStringLiteral("max_guid")));
    stats.rowCount = row.value(QStringLiteral("row_count")).toInt();
    stats.suggestedNext = stats.maxGuid > 0 ? stats.maxGuid + 1 : defaultStartGuid(table);
    return stats;
}

QVector<quint32> UnusedGuidFinder::findUnusedGuids(
    DatabaseConnection* connection,
    const UnusedGuidSearchOptions& options,
    QString* errorMessage)
{
    QVector<quint32> freeGuids;
    if (!connection || !connection->isConnected())
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Not connected to a database.");
        return freeGuids;
    }

    if (options.count <= 0)
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Count must be at least 1.");
        return freeGuids;
    }

    const QStringList tables = guidTablesFor(options.table, options.strictCheck);
    QStringList unionParts;
    unionParts.reserve(tables.size());
    for (const QString& table : tables)
    {
        unionParts << QStringLiteral("SELECT guid FROM `%1` WHERE guid >= %2").arg(table).arg(options.startGuid);
    }

    QString localError;
    const DatabaseResult usedRows = connection->query(unionParts.join(QStringLiteral(" UNION ")), &localError);
    if (!localError.isEmpty())
    {
        if (errorMessage)
            *errorMessage = localError;
        return freeGuids;
    }

    QVector<quint32> usedGuids;
    usedGuids.reserve(usedRows.size());
    for (const DatabaseRow& row : usedRows)
        usedGuids.append(toUInt(row.value(QStringLiteral("guid"))));

    std::sort(usedGuids.begin(), usedGuids.end());
    usedGuids.erase(std::unique(usedGuids.begin(), usedGuids.end()), usedGuids.end());

    quint32 candidate = options.startGuid;
    if (!options.fillGaps)
    {
        for (quint32 guid : usedGuids)
        {
            if (guid >= candidate)
                candidate = guid + 1;
        }
    }

    int usedIndex = 0;
    while (freeGuids.size() < options.count)
    {
        while (usedIndex < usedGuids.size() && usedGuids[usedIndex] < candidate)
            ++usedIndex;

        if (usedIndex < usedGuids.size() && usedGuids[usedIndex] == candidate)
        {
            candidate = usedGuids[usedIndex] + 1;
            ++usedIndex;
            continue;
        }

        freeGuids.append(candidate);
        ++candidate;
    }

    return freeGuids;
}
