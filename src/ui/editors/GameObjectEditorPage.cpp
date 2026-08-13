#include "GameObjectEditorPage.h"

#include "core/EntitySearchQueries.h"
#include "core/TableMetadata.h"

GameObjectEditorPage::GameObjectEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent)
    : SingleRowEditorPage(
        connection,
        sqlOutput,
        QStringLiteral("gameobject_template"),
        QStringLiteral("entry"),
        TableMetadata::gameObjectTemplateFields(),
        parent,
        1,
        EntityContextKind::GameObject)
{
}

QString GameObjectEditorPage::searchDialogTitle() const
{
    return tr("Search gameobject");
}

QString GameObjectEditorPage::searchPrompt() const
{
    return tr("Enter a gameobject entry ID or part of the object name.");
}

QString GameObjectEditorPage::searchSql(const QString& filter) const
{
    return EntitySearchQueries::gameobject(connection(), filter);
}
