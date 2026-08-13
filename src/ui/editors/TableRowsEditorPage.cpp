#include "TableRowsEditorPage.h"

#include "core/DatabaseRowUtils.h"
#include "core/EntityNameResolver.h"
#include "core/EntitySearchQueries.h"
#include "core/SqlQueryBuilder.h"
#include "ui/EntitySearchDialog.h"
#include "ui/SqlOutputWidget.h"
#include "ui/WheelInputGuard.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace
{
QWidget* createFieldEditor(const FieldDefinition& field, QWidget* parent)
{
    QWidget* editor = nullptr;
    switch (field.type)
    {
        case FieldType::Float:
        {
            editor = new QDoubleSpinBox(parent);
            qobject_cast<QDoubleSpinBox*>(editor)->setDecimals(4);
            qobject_cast<QDoubleSpinBox*>(editor)->setRange(-1000000.0, 1000000.0);
            break;
        }
        case FieldType::String:
        {
            editor = new QLineEdit(parent);
            qobject_cast<QLineEdit*>(editor)->setReadOnly(field.readOnly);
            break;
        }
        case FieldType::Integer:
        default:
        {
            editor = new QSpinBox(parent);
            qobject_cast<QSpinBox*>(editor)->setRange(-100000000, 100000000);
            break;
        }
    }

    installWheelInputGuard(editor);
    return editor;
}

void setFieldEditorValue(QWidget* editor, const FieldDefinition& field, const QVariant& value)
{
    if (field.type == FieldType::Float)
        qobject_cast<QDoubleSpinBox*>(editor)->setValue(value.toDouble());
    else if (field.type == FieldType::String)
        qobject_cast<QLineEdit*>(editor)->setText(value.toString());
    else
        qobject_cast<QSpinBox*>(editor)->setValue(value.toInt());
}

QVariant fieldEditorValue(QWidget* editor, const FieldDefinition& field)
{
    if (field.type == FieldType::Float)
        return qobject_cast<QDoubleSpinBox*>(editor)->value();
    if (field.type == FieldType::String)
        return qobject_cast<QLineEdit*>(editor)->text();
    return qobject_cast<QSpinBox*>(editor)->value();
}
} // namespace

TableRowsEditorPage::TableRowsEditorPage(
    const TableRowsEditorConfig& config,
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    QWidget* parent)
    : EditorPage(connection, sqlOutput, parent)
    , _config(config)
    , _entryInput(new QLineEdit(this))
    , _table(new QTableWidget(this))
{
    _entryInput->setPlaceholderText(_config.entryPlaceholder);

    auto* browseButton = new QPushButton(tr("Browse..."), this);
    auto* loadButton = new QPushButton(tr("Load"), this);
    auto* addButton = new QPushButton(tr("Add row"), this);
    auto* deleteButton = new QPushButton(tr("Delete row"), this);
    QPushButton* guidSearchButton = nullptr;
    if (_config.guidSearchType != SpawnGuidSearchType::None)
        guidSearchButton = new QPushButton(tr("Find GUID..."), this);

    auto* searchRow = new QHBoxLayout;
    searchRow->addWidget(new QLabel(_config.filterLabel, this));
    searchRow->addWidget(_entryInput, 1);
    if (!_config.secondaryFilterOptions.isEmpty())
    {
        _secondaryFilter = new QComboBox(this);
        for (const SecondaryFilterOption& option : _config.secondaryFilterOptions)
            _secondaryFilter->addItem(option.label, option.value);
        const int defaultIndex = _secondaryFilter->findData(_config.defaultSecondaryFilter);
        if (defaultIndex >= 0)
            _secondaryFilter->setCurrentIndex(defaultIndex);
        installWheelInputGuard(_secondaryFilter);
        searchRow->addWidget(new QLabel(_config.secondaryFilterLabel, this));
        searchRow->addWidget(_secondaryFilter);
    }
    searchRow->addWidget(browseButton);
    searchRow->addWidget(loadButton);
    searchRow->addWidget(addButton);
    searchRow->addWidget(deleteButton);
    if (guidSearchButton)
        searchRow->addWidget(guidSearchButton);

    _table->setSelectionBehavior(QAbstractItemView::SelectRows);
    _table->setAlternatingRowColors(true);
    _table->horizontalHeader()->setStretchLastSection(true);

    _relatedLinksHost = new QWidget(this);
    _relatedLinksLayout = new QHBoxLayout(_relatedLinksHost);
    _relatedLinksLayout->setContentsMargins(0, 0, 0, 0);
    _relatedLinksHost->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    _relatedLinksHost->setVisible(false);

    auto* info = new QLabel(_config.infoText, this);
    info->setWordWrap(true);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(info);
    layout->addLayout(searchRow);
    layout->addWidget(_relatedLinksHost);
    layout->addWidget(_table, 1);

    connect(browseButton, &QPushButton::clicked, this, &TableRowsEditorPage::onBrowseEntry);
    connect(loadButton, &QPushButton::clicked, this, &TableRowsEditorPage::onLoadClicked);
    connect(addButton, &QPushButton::clicked, this, &TableRowsEditorPage::onAddRow);
    connect(deleteButton, &QPushButton::clicked, this, &TableRowsEditorPage::onDeleteRow);
    if (guidSearchButton)
    {
        connect(guidSearchButton, &QPushButton::clicked, this, [this]()
        {
            QVariantMap context;
            context.insert(
                QStringLiteral("table"),
                _config.guidSearchType == SpawnGuidSearchType::Gameobject ? QStringLiteral("gameobject")
                                                                          : QStringLiteral("creature"));
            context.insert(QStringLiteral("search"), true);
            emit navigationRequested(QStringLiteral("guid_search"), context);
        });
    }
    connect(_entryInput, &QLineEdit::returnPressed, this, &TableRowsEditorPage::onLoadClicked);
    connect(_table, &QTableWidget::cellChanged, this, &TableRowsEditorPage::onCellChanged);
}

