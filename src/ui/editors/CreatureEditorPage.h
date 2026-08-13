#ifndef SKYFIRE_DB_EDITOR_CREATURE_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_CREATURE_EDITOR_PAGE_H

#include "ui/editors/SingleRowEditorPage.h"

class CreatureEditorPage : public SingleRowEditorPage
{
    Q_OBJECT

public:
    CreatureEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent = nullptr);

    [[nodiscard]] QString editorId() const override { return QStringLiteral("creature"); }
    [[nodiscard]] QString editorTitle() const override { return tr("Creature"); }

protected:
    [[nodiscard]] QString searchDialogTitle() const override;
    [[nodiscard]] QString searchPrompt() const override;
    [[nodiscard]] QString searchSql(const QString& filter) const override;
};

#endif
