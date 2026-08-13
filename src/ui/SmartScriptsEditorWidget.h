#ifndef SKYFIRE_DB_EDITOR_SMART_SCRIPTS_EDITOR_WIDGET_H
#define SKYFIRE_DB_EDITOR_SMART_SCRIPTS_EDITOR_WIDGET_H

#include "core/DatabaseConnection.h"

#include <QWidget>

class QComboBox;
class QLineEdit;
class QTableWidget;
class SqlOutputWidget;

class SmartScriptsEditorWidget : public QWidget
{
    Q_OBJECT

public:
    SmartScriptsEditorWidget(
        DatabaseConnection* connection,
        SqlOutputWidget* sqlOutput,
        int fixedSourceType = -1,
        QWidget* parent = nullptr);

    [[nodiscard]] bool hasUnsavedChanges() const;
    [[nodiscard]] QString diffSql() const;
    [[nodiscard]] QString fullSql() const;

    void setEntry(const QString& entry, bool load = true);
    void clearScripts();
    void reloadScripts();
    void applyNavigationContext(const QVariantMap& context);
    void refreshSqlOutput();

public slots:
    void onBrowseEntry();

signals:
    void unsavedChangesChanged(bool hasChanges);
    void statusMessage(const QString& message);
    void navigationRequested(const QString& editorId, const QVariantMap& context);

private slots:
    void onSearchClicked();
    void onAddRow();
    void onDeleteRow();
    void onGenerateComment();
    void onOpenWaypoints();
    void onCellChanged(int row, int column);

private:
    void populateTable();
    void rebaselineLoadedRows();
    void refreshGeneratedSql();
    [[nodiscard]] DatabaseRow rowFromTable(int rowIndex) const;
    void setTableRow(int rowIndex, const DatabaseRow& row);
    [[nodiscard]] int nextScriptId() const;
    [[nodiscard]] QString loadSql() const;
    [[nodiscard]] int sourceType() const;
    [[nodiscard]] QString entryValue() const;
    [[nodiscard]] int selectedOrFirstWaypointPathId() const;

    DatabaseConnection* _connection;
    SqlOutputWidget* _sqlOutput;
    int _fixedSourceType;
    bool _embedded;
    bool _writeSqlOutput;

    QLineEdit* _entryInput;
    QComboBox* _sourceTypeInput;
    QTableWidget* _table;
    QVector<DatabaseRow> _originalRows;
    QVector<DatabaseRow> _currentRows;
    bool _loadingTable = false;
    QString _cachedDiffSql;
    QString _cachedFullSql;
};

#endif
