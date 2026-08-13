#include "SmartScriptsEditorPage.h"

#include "ui/SmartScriptsEditorWidget.h"
#include "ui/SqlOutputWidget.h"

#include <QVBoxLayout>

SmartScriptsEditorPage::SmartScriptsEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent)
    : EditorPage(connection, sqlOutput, parent)
    , _widget(new SmartScriptsEditorWidget(connection, sqlOutput, -1, this))
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(_widget);

    connect(_widget, &SmartScriptsEditorWidget::unsavedChangesChanged, this, &EditorPage::unsavedChangesChanged);
    connect(_widget, &SmartScriptsEditorWidget::statusMessage, this, &EditorPage::statusMessage);
    connect(_widget, &SmartScriptsEditorWidget::navigationRequested, this, &EditorPage::navigationRequested);
}

bool SmartScriptsEditorPage::hasUnsavedChanges() const
{
    return _widget->hasUnsavedChanges();
}

void SmartScriptsEditorPage::reload()
{
    _widget->reloadScripts();
}

void SmartScriptsEditorPage::applyNavigationContext(const QVariantMap& context)
{
    _widget->applyNavigationContext(context);
}