bool TableRowsEditorPage::hasUnsavedChanges() const
{
    return !DatabaseRowUtils::rowVectorsEqual(_currentRows, _originalRows);
}

EntityContextKind TableRowsEditorPage::sharedEntityContextKind() const
{
    return _config.entityContextKind;
}

QString TableRowsEditorPage::currentSharedEntityEntry() const
{
    if (_config.entityContextKind == EntityContextKind::None || !_entryInput)
        return {};
    return _entryInput->text().trimmed();
}

void TableRowsEditorPage::reload()
{
    onLoadClicked();
}

void TableRowsEditorPage::applyNavigationContext(const QVariantMap& context)
{
    const QVariant entry = context.value(QStringLiteral("entry"));
    if (!entry.isValid())
        return;

    _entryInput->setText(entry.toString());
    if (_secondaryFilter)
    {
        const QVariant sourceType = context.value(QStringLiteral("source_type"));
        if (sourceType.isValid())
        {
            const int index = _secondaryFilter->findData(sourceType.toInt());
            if (index >= 0)
                _secondaryFilter->setCurrentIndex(index);
        }
    }

    if (context.value(QStringLiteral("load"), false).toBool())
        onLoadClicked();
    else
        refreshParentLink();
}

int TableRowsEditorPage::secondaryFilterValue() const
{
    if (!_secondaryFilter)
        return 0;
    return _secondaryFilter->currentData().toInt();
}

