#ifndef SKYFIRE_DB_EDITOR_EDITOR_CROSS_REFERENCES_H
#define SKYFIRE_DB_EDITOR_EDITOR_CROSS_REFERENCES_H

#include "DatabaseConnection.h"

#include <QVariantMap>
#include <QVector>

struct CrossReferenceLink
{
    QString editorId;
    QString label;
    QString tableName;
    QString entryColumn = QStringLiteral("entry");
    QString extraWhere;
    QVariantMap navigationContext;
    QString countSql;
    QString valueField;
    QStringList fallbackValueFields;
    bool showWhenValueMissing = false;
};

class EditorCrossReferences
{
public:
    static QVector<CrossReferenceLink> linksForTable(const QString& tableName);
    static CrossReferenceLink parentTemplateLinkForLootEditor(const QString& lootEditorId);
    static QVariant resolveLinkValue(
        const CrossReferenceLink& link,
        const DatabaseRow& row,
        const QVariant& entryValue);
    static int rowCount(DatabaseConnection* connection, const CrossReferenceLink& link, const QVariant& entryValue);
};

#endif
