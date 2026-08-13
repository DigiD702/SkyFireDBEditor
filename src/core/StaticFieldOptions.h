#ifndef SKYFIRE_DB_EDITOR_STATIC_FIELD_OPTIONS_H
#define SKYFIRE_DB_EDITOR_STATIC_FIELD_OPTIONS_H

#include <QPair>
#include <QString>
#include <QVector>
#include <QVariant>

struct FieldOption
{
    QString label;
    QVariant value;
    QString tooltip;
};

class StaticFieldOptions
{
public:
    static QVector<FieldOption> optionsForGroup(const QString& group);
};

#endif
