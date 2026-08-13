#include "DbcCsvResolver.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QTextStream>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif

namespace
{
QHash<int, QString>& spellNameIndex()
{
    static QHash<int, QString> index;
    return index;
}

bool& spellIndexLoadedFlag()
{
    static bool loaded = false;
    return loaded;
}
} // namespace

QString DbcCsvResolver::findDbcFile(const QString& fileName)
{
    QDir dir(QCoreApplication::applicationDirPath());
    for (int depth = 0; depth < 10; ++depth)
    {
        const QString candidate = dir.filePath(QStringLiteral("dbc_export/%1").arg(fileName));
        if (QFile::exists(candidate))
            return QDir::cleanPath(candidate);

        if (!dir.cdUp())
            break;
    }

    return {};
}

QString DbcCsvResolver::spellCsvPath()
{
    return findDbcFile(QStringLiteral("Spell.csv"));
}

bool DbcCsvResolver::parseIdAndName(const QString& line, int* id, QString* name)
{
    if (!id || !name || line.isEmpty() || line.front() != QLatin1Char('"'))
        return false;

    const int firstQuoteEnd = line.indexOf(QLatin1Char('"'), 1);
    if (firstQuoteEnd < 0)
        return false;

    bool ok = false;
    *id = line.mid(1, firstQuoteEnd - 1).toInt(&ok);
    if (!ok || *id <= 0)
        return false;

    int index = firstQuoteEnd + 1;
    if (index >= line.size() || line.at(index) != QLatin1Char(','))
        return false;
    ++index;

    if (index >= line.size() || line.at(index) != QLatin1Char('"'))
        return false;
    ++index;

    const int secondQuoteEnd = line.indexOf(QLatin1Char('"'), index);
    if (secondQuoteEnd < 0)
        return false;

    *name = line.mid(index, secondQuoteEnd - index);
    return true;
}

void DbcCsvResolver::ensureSpellIndexLoaded()
{
    if (spellIndexLoadedFlag())
        return;

    spellIndexLoadedFlag() = true;

    const QString path = spellCsvPath();
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QTextStream stream(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    stream.setEncoding(QStringConverter::Utf8);
#endif
    stream.readLine();

    QHash<int, QString>& index = spellNameIndex();
    while (!stream.atEnd())
    {
        const QString line = stream.readLine();
        int spellId = 0;
        QString name;
        if (!parseIdAndName(line, &spellId, &name))
            continue;

        if (!name.isEmpty())
            index.insert(spellId, name);
    }
}

QString DbcCsvResolver::spellName(int spellId)
{
    if (spellId <= 0)
        return {};

    ensureSpellIndexLoaded();
    return spellNameIndex().value(spellId);
}
