#ifndef SKYFIRE_DB_EDITOR_SMART_SCRIPTS_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_SMART_SCRIPTS_EDITOR_PAGE_H

#include "ui/editors/EditorPage.h"

class SmartScriptsEditorWidget;

class SmartScriptsEditorPage : public EditorPage
{
    Q_OBJECT

public:
    SmartScriptsEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent = nullptr);

    [[nodiscard]] QString editorId() const override { return QStringLiteral("smart_scripts"); }
    [[nodiscard]] QString editorTitle() const override { return tr("SmartAI"); }
    [[nodiscard]] bool hasUnsavedChanges() const override;

public slots:
    void reload() override;
    void applyNavigationContext(const QVariantMap& context) override;

private:
    SmartScriptsEditorWidget* _widget;
};

#endif
