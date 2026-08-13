#include "SmartScriptsEditorWidget.h"

#include "core/DatabaseRowUtils.h"
#include "core/EntitySearchQueries.h"
#include "core/SmartScriptComment.h"
#include "core/SqlQueryBuilder.h"
#include "core/StaticFieldOptions.h"
#include "core/TableMetadata.h"
#include "ui/EntitySearchDialog.h"
#include "ui/SqlOutputWidget.h"
#include "ui/WheelInputGuard.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>

namespace
{
QComboBox* createOptionCombo(const QString& optionGroup, QWidget* parent)
{
    auto* combo = new QComboBox(parent);
    combo->setEditable(true);
    const QVector<FieldOption> options = StaticFieldOptions::optionsForGroup(optionGroup);
    for (int index = 0; index < options.size(); ++index)
    {
        const FieldOption& option = options.at(index);
        combo->addItem(option.label, option.value);
        if (!option.tooltip.isEmpty())
            combo->setItemData(index, option.tooltip, Qt::ToolTipRole);
    }

    auto updateComboTooltip = [combo]()
    {
        const int index = combo->currentIndex();
        if (index >= 0)
        {
            const QVariant tip = combo->itemData(index, Qt::ToolTipRole);
            combo->setToolTip(tip.toString());
        }
    };
    QObject::connect(combo, qOverload<int>(&QComboBox::currentIndexChanged), combo, updateComboTooltip);
    updateComboTooltip();
    installWheelInputGuard(combo);
    if (QLineEdit* lineEdit = combo->lineEdit())
        installWheelInputGuard(lineEdit);
    return combo;
}

void setComboValue(QComboBox* combo, const QVariant& value)
{
    const int index = combo->findData(value);
    if (index >= 0)
        combo->setCurrentIndex(index);
    else
        combo->setEditText(value.toString());
}

QVariant comboValue(QComboBox* combo)
{
    const QVariant data = combo->currentData();
    if (data.isValid() && combo->currentIndex() >= 0)
        return data;
    return combo->currentText().toInt();
}
} // namespace

SmartScriptsEditorWidget::SmartScriptsEditorWidget(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    int fixedSourceType,
    QWidget* parent)
    : QWidget(parent)
    , _connection(connection)
    , _sqlOutput(sqlOutput)
    , _fixedSourceType(fixedSourceType)
    , _embedded(fixedSourceType >= 0)
    , _writeSqlOutput(!_embedded)
    , _entryInput(new QLineEdit(this))
    , _sourceTypeInput(new QComboBox(this))
    , _table(new QTableWidget(this))
{
    _entryInput->setPlaceholderText(tr("entryorguid"));
    _sourceTypeInput->addItem(tr("0 - Creature"), 0);
    _sourceTypeInput->addItem(tr("1 - Gameobject"), 1);
    _sourceTypeInput->addItem(tr("2 - Areatrigger"), 2);
    installWheelInputGuard(_sourceTypeInput);

    auto* searchRow = new QHBoxLayout;
    if (!_embedded)
    {
        auto* searchButton = new QPushButton(tr("Load scripts"), this);
        auto* browseButton = new QPushButton(tr("Browse..."), this);
        searchRow->addWidget(new QLabel(tr("Entry/GUID:"), this));
        searchRow->addWidget(_entryInput);
        searchRow->addWidget(new QLabel(tr("Source:"), this));
        searchRow->addWidget(_sourceTypeInput);
        searchRow->addWidget(browseButton);
        searchRow->addWidget(searchButton);
        connect(searchButton, &QPushButton::clicked, this, &SmartScriptsEditorWidget::onSearchClicked);
        connect(browseButton, &QPushButton::clicked, this, &SmartScriptsEditorWidget::onBrowseEntry);
        connect(_entryInput, &QLineEdit::returnPressed, this, &SmartScriptsEditorWidget::onSearchClicked);
    }
    else
    {
        _entryInput->setVisible(false);
        _sourceTypeInput->setVisible(false);
    }

    auto* addButton = new QPushButton(tr("Add row"), this);
    auto* deleteButton = new QPushButton(tr("Delete row"), this);
    auto* commentButton = new QPushButton(tr("Generate comment"), this);
    auto* waypointsButton = new QPushButton(tr("Open waypoints"), this);
    searchRow->addWidget(addButton);
    searchRow->addWidget(deleteButton);
    searchRow->addWidget(commentButton);
    searchRow->addWidget(waypointsButton);

    _table->setSelectionBehavior(QAbstractItemView::SelectRows);
    _table->setAlternatingRowColors(true);
    _table->horizontalHeader()->setStretchLastSection(true);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    if (!_embedded)
    {
        auto* info = new QLabel(
            tr("Edit SmartAI scripts inline. Event, action, and target types use SkyFire enum dropdowns. "
               "WP_START (53) paths live in the Waypoints → SmartAI Waypoints editor."),
            this);
        info->setWordWrap(true);
        layout->addWidget(info);
    }
    layout->addLayout(searchRow);
    layout->addWidget(_table, 1);

    connect(addButton, &QPushButton::clicked, this, &SmartScriptsEditorWidget::onAddRow);
    connect(deleteButton, &QPushButton::clicked, this, &SmartScriptsEditorWidget::onDeleteRow);
    connect(commentButton, &QPushButton::clicked, this, &SmartScriptsEditorWidget::onGenerateComment);
    connect(waypointsButton, &QPushButton::clicked, this, &SmartScriptsEditorWidget::onOpenWaypoints);
    connect(_table, &QTableWidget::cellChanged, this, &SmartScriptsEditorWidget::onCellChanged);
}

