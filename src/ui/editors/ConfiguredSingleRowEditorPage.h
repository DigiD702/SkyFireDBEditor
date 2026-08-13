#ifndef SKYFIRE_DB_EDITOR_CONFIGURED_SINGLE_ROW_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_CONFIGURED_SINGLE_ROW_EDITOR_PAGE_H

#include "core/FieldDefinition.h"
#include "ui/editors/SingleRowEditorPage.h"

class ConfiguredSingleRowEditorPage : public SingleRowEditorPage
{
    Q_OBJECT

public:
    enum class SearchKind
    {
        SkyfireString,
        NpcText,
        PageText,
        GameTele
    };

    ConfiguredSingleRowEditorPage(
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
        QWidget* parent = nullptr);

    [[nodiscard]] QString editorId() const override { return _editorId; }
    [[nodiscard]] QString editorTitle() const override { return _title; }

protected:
    [[nodiscard]] QString searchDialogTitle() const override;
    [[nodiscard]] QString searchPrompt() const override;
    [[nodiscard]] QString searchSql(const QString& filter) const override;

private:
    QString _editorId;
    QString _title;
    QString _searchTitle;
    QString _searchPrompt;
    SearchKind _searchKind;
};

#endif
