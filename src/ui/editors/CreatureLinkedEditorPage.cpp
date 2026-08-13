#include "CreatureLinkedEditorPage.h"

#include "core/EntitySearchQueries.h"

CreatureLinkedEditorPage::CreatureLinkedEditorPage(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    const QString& editorId,
    const QString& title,
    const QString& tableName,
    const QString& idColumn,
    const QVector<FieldDefinition>& fields,
    QWidget* parent)
    : SingleRowEditorPage(connection, sqlOutput, tableName, idColumn, fields, parent, -1, EntityContextKind::Creature)
    , _editorId(editorId)
    , _title(title)
{
}

QString CreatureLinkedEditorPage::searchDialogTitle() const
{
    return tr("Search creature");
}

QString CreatureLinkedEditorPage::searchPrompt() const
{
    return tr("Enter a creature entry ID or part of the creature name.");
}

QString CreatureLinkedEditorPage::searchSql(const QString& filter) const
{
    return EntitySearchQueries::creature(connection(), filter);
}