bool SmartScriptsEditorWidget::hasUnsavedChanges() const
{
    return !DatabaseRowUtils::rowVectorsEqual(_currentRows, _originalRows);
}

QString SmartScriptsEditorWidget::diffSql() const
{
    return _cachedDiffSql;
}

QString SmartScriptsEditorWidget::fullSql() const
{
    return _cachedFullSql;
}

void SmartScriptsEditorWidget::setEntry(const QString& entry, bool load)
{
    _entryInput->setText(entry);
    if (load && !entry.isEmpty())
        onSearchClicked();
    else if (entry.isEmpty())
        clearScripts();
}

void SmartScriptsEditorWidget::clearScripts()
{
    _originalRows.clear();
    _currentRows.clear();
    _table->setRowCount(0);
    _cachedDiffSql.clear();
    _cachedFullSql.clear();
    emit unsavedChangesChanged(false);
}

void SmartScriptsEditorWidget::reloadScripts()
{
    onSearchClicked();
}

void SmartScriptsEditorWidget::applyNavigationContext(const QVariantMap& context)
{
    const QVariant entry = context.value(QStringLiteral("entry"));
    if (!entry.isValid())
        return;

    if (!_embedded && context.contains(QStringLiteral("source_type")))
    {
        const int sourceType = context.value(QStringLiteral("source_type")).toInt();
        const int index = _sourceTypeInput->findData(sourceType);
        if (index >= 0)
            _sourceTypeInput->setCurrentIndex(index);
    }

    setEntry(entry.toString(), context.value(QStringLiteral("load"), false).toBool());
}

void SmartScriptsEditorWidget::refreshSqlOutput()
{
    refreshGeneratedSql();
}

int SmartScriptsEditorWidget::sourceType() const
{
    return _embedded ? _fixedSourceType : _sourceTypeInput->currentData().toInt();
}

QString SmartScriptsEditorWidget::entryValue() const
{
    return _entryInput->text().trimmed();
}

QString SmartScriptsEditorWidget::loadSql() const
{
    return QStringLiteral(
               "SELECT entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, "
               "event_flags, event_param1, event_param2, event_param3, event_param4, event_param5, "
               "action_type, action_param1, action_param2, action_param3, action_param4, "
               "action_param5, action_param6, target_type, target_param1, target_param2, target_param3, "
               "target_x, target_y, target_z, target_o, comment "
               "FROM smart_scripts WHERE entryorguid = %1 AND source_type = %2 ORDER BY id")
        .arg(entryValue(), QString::number(sourceType()));
}

