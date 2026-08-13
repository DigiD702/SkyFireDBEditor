#include "CreatureEditorPage.h"

#include "core/EntitySearchQueries.h"
#include "core/TableMetadata.h"

CreatureEditorPage::CreatureEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent)
    : SingleRowEditorPage(
        connection,
        sqlOutput,
        QStringLiteral("creature_template"),
        QStringLiteral("entry"),
        TableMetadata::creatureTemplateFields(),
        parent,
        0,
        EntityContextKind::Creature)
{
}

QString CreatureEditorPage::searchDialogTitle() const
{
    return tr("Search creature");
}

QString CreatureEditorPage::searchPrompt() const
{
    return tr("Enter a creature entry ID or part of the creature name.");
}

QString CreatureEditorPage::searchSql(const QString& filter) const
{
    return EntitySearchQueries::creature(connection(), filter);
}
