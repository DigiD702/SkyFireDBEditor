#ifndef SKYFIRE_DB_EDITOR_GAMEOBJECT_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_GAMEOBJECT_EDITOR_PAGE_H

#include "ui/editors/SingleRowEditorPage.h"

class GameObjectEditorPage : public SingleRowEditorPage
{
    Q_OBJECT

public:
    GameObjectEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent = nullptr);

    [[nodiscard]] QString editorId() const override { return QStringLiteral("gameobject"); }
    [[nodiscard]] QString editorTitle() const override { return tr("Gameobject"); }

protected:
    [[nodiscard]] QString searchDialogTitle() const override;
    [[nodiscard]] QString searchPrompt() const override;
    [[nodiscard]] QString searchSql(const QString& filter) const override;
};

#endif
