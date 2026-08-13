#ifndef SKYFIRE_DB_EDITOR_ITEM_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_ITEM_EDITOR_PAGE_H

#include "ui/editors/SingleRowEditorPage.h"

class ItemEditorPage : public SingleRowEditorPage
{
    Q_OBJECT

public:
    ItemEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent = nullptr);

    [[nodiscard]] QString editorId() const override { return QStringLiteral("item"); }
    [[nodiscard]] QString editorTitle() const override { return tr("Item"); }

protected:
    [[nodiscard]] QString searchDialogTitle() const override;
    [[nodiscard]] QString searchPrompt() const override;
    [[nodiscard]] QString searchSql(const QString& filter) const override;
};

#endif