QString TableRowsEditorPage::browseSql(const QString& filter) const
{
    switch (_config.browseType)
    {
        case RowsBrowseType::Creature:
            return EntitySearchQueries::creature(connection(), filter);
        case RowsBrowseType::GameObject:
            return EntitySearchQueries::gameobject(connection(), filter);
        case RowsBrowseType::Item:
            return EntitySearchQueries::item(connection(), filter);
        case RowsBrowseType::GossipMenu:
            if (filter.isEmpty())
            {
                return QStringLiteral(
                    "SELECT DISTINCT gm.MenuID AS entry, "
                    "CONCAT(COUNT(*), ' texts', "
                    "IFNULL(CONCAT(' — ', LEFT(MAX(nt.text0_0), 60)), '')) AS name "
                    "FROM gossip_menu gm "
                    "LEFT JOIN npc_text nt ON gm.TextID = nt.ID "
                    "GROUP BY gm.MenuID ORDER BY gm.MenuID LIMIT %1")
                    .arg(EntitySearchQueries::DefaultListingLimit);
            }
            return QStringLiteral(
                       "SELECT DISTINCT gm.MenuID AS entry, "
                       "CONCAT(COUNT(*), ' texts', "
                       "IFNULL(CONCAT(' — ', LEFT(MAX(nt.text0_0), 60)), '')) AS name "
                       "FROM gossip_menu gm "
                       "LEFT JOIN npc_text nt ON gm.TextID = nt.ID "
                       "WHERE CAST(gm.MenuID AS CHAR) LIKE '%%%1%%' "
                       "OR nt.text0_0 LIKE '%%%1%%' "
                       "GROUP BY gm.MenuID ORDER BY gm.MenuID LIMIT 50")
                .arg(connection()->escapeString(filter));
        case RowsBrowseType::ItemEnchantmentEntry:
            if (filter.isEmpty())
            {
                return QStringLiteral(
                    "SELECT entry, name FROM ("
                    "  SELECT DISTINCT iet.entry AS entry, "
                    "    CONCAT('Random property/suffix ', iet.entry, ' (', COUNT(*), ' rows)') AS name "
                    "  FROM item_enchantment_template iet "
                    "  GROUP BY iet.entry "
                    "  UNION "
                    "  SELECT DISTINCT it.RandomProperty AS entry, CONCAT(it.name, ' [RandomProperty]') AS name "
                    "  FROM item_template it "
                    "  WHERE it.RandomProperty > 0 "
                    "  UNION "
                    "  SELECT DISTINCT it.RandomSuffix AS entry, CONCAT(it.name, ' [RandomSuffix]') AS name "
                    "  FROM item_template it "
                    "  WHERE it.RandomSuffix > 0"
                    ") AS matches ORDER BY entry LIMIT %1")
                    .arg(EntitySearchQueries::DefaultListingLimit);
            }
            return QStringLiteral(
                       "SELECT entry, name FROM ("
                       "  SELECT DISTINCT iet.entry AS entry, "
                       "    CONCAT('Random property/suffix ', iet.entry, ' (', COUNT(*), ' rows)') AS name "
                       "  FROM item_enchantment_template iet "
                       "  WHERE CAST(iet.entry AS CHAR) LIKE '%%%1%%' "
                       "  GROUP BY iet.entry "
                       "  UNION "
                       "  SELECT DISTINCT it.RandomProperty AS entry, CONCAT(it.name, ' [RandomProperty]') AS name "
                       "  FROM item_template it "
                       "  WHERE it.RandomProperty > 0 AND (CAST(it.RandomProperty AS CHAR) LIKE '%%%1%%' OR it.name LIKE '%%%1%%') "
                       "  UNION "
                       "  SELECT DISTINCT it.RandomSuffix AS entry, CONCAT(it.name, ' [RandomSuffix]') AS name "
                       "  FROM item_template it "
                       "  WHERE it.RandomSuffix > 0 AND (CAST(it.RandomSuffix AS CHAR) LIKE '%%%1%%' OR it.name LIKE '%%%1%%')"
                       ") AS matches ORDER BY entry LIMIT 50")
                .arg(connection()->escapeString(filter));
        case RowsBrowseType::Quest:
            return EntitySearchQueries::quest(connection(), filter);
        case RowsBrowseType::WaypointDataPath:
            return EntitySearchQueries::waypointDataPath(connection(), filter);
        case RowsBrowseType::SmartAiWaypointPath:
            return EntitySearchQueries::smartAiWaypointPath(connection(), filter);
        case RowsBrowseType::WaypointScriptId:
            return EntitySearchQueries::waypointScriptId(connection(), filter);
    }

    return EntitySearchQueries::creature(connection(), filter);
}