void SmartScriptsEditorWidget::onBrowseEntry()
{
    const int sourceTypeValue = sourceType();
    QString title;
    EntitySearchDialog::QueryProvider provider;

    if (sourceTypeValue == 0)
    {
        title = tr("Search creature");
        provider = [this](const QString& filter) { return EntitySearchQueries::creature(_connection, filter); };
    }
    else if (sourceTypeValue == 1)
    {
        title = tr("Search gameobject");
        provider = [this](const QString& filter) { return EntitySearchQueries::gameobject(_connection, filter); };
    }
    else
    {
        QMessageBox::information(
            this,
            tr("SmartAI"),
            tr("Browse is available for creature and gameobject source types. Enter an areatrigger ID manually."));
        return;
    }

    QString selectedId;
    if (!EntitySearchDialog::pick(
            _connection,
            title,
            QStringLiteral("entry"),
            provider,
            &selectedId,
            this,
            entryValue()))
    {
        return;
    }

    setEntry(selectedId, true);
}

void SmartScriptsEditorWidget::onSearchClicked()
{
    const QString entry = entryValue();
    if (entry.isEmpty())
    {
        if (!_embedded)
            QMessageBox::information(this, tr("SmartAI"), tr("Enter an entry or GUID."));
        return;
    }

    QString errorMessage;
    const DatabaseResult rows = _connection->query(loadSql(), &errorMessage);
    if (!errorMessage.isEmpty())
    {
        QMessageBox::critical(this, tr("SmartAI"), errorMessage);
        return;
    }

    _originalRows.clear();
    for (const DatabaseRow& row : rows)
        _originalRows.append(row);
    _currentRows = _originalRows;

    populateTable();
    rebaselineLoadedRows();
    refreshGeneratedSql();
    emit unsavedChangesChanged(false);
    emit statusMessage(tr("Loaded %1 SmartAI rows.").arg(_currentRows.size()));
}

void SmartScriptsEditorWidget::rebaselineLoadedRows()
{
    QVector<DatabaseRow> rows;
    rows.reserve(_table->rowCount());
    for (int rowIndex = 0; rowIndex < _table->rowCount(); ++rowIndex)
        rows.append(rowFromTable(rowIndex));

    _originalRows = rows;
    _currentRows = rows;
}

void SmartScriptsEditorWidget::populateTable()
{
    _loadingTable = true;

    const QVector<FieldDefinition> fields = TableMetadata::smartScriptFields();
    _table->clear();
    _table->setColumnCount(fields.size());
    _table->setRowCount(_currentRows.size());

    for (int columnIndex = 0; columnIndex < fields.size(); ++columnIndex)
    {
        const FieldDefinition& field = fields.at(columnIndex);
        auto* headerItem = new QTableWidgetItem(field.name);
        if (!field.tooltip.isEmpty())
            headerItem->setToolTip(field.tooltip);
        _table->setHorizontalHeaderItem(columnIndex, headerItem);
    }

    for (int rowIndex = 0; rowIndex < _currentRows.size(); ++rowIndex)
        setTableRow(rowIndex, _currentRows.at(rowIndex));

    _table->resizeColumnsToContents();
    installWheelInputGuardDeep(_table);
    _loadingTable = false;
}

