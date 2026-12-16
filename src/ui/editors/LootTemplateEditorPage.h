#ifndef SKYFIRE_DB_EDITOR_LOOT_TEMPLATE_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_LOOT_TEMPLATE_EDITOR_PAGE_H

#include "core/DatabaseConnection.h"
#include "core/EntityContextKind.h"
#include "ui/editors/EditorPage.h"

#include <functional>

class QLabel;
class QLineEdit;
class QTableWidget;
class QWidget;
class QHBoxLayout;
class QGroupBox;

enum class LootBrowseType
{
    Creature,
    Item,
    GameObject,
    Reference
};

struct LootEditorConfig
{
    QString tableName;
    QString editorId;
    QString title;
    QString entryPlaceholder;
    QString browseTitle;
    QString infoText;
    LootBrowseType browseType = LootBrowseType::Item;
    QString creatureLootEntryColumn;
    QString loadFilterSuffix;
    QString parentEditorId = QStringLiteral("creature");
    EntityContextKind entityContextKind = EntityContextKind::None;
};

class LootTemplateEditorPage : public EditorPage
{
    Q_OBJECT

public:
    LootTemplateEditorPage(
        const LootEditorConfig& config,
        DatabaseConnection* connection,
        SqlOutputWidget* sqlOutput,
        QWidget* parent = nullptr);

    [[nodiscard]] QString editorId() const override { return _config.editorId; }
    [[nodiscard]] QString editorTitle() const override { return _config.title; }
    [[nodiscard]] bool hasUnsavedChanges() const override;

    [[nodiscard]] EntityContextKind sharedEntityContextKind() const override;
    [[nodiscard]] QString currentSharedEntityEntry() const override;

public slots:
    void reload() override;
    void applyNavigationContext(const QVariantMap& context) override;

private slots:
    void onLoadClicked();
    void onBrowseEntry();
    void onAddRow();
    void onDeleteRow();
    void onCellChanged(int row, int column);
    void onSelectionChanged();
    void onReferenceCellChanged(int row, int column);
    void onAddReferenceRow();
    void onDeleteReferenceRow();

private:
    void populateTable();
    void rebaselineLoadedRows();
    void refreshGeneratedSql();
    [[nodiscard]] DatabaseRow rowFromTable(int rowIndex) const;
    void setTableRow(int rowIndex, const DatabaseRow& row);
    void setReferenceTableRow(int rowIndex, const DatabaseRow& row);
    [[nodiscard]] DatabaseRow databaseRowFrom(const DatabaseRow& row) const;
    [[nodiscard]] QString loadSql() const;
    [[nodiscard]] QString browseSql(const QString& filter) const;
    void refreshParentLink();
    void loadReferenceLoot(int referenceId);
    void populateReferenceTable();
    void refreshReferenceSql(QStringList& diffQueries, QString& fullQuery) const;
    [[nodiscard]] DatabaseRow referenceRowFromTable(int rowIndex) const;
    [[nodiscard]] QString creatureFilterEntry() const;
    [[nodiscard]] QString activeLootEntry() const;
    [[nodiscard]] bool resolveLootEntry(QString* errorMessage);
    void refreshResolvedLootLabel();

    LootEditorConfig _config;
    QLineEdit* _entryInput;
    QLabel* _resolvedLootLabel = nullptr;
    QString _resolvedLootEntry;
    QTableWidget* _table;
    QWidget* _relatedLinksHost = nullptr;
    QHBoxLayout* _relatedLinksLayout = nullptr;
    QGroupBox* _referenceGroup = nullptr;
    QTableWidget* _referenceTable = nullptr;
    QVector<DatabaseRow> _referenceOriginalRows;
    QVector<DatabaseRow> _referenceCurrentRows;
    int _activeReferenceId = 0;
    bool _loadingReferenceTable = false;
    QVector<DatabaseRow> _originalRows;
    QVector<DatabaseRow> _currentRows;
    bool _loadingTable = false;
};

#endif
