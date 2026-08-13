#include "LootTemplateEditorPage.h"

#include "core/DatabaseRowUtils.h"
#include "core/EntitySearchQueries.h"
#include "core/EditorCrossReferences.h"
#include "core/SqlQueryBuilder.h"
#include "core/TableMetadata.h"
#include "ui/EntitySearchDialog.h"
#include "ui/EditorUiStyle.h"
#include "ui/WheelInputGuard.h"
#include "ui/SqlOutputWidget.h"

#include <QDoubleSpinBox>
#include <QGroupBox>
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

LootTemplateEditorPage::LootTemplateEditorPage(
    const LootEditorConfig& config,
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
    auto* loadButton = new QPushButton(tr("Load loot"), this);
    auto* addButton = new QPushButton(tr("Add row"), this);
    auto* deleteButton = new QPushButton(tr("Delete row"), this);

    auto* searchRow = new QHBoxLayout;
    const QString entryLabel = _config.creatureLootEntryColumn.isEmpty()
        ? tr("Entry:")
        : tr("Creature entry:");
    searchRow->addWidget(new QLabel(entryLabel, this));
    searchRow->addWidget(_entryInput, 1);
    searchRow->addWidget(browseButton);
    searchRow->addWidget(loadButton);
    searchRow->addWidget(addButton);
    searchRow->addWidget(deleteButton);

    if (!_config.creatureLootEntryColumn.isEmpty())
    {
        _resolvedLootLabel = new QLabel(this);
        _resolvedLootLabel->setWordWrap(true);
        EditorUiStyle::applySecondaryCaptionStyle(_resolvedLootLabel);
    }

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
    if (_resolvedLootLabel)
        layout->addWidget(_resolvedLootLabel);
    layout->addWidget(_relatedLinksHost);
    layout->addWidget(_table, 2);

    _referenceGroup = new QGroupBox(tr("Reference Loot"), this);
    _referenceGroup->setVisible(false);
    auto* referenceLayout = new QVBoxLayout(_referenceGroup);
    auto* referenceButtons = new QHBoxLayout;
    auto* addReferenceButton = new QPushButton(tr("Add reference row"), _referenceGroup);
    auto* deleteReferenceButton = new QPushButton(tr("Delete reference row"), _referenceGroup);
    referenceButtons->addWidget(addReferenceButton);
    referenceButtons->addWidget(deleteReferenceButton);
    referenceButtons->addStretch();
    _referenceTable = new QTableWidget(_referenceGroup);
    _referenceTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    _referenceTable->setAlternatingRowColors(true);
    referenceLayout->addLayout(referenceButtons);
    referenceLayout->addWidget(_referenceTable);
    layout->addWidget(_referenceGroup, 1);

    connect(addReferenceButton, &QPushButton::clicked, this, &LootTemplateEditorPage::onAddReferenceRow);
    connect(deleteReferenceButton, &QPushButton::clicked, this, &LootTemplateEditorPage::onDeleteReferenceRow);
    connect(_table, &QTableWidget::itemSelectionChanged, this, &LootTemplateEditorPage::onSelectionChanged);
    connect(browseButton, &QPushButton::clicked, this, &LootTemplateEditorPage::onBrowseEntry);
    connect(loadButton, &QPushButton::clicked, this, &LootTemplateEditorPage::onLoadClicked);
    connect(addButton, &QPushButton::clicked, this, &LootTemplateEditorPage::onAddRow);
    connect(deleteButton, &QPushButton::clicked, this, &LootTemplateEditorPage::onDeleteRow);
    connect(_entryInput, &QLineEdit::returnPressed, this, &LootTemplateEditorPage::onLoadClicked);
    connect(_table, &QTableWidget::cellChanged, this, &LootTemplateEditorPage::onCellChanged);
    connect(_referenceTable, &QTableWidget::cellChanged, this, &LootTemplateEditorPage::onReferenceCellChanged);
}

bool LootTemplateEditorPage::hasUnsavedChanges() const
{
    if (!DatabaseRowUtils::rowVectorsEqual(_currentRows, _originalRows))
        return true;
    if (_activeReferenceId > 0 && !DatabaseRowUtils::rowVectorsEqual(_referenceCurrentRows, _referenceOriginalRows))
        return true;
    return false;
}