void SmartScriptsEditorWidget::setTableRow(int rowIndex, const DatabaseRow& row)
{
    const QVector<FieldDefinition> fields = TableMetadata::smartScriptFields();
    for (int columnIndex = 0; columnIndex < fields.size(); ++columnIndex)
    {
        const FieldDefinition& field = fields.at(columnIndex);
        const QVariant value = row.value(field.name);

        if (!field.optionGroup.isEmpty())
        {
            auto* combo = createOptionCombo(field.optionGroup, _table);
            setComboValue(combo, value);
            if (!field.tooltip.isEmpty())
                combo->setToolTip(field.tooltip);
            connect(combo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this, rowIndex, columnIndex](int)
            {
                onCellChanged(rowIndex, columnIndex);
            });
            if (QLineEdit* lineEdit = combo->lineEdit())
            {
                connect(lineEdit, &QLineEdit::textEdited, this, [this, rowIndex, columnIndex](const QString&)
                {
                    onCellChanged(rowIndex, columnIndex);
                });
            }
            _table->setCellWidget(rowIndex, columnIndex, combo);
            continue;
        }

        auto* item = new QTableWidgetItem(value.toString());
        if (!field.tooltip.isEmpty())
            item->setToolTip(field.tooltip);
        _table->setItem(rowIndex, columnIndex, item);
    }
}

DatabaseRow SmartScriptsEditorWidget::rowFromTable(int rowIndex) const
{
    DatabaseRow row;
    const QVector<FieldDefinition> fields = TableMetadata::smartScriptFields();
    for (int columnIndex = 0; columnIndex < fields.size(); ++columnIndex)
    {
        const FieldDefinition& field = fields.at(columnIndex);
        if (auto* combo = qobject_cast<QComboBox*>(_table->cellWidget(rowIndex, columnIndex)))
            row.insert(field.name, comboValue(combo));
        else if (QTableWidgetItem* item = _table->item(rowIndex, columnIndex))
            row.insert(field.name, item->text());
    }
    return row;
}

void SmartScriptsEditorWidget::onCellChanged(int row, int column)
{
    Q_UNUSED(column);
    if (_loadingTable || row < 0 || row >= _currentRows.size())
        return;

    _currentRows[row] = rowFromTable(row);
    refreshGeneratedSql();
    emit unsavedChangesChanged(hasUnsavedChanges());
}

int SmartScriptsEditorWidget::nextScriptId() const
{
    int maxId = 0;
    for (const DatabaseRow& row : _currentRows)
        maxId = std::max(maxId, row.value(QStringLiteral("id")).toInt());
    return maxId + 1;
}

void SmartScriptsEditorWidget::onAddRow()
{
    const QString entry = entryValue();
    if (entry.isEmpty())
    {
        QMessageBox::information(this, tr("SmartAI"), tr("Load or enter an entry/GUID first."));
        return;
    }

    DatabaseRow row;
    row.insert(QStringLiteral("entryorguid"), entry);
    row.insert(QStringLiteral("source_type"), sourceType());
    row.insert(QStringLiteral("id"), nextScriptId());
    row.insert(QStringLiteral("event_chance"), 100);
    row.insert(QStringLiteral("comment"), QString());

    _currentRows.append(row);
    populateTable();
    refreshGeneratedSql();
    emit unsavedChangesChanged(true);
}

void SmartScriptsEditorWidget::onDeleteRow()
{
    const int row = _table->currentRow();
    if (row < 0 || row >= _currentRows.size())
        return;

    _currentRows.removeAt(row);
    populateTable();
    refreshGeneratedSql();
    emit unsavedChangesChanged(hasUnsavedChanges());
}

void SmartScriptsEditorWidget::onGenerateComment()
{
    const int row = _table->currentRow();
    if (row < 0 || row >= _currentRows.size())
        return;

    DatabaseRow updated = rowFromTable(row);
    updated.insert(QStringLiteral("comment"), SmartScriptComment::generate(updated));
    _currentRows[row] = updated;
    setTableRow(row, updated);
    refreshGeneratedSql();
    emit unsavedChangesChanged(hasUnsavedChanges());
}

void SmartScriptsEditorWidget::onOpenWaypoints()
{
    const int pathId = selectedOrFirstWaypointPathId();
    if (pathId <= 0)
    {
        QMessageBox::information(
            this,
            tr("SmartAI Waypoints"),
            tr("No WP_START (action_type 53) row found. Select a WP_START script or add one with action_param1 = path entry."));
        return;
    }

    QVariantMap context;
    context.insert(QStringLiteral("entry"), QString::number(pathId));
    context.insert(QStringLiteral("load"), true);
    emit navigationRequested(QStringLiteral("waypoints"), context);
}