void TableRowsEditorPage::onBrowseEntry()
{
    QString selectedId;
    const auto provider = [this](const QString& filter) { return browseSql(filter); };
    if (!EntitySearchDialog::pick(
            connection(),
            _config.browseTitle,
            _config.browseIdColumn,
            provider,
            &selectedId,
            this,
            _entryInput->text().trimmed()))
    {
        return;
    }

    _entryInput->setText(selectedId);
    onLoadClicked();
}

void TableRowsEditorPage::onLoadClicked()
{
    const QString entry = _entryInput->text().trimmed();
    if (entry.isEmpty())
    {
        QMessageBox::information(this, _config.title, tr("Enter an entry ID."));
        return;
    }

    QString sql;
    if (!_config.loadSql.isEmpty())
    {
        sql = _config.loadSql.arg(entry);
    }
    else if (!_config.secondaryFilterColumn.isEmpty())
    {
        sql = QStringLiteral("SELECT * FROM `%1` WHERE `%2` = %3 AND `%4` = %5 ORDER BY 1")
            .arg(_config.tableName, _config.filterColumn, entry, _config.secondaryFilterColumn)
            .arg(secondaryFilterValue());
    }
    else
    {
        sql = QStringLiteral("SELECT * FROM `%1` WHERE `%2` = %3 ORDER BY 1")
            .arg(_config.tableName, _config.filterColumn, entry);
    }

    QString errorMessage;
    const DatabaseResult rows = connection()->query(sql, &errorMessage);
    if (!errorMessage.isEmpty())
    {
        QMessageBox::critical(this, _config.title, errorMessage);
        return;
    }

    _originalRows.clear();
    for (const DatabaseRow& row : rows)
        _originalRows.append(enrichDisplayFields(row));
    _currentRows = _originalRows;

    populateTable();
    rebaselineLoadedRows();
    refreshGeneratedSql();
    refreshParentLink();
    emit unsavedChangesChanged(false);
    emit statusMessage(tr("Loaded %1 rows.").arg(_currentRows.size()));

    if (_config.entityContextKind != EntityContextKind::None)
    {
        const QString entry = _entryInput->text().trimmed();
        if (!entry.isEmpty() && entry != QStringLiteral("0"))
            emit activeEntityEntryChanged(_config.entityContextKind, entry);
    }
}

void TableRowsEditorPage::refreshParentLink()
{
    while (QLayoutItem* item = _relatedLinksLayout->takeAt(0))
    {
        if (QWidget* widget = item->widget())
            widget->deleteLater();
        delete item;
    }

    const QString entry = _entryInput->text().trimmed();
    if (entry.isEmpty())
    {
        _relatedLinksHost->setVisible(false);
        return;
    }

    bool hasLinks = false;
    auto addRelatedLabelIfNeeded = [this, &hasLinks]()
    {
        if (!hasLinks)
            _relatedLinksLayout->addWidget(new QLabel(tr("Related:"), _relatedLinksHost));
    };

    if (!_config.parentEditorId.isEmpty())
    {
        addRelatedLabelIfNeeded();
        auto* button = new QPushButton(_config.parentLabel, _relatedLinksHost);
        connect(button, &QPushButton::clicked, this, [this, entry]()
        {
            QVariantMap context;
            context.insert(QStringLiteral("entry"), entry);
            context.insert(QStringLiteral("load"), true);
            emit navigationRequested(_config.parentEditorId, context);
        });
        _relatedLinksLayout->addWidget(button);
        hasLinks = true;
    }

    if (!_config.childEditorId.isEmpty())
    {
        addRelatedLabelIfNeeded();
        auto* button = new QPushButton(_config.childLabel, _relatedLinksHost);
        connect(button, &QPushButton::clicked, this, [this, entry]()
        {
            QVariantMap context;
            context.insert(QStringLiteral("entry"), entry);
            context.insert(QStringLiteral("load"), true);
            emit navigationRequested(_config.childEditorId, context);
        });
        _relatedLinksLayout->addWidget(button);
        hasLinks = true;
    }

    for (const RelatedEditorLinkConfig& related : _config.relatedEditors)
    {
        QString linkEntry = entry;
        if (!related.valueFromColumn.isEmpty())
        {
            linkEntry.clear();
            for (const DatabaseRow& row : _currentRows)
            {
                const int value = row.value(related.valueFromColumn).toInt();
                if (value > 0)
                {
                    linkEntry = QString::number(value);
                    break;
                }
            }
            if (linkEntry.isEmpty())
                continue;
        }

        addRelatedLabelIfNeeded();
        auto* button = new QPushButton(related.label, _relatedLinksHost);
        connect(button, &QPushButton::clicked, this, [this, related, linkEntry]()
        {
            QVariantMap context;
            context.insert(QStringLiteral("entry"), linkEntry);
            context.insert(QStringLiteral("load"), true);
            emit navigationRequested(related.editorId, context);
        });
        _relatedLinksLayout->addWidget(button);
        hasLinks = true;
    }

    if (!hasLinks)
    {
        _relatedLinksHost->setVisible(false);
        return;
    }

    _relatedLinksLayout->addStretch();
    _relatedLinksHost->setVisible(true);
}