EntityContextKind LootTemplateEditorPage::sharedEntityContextKind() const
{
    return _config.entityContextKind;
}

QString LootTemplateEditorPage::currentSharedEntityEntry() const
{
    if (_config.entityContextKind == EntityContextKind::None || !_entryInput)
        return {};
    return creatureFilterEntry();
}

void LootTemplateEditorPage::reload()
{
    onLoadClicked();
}

void LootTemplateEditorPage::applyNavigationContext(const QVariantMap& context)
{
    const QVariant entry = context.value(QStringLiteral("entry"));
    if (!entry.isValid())
        return;

    _entryInput->setText(entry.toString());
    if (context.value(QStringLiteral("load"), false).toBool())
        onLoadClicked();
    else
        refreshParentLink();
}

QString LootTemplateEditorPage::creatureFilterEntry() const
{
    return _entryInput->text().trimmed();
}

QString LootTemplateEditorPage::activeLootEntry() const
{
    if (!_config.creatureLootEntryColumn.isEmpty())
        return _resolvedLootEntry;
    return creatureFilterEntry();
}

bool LootTemplateEditorPage::resolveLootEntry(QString* errorMessage)
{
    _resolvedLootEntry.clear();
    refreshResolvedLootLabel();

    const QString creatureEntry = creatureFilterEntry();
    if (creatureEntry.isEmpty())
        return false;

    if (_config.creatureLootEntryColumn.isEmpty())
    {
        _resolvedLootEntry = creatureEntry;
        return true;
    }

    const DatabaseResult rows = connection()->query(
        QStringLiteral("SELECT `%1` AS loot_entry FROM `creature_template` WHERE `entry` = %2 LIMIT 1")
            .arg(_config.creatureLootEntryColumn, creatureEntry),
        errorMessage);

    if (!errorMessage->isEmpty())
        return false;

    if (rows.isEmpty())
    {
        *errorMessage = tr("Creature template %1 was not found.").arg(creatureEntry);
        return false;
    }

    _resolvedLootEntry = rows.first().value(QStringLiteral("loot_entry")).toString();
    refreshResolvedLootLabel();

    if (_resolvedLootEntry.isEmpty() || _resolvedLootEntry == QStringLiteral("0"))
    {
        *errorMessage = tr("Creature %1 has no %2 set on creature_template.")
            .arg(creatureEntry, _config.creatureLootEntryColumn);
        return false;
    }

    return true;
}

void LootTemplateEditorPage::refreshResolvedLootLabel()
{
    if (!_resolvedLootLabel)
        return;

    if (_config.creatureLootEntryColumn.isEmpty())
    {
        _resolvedLootLabel->clear();
        return;
    }

    if (_resolvedLootEntry.isEmpty())
    {
        _resolvedLootLabel->setText(
            tr("Loot template entry will be resolved from creature_template.%1 when loaded.")
                .arg(_config.creatureLootEntryColumn));
        return;
    }

    _resolvedLootLabel->setText(
        tr("Using loot template entry %1 from creature_template.%2.")
            .arg(_resolvedLootEntry, _config.creatureLootEntryColumn));
}

QString LootTemplateEditorPage::loadSql() const
{
    const QString lootEntry = activeLootEntry();
    return QStringLiteral(
               "SELECT lt.entry, lt.item, it.name AS item_name, lt.ChanceOrQuestChance, lt.lootmode, "
               "lt.groupid, lt.mincountOrRef, lt.maxcount "
               "FROM `%1` lt "
               "LEFT JOIN item_template it ON lt.item = it.entry "
               "WHERE lt.entry = %2%3 ORDER BY lt.item")
        .arg(_config.tableName, lootEntry, _config.loadFilterSuffix);
}

QString LootTemplateEditorPage::browseSql(const QString& filter) const
{
    switch (_config.browseType)
    {
        case LootBrowseType::Creature:
            return EntitySearchQueries::creature(connection(), filter);
        case LootBrowseType::GameObject:
            return EntitySearchQueries::gameobject(connection(), filter);
        case LootBrowseType::Reference:
            return EntitySearchQueries::lootTemplate(connection(), _config.tableName, filter);
        case LootBrowseType::Item:
        default:
            return EntitySearchQueries::item(connection(), filter);
    }
}

