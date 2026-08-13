#ifndef SKYFIRE_DB_EDITOR_UNUSED_GUID_FINDER_H
#define SKYFIRE_DB_EDITOR_UNUSED_GUID_FINDER_H

#include "DatabaseConnection.h"

#include <QString>
#include <QStringList>
#include <QVector>

enum class SpawnGuidTable
{
    Creature,
    Gameobject
};

struct GuidTableStats
{
    quint32 minGuid = 0;
    quint32 maxGuid = 0;
    int rowCount = 0;
    quint32 suggestedNext = 0;
};

struct UnusedGuidSearchOptions
{
    SpawnGuidTable table = SpawnGuidTable::Creature;
    quint32 startGuid = 0;
    int count = 1;
    bool fillGaps = true;
    bool strictCheck = true;
};

class UnusedGuidFinder
{
public:
    static QStringList guidTablesFor(SpawnGuidTable table, bool strictCheck);
    static quint32 defaultStartGuid(SpawnGuidTable table);

    static GuidTableStats tableStats(DatabaseConnection* connection, SpawnGuidTable table, QString* errorMessage);
    static QVector<quint32> findUnusedGuids(
        DatabaseConnection* connection,
        const UnusedGuidSearchOptions& options,
        QString* errorMessage);
};

#endif
