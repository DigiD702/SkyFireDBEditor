#include "ConfiguredSingleRowEditorPage.h"

#include "core/EntitySearchQueries.h"

ConfiguredSingleRowEditorPage::ConfiguredSingleRowEditorPage(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    const QString& editorId,
    const QString& title,
    const QString& searchTitle,
    const QString& searchPrompt,
    const QString& tableName,
    const QString& idColumn,
    const QVector<FieldDefinition>& fields,
    SearchKind searchKind,
    QWidget* parent)
    : SingleRowEditorPage(connection, sqlOutput, tableName, idColumn, fields, parent)
    , _editorId(editorId)
    , _title(title)
    , _searchTitle(searchTitle)
    , _searchPrompt(searchPrompt)
    , _searchKind(searchKind)
{
}

QString ConfiguredSingleRowEditorPage::searchDialogTitle() const
{
    return _searchTitle;
}

QString ConfiguredSingleRowEditorPage::searchPrompt() const
{
    return _searchPrompt;
}

QString ConfiguredSingleRowEditorPage::searchSql(const QString& filter) const
{
    switch (_searchKind)
    {
        case SearchKind::SkyfireString:
            return EntitySearchQueries::skyfireString(connection(), filter);
        case SearchKind::NpcText:
            return EntitySearchQueries::npcText(connection(), filter);
        case SearchKind::PageText:
            return EntitySearchQueries::pageText(connection(), filter);
        case SearchKind::GameTele:
            return EntitySearchQueries::gameTele(connection(), filter);
    }

    return EntitySearchQueries::skyfireString(connection(), filter);
}
