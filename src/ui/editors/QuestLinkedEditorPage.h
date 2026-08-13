#ifndef SKYFIRE_DB_EDITOR_QUEST_LINKED_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_QUEST_LINKED_EDITOR_PAGE_H

#include "core/FieldDefinition.h"
#include "ui/editors/SingleRowEditorPage.h"

class QuestLinkedEditorPage : public SingleRowEditorPage
{
    Q_OBJECT

public:
    QuestLinkedEditorPage(
        DatabaseConnection* connection,
        SqlOutputWidget* sqlOutput,
        const QString& editorId,
        const QString& title,
        const QString& tableName,
        const QString& idColumn,
        const QVector<FieldDefinition>& fields,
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
};

#endif
