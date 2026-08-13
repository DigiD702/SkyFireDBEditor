#ifndef SKYFIRE_DB_EDITOR_MAIN_WINDOW_H
#define SKYFIRE_DB_EDITOR_MAIN_WINDOW_H

#include "core/ApplicationSettings.h"
#include "core/DatabaseConnection.h"
#include "core/EntityContextKind.h"

#include <QHash>
#include <QMap>
#include <QMainWindow>
#include <QVariantMap>

class EditorPage;
class SidebarTreeWidget;
class SidebarConnectionPanel;
class QTreeWidgetItem;
class QStackedWidget;
class SqlOutputWidget;
class QLabel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(ApplicationSettings* settings, QWidget* parent = nullptr);

private slots:
    void onEditorSelected(QTreeWidgetItem* current, QTreeWidgetItem* previous);
    void onNavigationRequested(const QString& editorId, const QVariantMap& context);
    void onReconnectRequested();
    void onEditorStatusMessage(const QString& message);
    void onUnsavedChangesChanged(bool hasChanges);
    void onActiveEntityEntryChanged(EntityContextKind kind, const QString& entry);

private:
    bool ensureConnected();
    void registerEditor(EditorPage* page, const QString& category = QString(), const QString& label = QString());
    void addCollapseAllItem();
    void collapseAllCategories();
    void styleSidebar();
    void selectEditor(const QString& editorId, const QVariantMap& context = {});
    void updateWindowTitle();
    void refreshConnectionPanel();
    void applySharedEntityContext(EditorPage* page);
    [[nodiscard]] QTreeWidgetItem* treeItemForEditor(const QString& editorId) const;

protected:
    void closeEvent(QCloseEvent* event) override;

    ApplicationSettings* _settings;
    DatabaseConnection _connection;
    SidebarTreeWidget* _sidebar;
    SidebarConnectionPanel* _connectionPanel = nullptr;
    QStackedWidget* _pages;
    SqlOutputWidget* _sqlOutput;
    QLabel* _statusLabel;
    QMap<QString, EditorPage*> _editorsById;
    QMap<QString, QTreeWidgetItem*> _treeItemsById;
    QMap<QString, QTreeWidgetItem*> _categoryItems;
    QTreeWidgetItem* _collapseAllItem = nullptr;
    QString _currentEditorId;
    QHash<EntityContextKind, QString> _activeEntityEntries;
    bool _hasUnsavedChanges = false;

    static inline const QString kCollapseAllAction = QStringLiteral("__collapse_all__");
};

#endif