int SmartScriptsEditorWidget::selectedOrFirstWaypointPathId() const
{
    constexpr int kWpStartAction = 53;
    const int selected = _table->currentRow();
    if (selected >= 0 && selected < _currentRows.size())
    {
        const DatabaseRow row = rowFromTable(selected);
        if (row.value(QStringLiteral("action_type")).toInt() == kWpStartAction)
        {
            const int pathId = row.value(QStringLiteral("action_param1")).toInt();
            if (pathId > 0)
                return pathId;
        }
    }

    for (int rowIndex = 0; rowIndex < _table->rowCount(); ++rowIndex)
    {
        const DatabaseRow row = rowFromTable(rowIndex);
        if (row.value(QStringLiteral("action_type")).toInt() != kWpStartAction)
            continue;
        const int pathId = row.value(QStringLiteral("action_param1")).toInt();
        if (pathId > 0)
            return pathId;
    }

    return 0;
}

void SmartScriptsEditorWidget::refreshGeneratedSql()
{
    const QString entry = entryValue();
    const int sourceTypeValue = sourceType();

    if (_currentRows.isEmpty() || entry.isEmpty())
    {
        _cachedDiffSql.clear();
        _cachedFullSql.clear();
        if (_writeSqlOutput)
            _sqlOutput->clearQueries();
        return;
    }

    const QVector<FieldDefinition> smartFields = TableMetadata::smartScriptFields();

    QString fullQuery = QStringLiteral("DELETE FROM `smart_scripts` WHERE `entryorguid` = %1 AND `source_type` = %2;\n")
        .arg(entry)
        .arg(sourceTypeValue);

    for (const DatabaseRow& row : _currentRows)
    {
        fullQuery += SqlQueryBuilder::buildFullInsert(
                          QStringLiteral("smart_scripts"),
                          row,
                          _connection,
                          SqlQueryBuilder::columnOrderFromFields(row, smartFields))
            + QStringLiteral("\n");
    }

    _cachedFullSql = fullQuery.trimmed();

    QStringList diffQueries;
    for (const DatabaseRow& current : _currentRows)
    {
        const int id = current.value(QStringLiteral("id")).toInt();
        DatabaseRow original;
        for (const DatabaseRow& candidate : _originalRows)
        {
            if (candidate.value(QStringLiteral("id")).toInt() == id)
            {
                original = candidate;
                break;
            }
        }

        if (original.isEmpty())
        {
            diffQueries << SqlQueryBuilder::buildFullInsert(
                QStringLiteral("smart_scripts"),
                current,
                _connection,
                SqlQueryBuilder::columnOrderFromFields(current, smartFields));
            continue;
        }

        const QString update = SqlQueryBuilder::buildDiffUpdate(
            QStringLiteral("smart_scripts"),
            QStringLiteral("id"),
            id,
            original,
            current,
            _connection);
        if (!update.isEmpty())
            diffQueries << update;
    }

    for (const DatabaseRow& original : _originalRows)
    {
        const int id = original.value(QStringLiteral("id")).toInt();
        bool stillExists = false;
        for (const DatabaseRow& current : _currentRows)
        {
            if (current.value(QStringLiteral("id")).toInt() == id)
            {
                stillExists = true;
                break;
            }
        }

        if (!stillExists)
        {
            diffQueries << QStringLiteral("DELETE FROM `smart_scripts` WHERE `entryorguid` = %1 AND `source_type` = %2 AND `id` = %3;")
                .arg(entry)
                .arg(sourceTypeValue)
                .arg(id);
        }
    }

    _cachedDiffSql = diffQueries.join(QStringLiteral("\n"));

    if (_writeSqlOutput)
    {
        _sqlOutput->setFullQuery(_cachedFullSql);
        _sqlOutput->setDiffQuery(_cachedDiffSql);
    }
}