void LootTemplateEditorPage::onBrowseEntry()
{
    QString selectedId;
    const auto provider = [this](const QString& filter) { return browseSql(filter); };
    const QString idColumn = QStringLiteral("entry");
    if (!EntitySearchDialog::pick(
            connection(),
            _config.browseTitle,
            idColumn,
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

void LootTemplateEditorPage::onLoadClicked()
{
    const QString creatureEntry = creatureFilterEntry();
    if (creatureEntry.isEmpty())
    {
        QMessageBox::information(this, _config.title, tr("Enter an entry ID."));
        return;
    }

    QString errorMessage;
    if (!resolveLootEntry(&errorMessage))
    {
        if (!errorMessage.isEmpty())
            QMessageBox::critical(this, _config.title, errorMessage);
        return;
    }

    const DatabaseResult rows = connection()->query(loadSql(), &errorMessage);
    if (!errorMessage.isEmpty())
    {
        QMessageBox::critical(this, _config.title, errorMessage);
        return;
    }

    _originalRows.clear();
    for (const DatabaseRow& row : rows)
        _originalRows.append(row);
    _currentRows = _originalRows;

    _activeReferenceId = 0;
    _referenceOriginalRows.clear();
    _referenceCurrentRows.clear();
    _referenceGroup->setVisible(false);
    _referenceTable->clear();
    _referenceTable->setRowCount(0);

    populateTable();
    rebaselineLoadedRows();
    refreshGeneratedSql();
    refreshParentLink();
    emit unsavedChangesChanged(false);
    emit statusMessage(tr("Loaded %1 loot rows for entry %2.")
        .arg(_currentRows.size())
        .arg(activeLootEntry()));

    if (_config.entityContextKind != EntityContextKind::None)
    {
        const QString entry = creatureFilterEntry();
        if (!entry.isEmpty() && entry != QStringLiteral("0"))
            emit activeEntityEntryChanged(_config.entityContextKind, entry);
    }
}

void LootTemplateEditorPage::refreshParentLink()
{
    while (QLayoutItem* item = _relatedLinksLayout->takeAt(0))
    {
        if (QWidget* widget = item->widget())
            widget->deleteLater();
        delete item;
    }

    const QString entry = _entryInput->text().trimmed();
    const CrossReferenceLink parentLink = EditorCrossReferences::parentTemplateLinkForLootEditor(_config.editorId);
    if (entry.isEmpty() || parentLink.editorId.isEmpty())
    {
        _relatedLinksHost->setVisible(false);
        return;
    }

    _relatedLinksLayout->addWidget(new QLabel(tr("Related:"), _relatedLinksHost));
    auto* button = new QPushButton(parentLink.label, _relatedLinksHost);
    connect(button, &QPushButton::clicked, this, [this, parentLink, entry]()
    {
        QVariantMap context;
        context.insert(QStringLiteral("entry"), entry);
        context.insert(QStringLiteral("load"), true);
        emit navigationRequested(parentLink.editorId, context);
    });
    _relatedLinksLayout->addWidget(button);
    _relatedLinksLayout->addStretch();
    _relatedLinksHost->setVisible(true);
}

void LootTemplateEditorPage::populateTable()
{
    _loadingTable = true;

    const QVector<FieldDefinition> fields = TableMetadata::lootTemplateFields();
    _table->clear();
    _table->setColumnCount(fields.size());
    _table->setRowCount(_currentRows.size());

    QStringList headers;
    for (const FieldDefinition& field : fields)
        headers << field.name;
    _table->setHorizontalHeaderLabels(headers);

    for (int rowIndex = 0; rowIndex < _currentRows.size(); ++rowIndex)
        setTableRow(rowIndex, _currentRows.at(rowIndex));

    _table->resizeColumnsToContents();
    installWheelInputGuardDeep(_table);
    _loadingTable = false;
}

void LootTemplateEditorPage::setTableRow(int rowIndex, const DatabaseRow& row)
{
    const QVector<FieldDefinition> fields = TableMetadata::lootTemplateFields();
    for (int columnIndex = 0; columnIndex < fields.size(); ++columnIndex)
    {
        const FieldDefinition& field = fields.at(columnIndex);
        const QVariant value = row.value(field.name);

        if (field.readOnly || field.name == QStringLiteral("item_name"))
        {
            auto* item = new QTableWidgetItem(value.toString());
            item->setFlags(item->flags() & ~Qt::ItemIsEditable);
            if (!field.tooltip.isEmpty())
                item->setToolTip(field.tooltip);
            _table->setItem(rowIndex, columnIndex, item);
            continue;
        }

        QWidget* editor = createFieldEditor(field, _table);
        setFieldEditorValue(editor, field, value);
        if (!field.tooltip.isEmpty())
            editor->setToolTip(field.tooltip);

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

void LootTemplateEditorPage::setReferenceTableRow(int rowIndex, const DatabaseRow& row)
{
    const QVector<FieldDefinition> fields = TableMetadata::lootTemplateFields();
    for (int columnIndex = 0; columnIndex < fields.size(); ++columnIndex)
    {
        const FieldDefinition& field = fields.at(columnIndex);
        const QVariant value = row.value(field.name);

        if (field.readOnly || field.name == QStringLiteral("item_name"))
        {
            auto* item = new QTableWidgetItem(value.toString());
            item->setFlags(item->flags() & ~Qt::ItemIsEditable);
            if (!field.tooltip.isEmpty())
                item->setToolTip(field.tooltip);
            _referenceTable->setItem(rowIndex, columnIndex, item);
            continue;
        }

        QWidget* editor = createFieldEditor(field, _referenceTable);
        setFieldEditorValue(editor, field, value);
        if (!field.tooltip.isEmpty())
            editor->setToolTip(field.tooltip);

        if (auto* spinBox = qobject_cast<QSpinBox*>(editor))
        {
            connect(spinBox, qOverload<int>(&QSpinBox::valueChanged), this, [this, rowIndex, columnIndex](int)
            {
                onReferenceCellChanged(rowIndex, columnIndex);
            });
        }
        else if (auto* doubleSpinBox = qobject_cast<QDoubleSpinBox*>(editor))
        {
            connect(doubleSpinBox, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this, rowIndex, columnIndex](double)
            {
                onReferenceCellChanged(rowIndex, columnIndex);
            });
        }
        else if (auto* lineEdit = qobject_cast<QLineEdit*>(editor))
        {
            connect(lineEdit, &QLineEdit::textEdited, this, [this, rowIndex, columnIndex](const QString&)
            {
                onReferenceCellChanged(rowIndex, columnIndex);
            });
        }

        _referenceTable->setCellWidget(rowIndex, columnIndex, editor);
    }
}

DatabaseRow LootTemplateEditorPage::rowFromTable(int rowIndex) const
{
    DatabaseRow row;
    row.insert(QStringLiteral("entry"), activeLootEntry());

    const QVector<FieldDefinition> fields = TableMetadata::lootTemplateFields();
    for (int columnIndex = 0; columnIndex < fields.size(); ++columnIndex)
    {
        const FieldDefinition& field = fields.at(columnIndex);
        if (field.name == QStringLiteral("item_name"))
            continue;

        if (QWidget* editor = _table->cellWidget(rowIndex, columnIndex))
            row.insert(field.name, fieldEditorValue(editor, field));
        else if (QTableWidgetItem* item = _table->item(rowIndex, columnIndex))
            row.insert(field.name, item->text());
    }
    return row;
}

DatabaseRow LootTemplateEditorPage::databaseRowFrom(const DatabaseRow& row) const
{
    DatabaseRow dbRow = row;
    dbRow.remove(QStringLiteral("item_name"));
    return dbRow;
}

void LootTemplateEditorPage::onCellChanged(int row, int column)
{
    Q_UNUSED(column);
    if (_loadingTable || row < 0 || row >= _currentRows.size())
        return;

    _currentRows[row] = rowFromTable(row);
    refreshGeneratedSql();
    emit unsavedChangesChanged(hasUnsavedChanges());
}

void LootTemplateEditorPage::onAddRow()
{
    const QString entry = _entryInput->text().trimmed();
    if (entry.isEmpty())
    {
        QMessageBox::information(this, _config.title, tr("Load or enter an entry first."));
        return;
    }

    QString errorMessage;
    if (!resolveLootEntry(&errorMessage))
    {
        if (!errorMessage.isEmpty())
            QMessageBox::critical(this, _config.title, errorMessage);
        return;
    }

    DatabaseRow row;
    row.insert(QStringLiteral("entry"), activeLootEntry());
    row.insert(QStringLiteral("item"), 0);
    row.insert(QStringLiteral("ChanceOrQuestChance"), 100.0);
    row.insert(QStringLiteral("lootmode"), 1);
    row.insert(QStringLiteral("groupid"), 0);
    row.insert(QStringLiteral("mincountOrRef"), 1);
    row.insert(QStringLiteral("maxcount"), 1);

    _currentRows.append(row);
    populateTable();
    refreshGeneratedSql();
    emit unsavedChangesChanged(true);
}

void LootTemplateEditorPage::onDeleteRow()
{
    const int row = _table->currentRow();
    if (row < 0 || row >= _currentRows.size())
        return;

    _currentRows.removeAt(row);
    populateTable();
    refreshGeneratedSql();
    emit unsavedChangesChanged(hasUnsavedChanges());
}

void LootTemplateEditorPage::refreshGeneratedSql()
{
    const QString lootEntry = activeLootEntry();
    if (lootEntry.isEmpty())
    {
        sqlOutput()->clearQueries();
        return;
    }

    const QVector<FieldDefinition> lootFields = TableMetadata::lootTemplateFields();
    const QString table = _config.tableName;
    QString fullQuery = QStringLiteral("DELETE FROM `%1` WHERE `entry` = %2;\n").arg(table, lootEntry);
    for (const DatabaseRow& row : _currentRows)
    {
        const DatabaseRow dbRow = databaseRowFrom(row);
        fullQuery += SqlQueryBuilder::buildFullInsert(
                          table,
                          dbRow,
                          connection(),
                          SqlQueryBuilder::columnOrderFromFields(dbRow, lootFields))
            + QStringLiteral("\n");
    }

    QStringList diffQueries;
    for (const DatabaseRow& current : _currentRows)
    {
        const int item = current.value(QStringLiteral("item")).toInt();
        DatabaseRow original;
        for (const DatabaseRow& candidate : _originalRows)
        {
            if (candidate.value(QStringLiteral("item")).toInt() == item)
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
                SqlQueryBuilder::columnOrderFromFields(dbCurrent, lootFields));
            continue;
        }

        DatabaseRow keyColumns;
        keyColumns.insert(QStringLiteral("entry"), lootEntry);
        keyColumns.insert(QStringLiteral("item"), item);

        const QString update = SqlQueryBuilder::buildDiffUpdateWithKeys(
            table, keyColumns, databaseRowFrom(original), dbCurrent, connection());
        if (!update.isEmpty())
            diffQueries << update;
    }

    for (const DatabaseRow& original : _originalRows)
    {
        const int item = original.value(QStringLiteral("item")).toInt();
        bool stillExists = false;
        for (const DatabaseRow& current : _currentRows)
        {
            if (current.value(QStringLiteral("item")).toInt() == item)
            {
                stillExists = true;
                break;
            }
        }

        if (!stillExists)
        {
            diffQueries << QStringLiteral("DELETE FROM `%1` WHERE `entry` = %2 AND `item` = %3;")
                .arg(table, lootEntry, QString::number(item));
        }
    }

    if (_currentRows.isEmpty() && !_originalRows.isEmpty() && diffQueries.isEmpty())
        diffQueries << QStringLiteral("DELETE FROM `%1` WHERE `entry` = %2;").arg(table, lootEntry);

    refreshReferenceSql(diffQueries, fullQuery);

    sqlOutput()->setFullQuery(fullQuery.trimmed());
    sqlOutput()->setDiffQuery(diffQueries.join(QStringLiteral("\n")));
}

void LootTemplateEditorPage::onSelectionChanged()
{
    const int row = _table->currentRow();
    if (row < 0 || row >= _currentRows.size())
    {
        _referenceGroup->setVisible(false);
        _activeReferenceId = 0;
        return;
    }

    const int mincountOrRef = _currentRows.at(row).value(QStringLiteral("mincountOrRef")).toInt();
    if (mincountOrRef >= 0)
    {
        _referenceGroup->setVisible(false);
        _activeReferenceId = 0;
        return;
    }

    loadReferenceLoot(-mincountOrRef);
}

void LootTemplateEditorPage::loadReferenceLoot(int referenceId)
{
    _activeReferenceId = referenceId;
    _referenceGroup->setTitle(tr("Reference Loot (entry %1)").arg(referenceId));
    _referenceGroup->setVisible(true);

    QString errorMessage;
    const DatabaseResult rows = connection()->query(
        QStringLiteral(
            "SELECT rl.entry, rl.item, it.name AS item_name, rl.ChanceOrQuestChance, rl.lootmode, "
            "rl.groupid, rl.mincountOrRef, rl.maxcount "
            "FROM reference_loot_template rl "
            "LEFT JOIN item_template it ON rl.item = it.entry "
            "WHERE rl.entry = %1 ORDER BY rl.item")
            .arg(referenceId),
        &errorMessage);

    if (!errorMessage.isEmpty())
    {
        QMessageBox::critical(this, _config.title, errorMessage);
        return;
    }

    _referenceOriginalRows.clear();
    for (const DatabaseRow& dbRow : rows)
        _referenceOriginalRows.append(dbRow);
    _referenceCurrentRows = _referenceOriginalRows;
    populateReferenceTable();
    refreshGeneratedSql();
}

void LootTemplateEditorPage::populateReferenceTable()
{
    _loadingReferenceTable = true;
    const QVector<FieldDefinition> fields = TableMetadata::lootTemplateFields();
    _referenceTable->clear();
    _referenceTable->setColumnCount(fields.size());
    _referenceTable->setRowCount(_referenceCurrentRows.size());

    QStringList headers;
    for (const FieldDefinition& field : fields)
        headers << field.name;
    _referenceTable->setHorizontalHeaderLabels(headers);

    for (int rowIndex = 0; rowIndex < _referenceCurrentRows.size(); ++rowIndex)
        setReferenceTableRow(rowIndex, _referenceCurrentRows.at(rowIndex));

    _referenceTable->resizeColumnsToContents();
    installWheelInputGuardDeep(_referenceTable);
    _loadingReferenceTable = false;
}

DatabaseRow LootTemplateEditorPage::referenceRowFromTable(int rowIndex) const
{
    DatabaseRow row;
    row.insert(QStringLiteral("entry"), _activeReferenceId);

    const QVector<FieldDefinition> fields = TableMetadata::lootTemplateFields();
    for (int columnIndex = 0; columnIndex < fields.size(); ++columnIndex)
    {
        const FieldDefinition& field = fields.at(columnIndex);
        if (field.name == QStringLiteral("item_name"))
            continue;

        if (QWidget* editor = _referenceTable->cellWidget(rowIndex, columnIndex))
            row.insert(field.name, fieldEditorValue(editor, field));
        else if (QTableWidgetItem* item = _referenceTable->item(rowIndex, columnIndex))
            row.insert(field.name, item->text());
    }
    return row;
}

void LootTemplateEditorPage::onReferenceCellChanged(int row, int column)
{
    Q_UNUSED(column);
    if (_loadingReferenceTable || row < 0 || row >= _referenceCurrentRows.size())
        return;

    _referenceCurrentRows[row] = referenceRowFromTable(row);
    refreshGeneratedSql();
    emit unsavedChangesChanged(hasUnsavedChanges());
}

void LootTemplateEditorPage::onAddReferenceRow()
{
    if (_activeReferenceId <= 0)
        return;

    DatabaseRow row;
    row.insert(QStringLiteral("entry"), _activeReferenceId);
    row.insert(QStringLiteral("item"), 0);
    row.insert(QStringLiteral("ChanceOrQuestChance"), 100.0);
    row.insert(QStringLiteral("lootmode"), 1);
    row.insert(QStringLiteral("groupid"), 0);
    row.insert(QStringLiteral("mincountOrRef"), 1);
    row.insert(QStringLiteral("maxcount"), 1);

    _referenceCurrentRows.append(row);
    populateReferenceTable();
    refreshGeneratedSql();
    emit unsavedChangesChanged(true);
}

void LootTemplateEditorPage::onDeleteReferenceRow()
{
    const int row = _referenceTable->currentRow();
    if (row < 0 || row >= _referenceCurrentRows.size())
        return;

    _referenceCurrentRows.removeAt(row);
    populateReferenceTable();
    refreshGeneratedSql();
    emit unsavedChangesChanged(hasUnsavedChanges());
}

void LootTemplateEditorPage::refreshReferenceSql(QStringList& diffQueries, QString& fullQuery) const
{
    if (_activeReferenceId <= 0)
        return;

    const QString refTable = QStringLiteral("reference_loot_template");
    const QString refEntry = QString::number(_activeReferenceId);
    const QVector<FieldDefinition> lootFields = TableMetadata::lootTemplateFields();
    fullQuery += QStringLiteral("\nDELETE FROM `%1` WHERE `entry` = %2;\n").arg(refTable, refEntry);
    for (const DatabaseRow& row : _referenceCurrentRows)
    {
        const DatabaseRow dbRow = databaseRowFrom(row);
        fullQuery += SqlQueryBuilder::buildFullInsert(
                          refTable,
                          dbRow,
                          connection(),
                          SqlQueryBuilder::columnOrderFromFields(dbRow, lootFields))
            + QStringLiteral("\n");
    }

    for (const DatabaseRow& current : _referenceCurrentRows)
    {
        const int item = current.value(QStringLiteral("item")).toInt();
        DatabaseRow original;
        for (const DatabaseRow& candidate : _referenceOriginalRows)
        {
            if (candidate.value(QStringLiteral("item")).toInt() == item)
            {
                original = candidate;
                break;
            }
        }

        const DatabaseRow dbCurrent = databaseRowFrom(current);
        if (original.isEmpty())
        {
            diffQueries << SqlQueryBuilder::buildFullInsert(
                refTable,
                dbCurrent,
                connection(),
                SqlQueryBuilder::columnOrderFromFields(dbCurrent, lootFields));
            continue;
        }

        DatabaseRow keyColumns;
        keyColumns.insert(QStringLiteral("entry"), _activeReferenceId);
        keyColumns.insert(QStringLiteral("item"), item);

        const QString update = SqlQueryBuilder::buildDiffUpdateWithKeys(
            refTable, keyColumns, databaseRowFrom(original), dbCurrent, connection());
        if (!update.isEmpty())
            diffQueries << update;
    }

    for (const DatabaseRow& original : _referenceOriginalRows)
    {
        const int item = original.value(QStringLiteral("item")).toInt();
        bool stillExists = false;
        for (const DatabaseRow& current : _referenceCurrentRows)
        {
            if (current.value(QStringLiteral("item")).toInt() == item)
            {
                stillExists = true;
                break;
            }
        }

        if (!stillExists)
        {
            diffQueries << QStringLiteral("DELETE FROM `%1` WHERE `entry` = %2 AND `item` = %3;")
                .arg(refTable, refEntry, QString::number(item));
        }
    }
}

void LootTemplateEditorPage::rebaselineLoadedRows()
{
    QVector<DatabaseRow> rows;
    rows.reserve(_table->rowCount());
    for (int rowIndex = 0; rowIndex < _table->rowCount(); ++rowIndex)
    {
        DatabaseRow row = rowFromTable(rowIndex);
        if (rowIndex < _currentRows.size())
        {
            const QString itemName = _currentRows.at(rowIndex).value(QStringLiteral("item_name")).toString();
            if (!itemName.isEmpty())
                row.insert(QStringLiteral("item_name"), itemName);
        }
        rows.append(row);
    }

    _originalRows = rows;
    _currentRows = rows;
}