void TableRowsEditorPage::rebaselineLoadedRows()
{
    QVector<DatabaseRow> rows;
    rows.reserve(_table->rowCount());
    for (int rowIndex = 0; rowIndex < _table->rowCount(); ++rowIndex)
        rows.append(enrichDisplayFields(rowFromTable(rowIndex)));

    _originalRows = rows;
    _currentRows = rows;
}

void TableRowsEditorPage::populateTable()
{
    _loadingTable = true;
    _table->clear();
    _table->setColumnCount(_config.fields.size());
    _table->setRowCount(_currentRows.size());

    QStringList headers;
    for (const FieldDefinition& field : _config.fields)
        headers << field.name;
    _table->setHorizontalHeaderLabels(headers);

    for (int rowIndex = 0; rowIndex < _currentRows.size(); ++rowIndex)
        setTableRow(rowIndex, _currentRows.at(rowIndex));

    _table->resizeColumnsToContents();
    installWheelInputGuardDeep(_table);
    _loadingTable = false;
}

void TableRowsEditorPage::setTableRow(int rowIndex, const DatabaseRow& row)
{
    for (int columnIndex = 0; columnIndex < _config.fields.size(); ++columnIndex)
    {
        const FieldDefinition& field = _config.fields.at(columnIndex);
        const QVariant value = row.value(field.name);
        const QString tooltip = buildFieldTooltip(field);

        if (field.readOnly || field.name.endsWith(QStringLiteral("_preview")) || field.name.endsWith(QStringLiteral("_name")))
        {
            auto* item = new QTableWidgetItem(value.toString());
            item->setFlags(item->flags() & ~Qt::ItemIsEditable);
            if (!tooltip.isEmpty())
                item->setToolTip(tooltip);
            _table->setItem(rowIndex, columnIndex, item);
            continue;
        }

        QWidget* editor = createFieldEditor(field, _table);
        setFieldEditorValue(editor, field, value);
        if (!tooltip.isEmpty())
            editor->setToolTip(tooltip);

        if (auto* spinBox = qobject_cast<QSpinBox*>(editor))
        {
            connect(spinBox, qOverload<int>(&QSpinBox::valueChanged), this, [this, rowIndex, columnIndex](int)
            {
                onCellChanged(rowIndex, columnIndex);
            });
        }
        else if (auto* doubleSpinBox = qobject_cast<QDoubleSpinBox*>(editor))
        {
            connect(doubleSpinBox, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this, rowIndex, columnIndex](double)
            {
                onCellChanged(rowIndex, columnIndex);
            });
        }
        else if (auto* lineEdit = qobject_cast<QLineEdit*>(editor))
        {
            connect(lineEdit, &QLineEdit::textEdited, this, [this, rowIndex, columnIndex](const QString&)
            {
                onCellChanged(rowIndex, columnIndex);
            });
        }

        _table->setCellWidget(rowIndex, columnIndex, editor);
    }
}

QString TableRowsEditorPage::buildFieldTooltip(const FieldDefinition& field) const
{
    return field.tooltip;
}

