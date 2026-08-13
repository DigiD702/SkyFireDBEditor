#ifndef SKYFIRE_DB_EDITOR_TABLE_ROWS_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_TABLE_ROWS_EDITOR_PAGE_H

#include "core/DatabaseConnection.h"
#include "core/EntityContextKind.h"
#include "core/FieldDefinition.h"
#include "ui/editors/EditorPage.h"

#include <functional>

class QComboBox;
class QLineEdit;
class QTableWidget;
class QWidget;
class QHBoxLayout;

enum class RowsBrowseType
{
    Creature,
    Item,
    GameObject,
    GossipMenu,
    ItemEnchantmentEntry,
    Quest,
    WaypointDataPath,
    SmartAiWaypointPath,
    WaypointScriptId
};

enum class SpawnGuidSearchType
{
    None,
    Creature,
    Gameobject
};

struct SecondaryFilterOption
{
    int value = 0;
    QString label;
};

struct RelatedEditorLinkConfig
{
    QString editorId;
    QString label;
    // When set, navigation uses the first non-zero value of this column from loaded rows.
    // When empty, navigation uses the current filter entry.
    QString valueFromColumn;
};

struct TableRowsEditorConfig
{
    QString tableName;
    QString editorId;
    QString title;
    QString infoText;
    QString filterColumn;
    QString entryPlaceholder;
    QString browseTitle;
    RowsBrowseType browseType = RowsBrowseType::Creature;
    QString browseIdColumn = QStringLiteral("entry");
    QVector<FieldDefinition> fields;
    QStringList keyColumns;
    QString loadSql;
    QString deleteSql;
    QString parentEditorId;
    QString parentLabel;
    QString childEditorId;
    QString childLabel;
    QVector<RelatedEditorLinkConfig> relatedEditors;
    QString filterLabel = QStringLiteral("Entry:");
    bool injectFilterOnAdd = true;
    SpawnGuidSearchType guidSearchType = SpawnGuidSearchType::None;
    QString secondaryFilterColumn;
    QString secondaryFilterLabel;
    QVector<SecondaryFilterOption> secondaryFilterOptions;
    int defaultSecondaryFilter = 0;
    EntityContextKind entityContextKind = EntityContextKind::None;
};

class TableRowsEditorPage : public EditorPage
{
    Q_OBJECT

public:
    TableRowsEditorPage(
        const TableRowsEditorConfig& config,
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

private:
    void populateTable();
    void refreshGeneratedSql();
    [[nodiscard]] DatabaseRow rowFromTable(int rowIndex) const;
    void setTableRow(int rowIndex, const DatabaseRow& row);
    [[nodiscard]] DatabaseRow databaseRowFrom(const DatabaseRow& row) const;
    [[nodiscard]] QString browseSql(const QString& filter) const;
    void refreshParentLink();
    void rebaselineLoadedRows();
    [[nodiscard]] QString buildFieldTooltip(const FieldDefinition& field) const;
    [[nodiscard]] DatabaseRow enrichDisplayFields(const DatabaseRow& row) const;
    [[nodiscard]] int secondaryFilterValue() const;

    TableRowsEditorConfig _config;
    QLineEdit* _entryInput;
    QComboBox* _secondaryFilter = nullptr;
    QTableWidget* _table;
    QWidget* _relatedLinksHost = nullptr;
    QHBoxLayout* _relatedLinksLayout = nullptr;
    QVector<DatabaseRow> _originalRows;
    QVector<DatabaseRow> _currentRows;
    bool _loadingTable = false;
};

#endif
