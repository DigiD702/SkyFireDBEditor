#include "GameObjectLinkedEditorPage.h"

#include "core/EntitySearchQueries.h"

GameObjectLinkedEditorPage::GameObjectLinkedEditorPage(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    const QString& editorId,
    const QString& title,
    const QString& tableName,
    const QString& idColumn,
    const QVector<FieldDefinition>& fields,
    QWidget* parent)
    : SingleRowEditorPage(connection, sqlOutput, tableName, idColumn, fields, parent, -1, EntityContextKind::GameObject)
    , _editorId(editorId)
    , _title(title)
{
}

QString GameObjectLinkedEditorPage::searchDialogTitle() const
{
    return tr("Search gameobject");
}

QString GameObjectLinkedEditorPage::searchPrompt() const
{
    return tr("Enter a gameobject entry ID or part of the object name.");
}

QString GameObjectLinkedEditorPage::searchSql(const QString& filter) const
{
    return EntitySearchQueries::gameobject(connection(), filter);
}
