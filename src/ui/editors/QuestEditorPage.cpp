#include "QuestEditorPage.h"

#include "core/EntitySearchQueries.h"
#include "core/TableMetadata.h"

QuestEditorPage::QuestEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent)
    : SingleRowEditorPage(
        connection,
        sqlOutput,
        QStringLiteral("quest_template"),
        QStringLiteral("Id"),
        TableMetadata::questTemplateFields(),
        parent,
        -1,
        EntityContextKind::Quest)
{
}

QString QuestEditorPage::searchDialogTitle() const
{
    return tr("Search quest");
}

QString QuestEditorPage::searchPrompt() const
{
    return tr("Enter a quest ID or part of the quest title.");
}

QString QuestEditorPage::searchSql(const QString& filter) const
{
    return EntitySearchQueries::quest(connection(), filter);
}
