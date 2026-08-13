#include "QuestLinkedEditorPage.h"

#include "core/EntitySearchQueries.h"

QuestLinkedEditorPage::QuestLinkedEditorPage(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    const QString& editorId,
    const QString& title,
    const QString& tableName,
    const QString& idColumn,
    const QVector<FieldDefinition>& fields,
    QWidget* parent)
    : SingleRowEditorPage(connection, sqlOutput, tableName, idColumn, fields, parent, -1, EntityContextKind::Quest)
    , _editorId(editorId)
    , _title(title)
{
}

QString QuestLinkedEditorPage::searchDialogTitle() const
{
    return tr("Search quest");
}

QString QuestLinkedEditorPage::searchPrompt() const
{
    return tr("Enter a quest ID or part of the quest title.");
}

QString QuestLinkedEditorPage::searchSql(const QString& filter) const
{
    return EntitySearchQueries::quest(connection(), filter);
}
