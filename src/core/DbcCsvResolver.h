#ifndef SKYFIRE_DB_EDITOR_DBC_CSV_RESOLVER_H
#define SKYFIRE_DB_EDITOR_DBC_CSV_RESOLVER_H

#include <QString>

class DbcCsvResolver
{
public:
    static QString spellName(int spellId);
    [[nodiscard]] static QString spellCsvPath();

private:
    static void ensureSpellIndexLoaded();
    [[nodiscard]] static QString findDbcFile(const QString& fileName);
    [[nodiscard]] static bool parseIdAndName(const QString& line, int* id, QString* name);
};

#endif
