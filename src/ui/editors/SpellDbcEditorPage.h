#ifndef SKYFIRE_DB_EDITOR_SPELL_DBC_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_SPELL_DBC_EDITOR_PAGE_H

#include "ui/editors/SingleRowEditorPage.h"

class SpellDbcEditorPage : public SingleRowEditorPage
{
    Q_OBJECT

public:
    SpellDbcEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent = nullptr);

    [[nodiscard]] QString editorId() const override { return QStringLiteral("spell_dbc"); }
    [[nodiscard]] QString editorTitle() const override { return tr("Spell DBC Editor"); }

protected:
    [[nodiscard]] QString searchDialogTitle() const override;
    [[nodiscard]] QString searchPrompt() const override;
    [[nodiscard]] QString searchSql(const QString& filter) const override;
    void loadEntityById(const QString& id);
};

#endif