DatabaseRow TableRowsEditorPage::enrichDisplayFields(const DatabaseRow& row) const
{
    DatabaseRow enriched = row;
    for (const FieldDefinition& field : _config.fields)
    {
        if (field.entityRef.isEmpty())
            continue;

        const QString displayColumn = field.name + QStringLiteral("_name");
        bool hasDisplayColumn = false;
        for (const FieldDefinition& candidate : _config.fields)
        {
            if (candidate.name == displayColumn)
            {
                hasDisplayColumn = true;
                break;
            }
        }

        if (!hasDisplayColumn)
            continue;

        const int entityId = row.value(field.name).toInt();
        enriched.insert(
            displayColumn,
            EntityNameResolver::resolve(connection(), field.entityRef, entityId));
    }
    return enriched;
}

DatabaseRow TableRowsEditorPage::rowFromTable(int rowIndex) const
{
    DatabaseRow row;
    for (int columnIndex = 0; columnIndex < _config.fields.size(); ++columnIndex)
    {
        const FieldDefinition& field = _config.fields.at(columnIndex);
        if (field.readOnly || field.name.endsWith(QStringLiteral("_preview")) || field.name.endsWith(QStringLiteral("_name")))
            continue;

        if (QWidget* editor = _table->cellWidget(rowIndex, columnIndex))
            row.insert(field.name, fieldEditorValue(editor, field));
        else if (QTableWidgetItem* item = _table->item(rowIndex, columnIndex))
            row.insert(field.name, item->text());
    }
    return row;
}

DatabaseRow TableRowsEditorPage::databaseRowFrom(const DatabaseRow& row) const
{
    DatabaseRow dbRow = row;
    for (const FieldDefinition& field : _config.fields)
    {
        if (field.readOnly || field.name.endsWith(QStringLiteral("_preview")) || field.name.endsWith(QStringLiteral("_name")))
            dbRow.remove(field.name);
    }
    return dbRow;
}

void TableRowsEditorPage::onCellChanged(int row, int column)
{
    Q_UNUSED(column);
    if (_loadingTable || row < 0 || row >= _currentRows.size())
        return;

    DatabaseRow updated = enrichDisplayFields(rowFromTable(row));
    const DatabaseRow& previous = _currentRows.at(row);
    for (const QString& keyColumn : _config.keyColumns)
    {
        if (!updated.contains(keyColumn) && previous.contains(keyColumn))
            updated.insert(keyColumn, previous.value(keyColumn));
    }
    if (_config.injectFilterOnAdd && !_config.filterColumn.isEmpty() && !updated.contains(_config.filterColumn))
    {
        const QString entry = _entryInput->text().trimmed();
        if (!entry.isEmpty())
            updated.insert(_config.filterColumn, entry);
    }
    _currentRows[row] = updated;
    refreshGeneratedSql();
    emit unsavedChangesChanged(hasUnsavedChanges());
}

void TableRowsEditorPage::onAddRow()
{
    const QString entry = _entryInput->text().trimmed();
    if (entry.isEmpty())
    {
        QMessageBox::information(this, _config.title, tr("Load or enter an entry first."));
        return;
    }

    DatabaseRow row;
    if (_config.injectFilterOnAdd && !_config.filterColumn.isEmpty())
        row.insert(_config.filterColumn, entry);
    if (!_config.secondaryFilterColumn.isEmpty())
        row.insert(_config.secondaryFilterColumn, secondaryFilterValue());
    for (const FieldDefinition& field : _config.fields)
    {
        if (field.readOnly || field.name.endsWith(QStringLiteral("_preview")) || field.name.endsWith(QStringLiteral("_name")))
            continue;
        if (_config.injectFilterOnAdd && field.name == _config.filterColumn)
            continue;

        if (field.type == FieldType::String)
            row.insert(field.name, QString());
        else if (field.type == FieldType::Float)
            row.insert(field.name, 0.0);
        else
            row.insert(field.name, 0);
    }

    _currentRows.append(enrichDisplayFields(row));
    populateTable();
    refreshGeneratedSql();
    refreshParentLink();
    emit unsavedChangesChanged(true);
}

