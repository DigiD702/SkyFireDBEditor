#ifndef SKYFIRE_DB_EDITOR_FLAG_DEFINITIONS_H
#define SKYFIRE_DB_EDITOR_FLAG_DEFINITIONS_H

#include <QString>
#include <QVector>

struct FlagBit
{
    QString name;
    quint32 value = 0;
    QString description;
};

class FlagDefinitions
{
public:
    static QVector<FlagBit> bitsForGroup(const QString& group);
};

#endif
