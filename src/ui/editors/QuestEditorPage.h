#ifndef SKYFIRE_DB_EDITOR_QUEST_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_QUEST_EDITOR_PAGE_H

#include "ui/editors/SingleRowEditorPage.h"

class QuestEditorPage : public SingleRowEditorPage
{
    Q_OBJECT

public:
    QuestEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent = nullptr);

    [[nodiscard]] QString editorId() const override { return QStringLiteral("quest"); }
    [[nodiscard]] QString editorTitle() const override { return tr("Quest"); }

protected:
    [[nodiscard]] QString searchDialogTitle() const override;
    [[nodiscard]] QString searchPrompt() const override;
    [[nodiscard]] QString searchSql(const QString& filter) const override;
};

#endif