void TableRowsEditorPage::onDeleteRow()
{
    const int row = _table->currentRow();
    if (row < 0 || row >= _currentRows.size())
        return;

    _currentRows.removeAt(row);
    populateTable();
    refreshGeneratedSql();
    emit unsavedChangesChanged(hasUnsavedChanges());
}

void TableRowsEditorPage::refreshGeneratedSql()
{
    const QString entry = _entryInput->text().trimmed();
    if (entry.isEmpty())
    {
        sqlOutput()->clearQueries();
        return;
    }

    const QString table = _config.tableName;
    QString deleteWhere = QStringLiteral("`%1` = %2").arg(_config.filterColumn, entry);
    if (!_config.secondaryFilterColumn.isEmpty())
        deleteWhere += QStringLiteral(" AND `%1` = %2").arg(_config.secondaryFilterColumn).arg(secondaryFilterValue());

    QString fullQuery;
    if (!_config.deleteSql.isEmpty())
        fullQuery = _config.deleteSql.arg(entry) + QStringLiteral("\n");
    else
        fullQuery = QStringLiteral("DELETE FROM `%1` WHERE %2;\n").arg(table, deleteWhere);
    for (const DatabaseRow& row : _currentRows)
    {
        const DatabaseRow dbRow = databaseRowFrom(row);
        fullQuery += SqlQueryBuilder::buildFullInsert(
                          table,
                          dbRow,
                          connection(),
                          SqlQueryBuilder::columnOrderFromFields(dbRow, _config.fields))
            + QStringLiteral("\n");
    }

    QStringList diffQueries;
    for (const DatabaseRow& current : _currentRows)
    {
        DatabaseRow keyColumns;
        for (const QString& keyColumn : _config.keyColumns)
            keyColumns.insert(keyColumn, current.value(keyColumn));

        DatabaseRow original;
        for (const DatabaseRow& candidate : _originalRows)
        {
            bool matches = true;
            for (const QString& keyColumn : _config.keyColumns)
            {
                if (candidate.value(keyColumn) != keyColumns.value(keyColumn))
                {
                    matches = false;
                    break;
                }
            }
            if (matches)
            {
                original = candidate;
                break;
            }
        }

        const DatabaseRow dbCurrent = databaseRowFrom(current);
        if (original.isEmpty())
        {
            diffQueries << SqlQueryBuilder::buildFullInsert(
                table,
                dbCurrent,
                connection(),
                SqlQueryBuilder::columnOrderFromFields(dbCurrent, _config.fields));
            continue;
        }

        const QString update = SqlQueryBuilder::buildDiffUpdateWithKeys(
            table, keyColumns, databaseRowFrom(original), dbCurrent, connection());
        if (!update.isEmpty())
            diffQueries << update;
    }

    for (const DatabaseRow& original : _originalRows)
    {
        bool stillExists = false;
        for (const DatabaseRow& current : _currentRows)
        {
            bool matches = true;
            for (const QString& keyColumn : _config.keyColumns)
            {
                if (current.value(keyColumn) != original.value(keyColumn))
                {
                    matches = false;
                    break;
                }
            }
            if (matches)
            {
                stillExists = true;
                break;
            }
        }

        if (!stillExists)
        {
            QStringList whereParts;
            for (const QString& keyColumn : _config.keyColumns)
            {
                whereParts << QStringLiteral("`%1` = %2").arg(keyColumn, original.value(keyColumn).toString());
            }
            diffQueries << QStringLiteral("DELETE FROM `%1` WHERE %2;").arg(table, whereParts.join(QStringLiteral(" AND ")));
        }
    }

    if (_currentRows.isEmpty() && !_originalRows.isEmpty() && diffQueries.isEmpty())
    {
        if (!_config.deleteSql.isEmpty())
            diffQueries << _config.deleteSql.arg(entry);
        else
            diffQueries << QStringLiteral("DELETE FROM `%1` WHERE %2;").arg(table, deleteWhere);
    }

    sqlOutput()->setFullQuery(fullQuery.trimmed());
    sqlOutput()->setDiffQuery(diffQueries.join(QStringLiteral("\n")));
}
