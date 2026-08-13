#include "ItemEditorPage.h"

#include "core/EntitySearchQueries.h"
#include "core/TableMetadata.h"

ItemEditorPage::ItemEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent)
    : SingleRowEditorPage(
        connection,
        sqlOutput,
        QStringLiteral("item_template"),
        QStringLiteral("entry"),
        TableMetadata::itemTemplateFields(),
        parent,
        -1,
        EntityContextKind::Item)
{
}

QString ItemEditorPage::searchDialogTitle() const
{
    return tr("Search item");
}

QString ItemEditorPage::searchPrompt() const
{
    return tr("Enter an item entry ID or part of the item name.");
}

QString ItemEditorPage::searchSql(const QString& filter) const
{
    return EntitySearchQueries::item(connection(), filter);
}
