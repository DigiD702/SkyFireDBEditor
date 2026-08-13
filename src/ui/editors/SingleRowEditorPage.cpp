#include "SingleRowEditorPage.h"

#include "core/DatabaseRowUtils.h"

#include "core/SqlQueryBuilder.h"
#include "core/StaticFieldOptions.h"
#include "core/EditorCrossReferences.h"
#include "core/EntityNameResolver.h"
#include "core/EntitySearchQueries.h"
#include "core/FieldTooltip.h"
#include "ui/EntitySearchDialog.h"
#include "ui/FlagValueEditor.h"
#include "ui/SmartScriptsEditorWidget.h"
#include "ui/SqlOutputWidget.h"
#include "ui/EditorUiStyle.h"
#include "ui/WheelInputGuard.h"

#include <QAbstractSpinBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QColor>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

SingleRowEditorPage::SingleRowEditorPage(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    const QString& tableName,
    const QString& idColumn,
    const QVector<FieldDefinition>& fields,
    QWidget* parent,
    int embeddedSmartAiSourceType,
    EntityContextKind entityContextKind)
    : EditorPage(connection, sqlOutput, parent)
    , _tableName(tableName)
    , _idColumn(idColumn)
    , _fields(fields)
    , _entityContextKind(entityContextKind)
{
    _searchInput = new QLineEdit(this);
    _searchInput->setPlaceholderText(tr("Enter ID or partial name"));

    auto* searchButton = new QPushButton(tr("Search"), this);
    auto* browseButton = new QPushButton(tr("Browse..."), this);
    auto* createButton = new QPushButton(tr("Create new"), this);
    auto* reloadButton = new QPushButton(tr("Reload"), this);

    auto* searchRow = new QHBoxLayout;
    searchRow->addWidget(new QLabel(tr("Search:"), this));
    searchRow->addWidget(_searchInput, 1);
    searchRow->addWidget(searchButton);
    searchRow->addWidget(browseButton);
    searchRow->addWidget(createButton);
    searchRow->addWidget(reloadButton);

    _scrollArea = new QScrollArea(this);
    _scrollArea->setWidgetResizable(true);

    auto* formHost = new QWidget(_scrollArea);
    _scrollArea->setWidget(formHost);

    _relatedLinksHost = new QWidget(this);
    auto* relatedOuterLayout = new QVBoxLayout(_relatedLinksHost);
    relatedOuterLayout->setContentsMargins(0, 0, 0, 6);
    relatedOuterLayout->setSpacing(4);

    auto* relatedCaption = new QLabel(tr("Related editors"), _relatedLinksHost);
    EditorUiStyle::applySecondaryCaptionStyle(relatedCaption);
    relatedOuterLayout->addWidget(relatedCaption);

    auto* relatedButtonHost = new QWidget(_relatedLinksHost);
    _relatedLinksLayout = new QGridLayout(relatedButtonHost);
    _relatedLinksLayout->setContentsMargins(0, 0, 0, 0);
    _relatedLinksLayout->setHorizontalSpacing(6);
    _relatedLinksLayout->setVerticalSpacing(4);
    relatedOuterLayout->addWidget(relatedButtonHost);

    _relatedLinksHost->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    _relatedLinksHost->setVisible(false);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(searchRow);
    layout->addWidget(_relatedLinksHost);

    if (embeddedSmartAiSourceType >= 0)
    {
        _tabs = new QTabWidget(this);
        auto* templateTab = new QWidget(_tabs);
        auto* templateLayout = new QVBoxLayout(templateTab);
        templateLayout->setContentsMargins(0, 0, 0, 0);
        templateLayout->addWidget(_scrollArea, 1);

        _smartAiWidget = new SmartScriptsEditorWidget(connection, sqlOutput, embeddedSmartAiSourceType, _tabs);
        _tabs->addTab(templateTab, tr("Template"));
        _tabs->addTab(_smartAiWidget, tr("SmartAI"));
        layout->addWidget(_tabs, 1);

        connect(_smartAiWidget, &SmartScriptsEditorWidget::unsavedChangesChanged, this, [this](bool)
        {
            refreshCombinedSql();
            emit unsavedChangesChanged(hasUnsavedChanges());
        });
        connect(_smartAiWidget, &SmartScriptsEditorWidget::statusMessage, this, &EditorPage::statusMessage);
        connect(_smartAiWidget, &SmartScriptsEditorWidget::navigationRequested, this, &EditorPage::navigationRequested);
        connect(_tabs, &QTabWidget::currentChanged, this, [this](int)
        {
            refreshCombinedSql();
        });
    }
    else
    {
        layout->addWidget(_scrollArea, 1);
    }

    buildForm();

    connect(searchButton, &QPushButton::clicked, this, &SingleRowEditorPage::searchById);
    connect(browseButton, &QPushButton::clicked, this, &SingleRowEditorPage::openBrowseDialog);
    connect(createButton, &QPushButton::clicked, this, &SingleRowEditorPage::createNewEntity);
    connect(reloadButton, &QPushButton::clicked, this, &SingleRowEditorPage::reload);
    connect(_searchInput, &QLineEdit::returnPressed, this, &SingleRowEditorPage::searchById);
}

bool SingleRowEditorPage::hasUnsavedChanges() const
{
    if (_smartAiWidget && _smartAiWidget->hasUnsavedChanges())
        return true;

    if (_currentRow.isEmpty())
        return false;

    if (_isNewEntity)
        return true;

    return !DatabaseRowUtils::rowsEqual(collectCurrentRow(), _originalRow);
}

QString SingleRowEditorPage::currentSharedEntityEntry() const
{
    if (_entityContextKind == EntityContextKind::None || !_searchInput)
        return {};
    return _searchInput->text().trimmed();
}

QString SingleRowEditorPage::searchDialogTitle() const
{
    return tr("Search entity");
}

QString SingleRowEditorPage::searchPrompt() const
{
    return tr("Enter an ID or name fragment.");
}

QString SingleRowEditorPage::searchSql(const QString& filter) const
{
    if (filter.isEmpty())
    {
        QString nameColumn;
        for (const FieldDefinition& field : _fields)
        {
            if (field.name.compare(_idColumn, Qt::CaseInsensitive) == 0)
                continue;
            if (field.type == FieldType::String && !field.readOnly)
            {
                nameColumn = field.name;
                break;
            }
        }

        if (!nameColumn.isEmpty())
        {
            return EntitySearchQueries::listing(_tableName, _idColumn, nameColumn);
        }

        return EntitySearchQueries::listing(_tableName, _idColumn, _idColumn);
    }

    bool ok = false;
    const int numericFilter = filter.toInt(&ok);
    if (ok)
    {
        return QStringLiteral("SELECT `%1` FROM `%2` WHERE `%1` = %3 LIMIT 1")
            .arg(_idColumn, _tableName)
            .arg(numericFilter);
    }

    if (_fields.size() > 1 && _fields.at(1).type == FieldType::String)
    {
        const QString nameColumn = _fields.at(1).name;
        return QStringLiteral("SELECT `%1`, `%2` FROM `%3` WHERE `%2` LIKE '%%%4%%' ORDER BY `%1` LIMIT 25")
            .arg(_idColumn, nameColumn, _tableName, connection()->escapeString(filter));
    }

    return QStringLiteral("SELECT `%1` FROM `%2` WHERE `%1` = 0 LIMIT 1").arg(_idColumn, _tableName);
}

void SingleRowEditorPage::onEntityLoaded(const DatabaseRow& row)
{
    Q_UNUSED(row);
}

void SingleRowEditorPage::buildForm()
{
    QWidget* formHost = _scrollArea->widget();
    auto* hostLayout = new QVBoxLayout(formHost);
    hostLayout->setContentsMargins(0, 0, 0, 0);

    _editors.clear();
    _previewLabels.clear();
    _groups.clear();
    _groupLayouts.clear();

    for (const FieldDefinition& field : _fields)
    {
        QGroupBox* groupBox = _groups.value(field.group);
        QFormLayout* formLayout = _groupLayouts.value(field.group);
        if (!groupBox)
        {
            groupBox = new QGroupBox(field.group, formHost);
            auto* sectionContent = new QWidget(groupBox);
            formLayout = new QFormLayout(sectionContent);

            auto* sectionLayout = new QVBoxLayout(groupBox);
            sectionLayout->setContentsMargins(8, 8, 8, 8);
            sectionLayout->addWidget(sectionContent);

            groupBox->setCheckable(true);
            groupBox->setChecked(true);
            connect(groupBox, &QGroupBox::toggled, sectionContent, &QWidget::setVisible);

            _groups.insert(field.group, groupBox);
            _groupLayouts.insert(field.group, formLayout);
            hostLayout->addWidget(groupBox);
        }

        QWidget* editor = createEditorForField(field);
        _editors.insert(field.name, editor);

        auto* label = new QLabel(field.name, groupBox);
        const QString tooltip = FieldTooltip::build(field);
        if (!tooltip.isEmpty())
            label->setToolTip(tooltip);

        QWidget* rowWidget = editor;
        if (!field.entityRef.isEmpty() && field.type == FieldType::Integer)
        {
            auto* rowLayout = new QHBoxLayout;
            rowLayout->setContentsMargins(0, 0, 0, 0);
            rowLayout->addWidget(editor);

            auto* preview = new QLabel(QStringLiteral("—"), groupBox);
            preview->setMinimumWidth(180);
            preview->setStyleSheet(QStringLiteral(
                "QLabel { color: #b8d8ff; font-style: italic; }"
                "QLabel a { color: #8ec8ff; text-decoration: underline; }"));
            preview->setWordWrap(true);
            preview->setTextFormat(Qt::RichText);
            preview->setTextInteractionFlags(Qt::TextBrowserInteraction);
            preview->setOpenExternalLinks(true);
            _previewLabels.insert(field.name, preview);
            rowLayout->addWidget(preview, 1);

            auto* rowHost = new QWidget(groupBox);
            rowHost->setLayout(rowLayout);
            rowWidget = rowHost;
        }

        formLayout->addRow(label, rowWidget);

        connectEditor(editor, field);
    }

    installWheelInputGuardDeep(formHost);

    hostLayout->addStretch();
}

void SingleRowEditorPage::connectEditor(QWidget* editor, const FieldDefinition& field)
{
    if (auto* comboBox = qobject_cast<QComboBox*>(editor))
    {
        connect(comboBox, qOverload<int>(&QComboBox::currentIndexChanged), this, &SingleRowEditorPage::onFieldEdited);
        if (QLineEdit* lineEdit = comboBox->lineEdit())
            connect(lineEdit, &QLineEdit::textEdited, this, &SingleRowEditorPage::onFieldEdited);
    }
    else if (auto* flagEditor = qobject_cast<FlagValueEditor*>(editor))
        connect(flagEditor, &FlagValueEditor::valueChanged, this, &SingleRowEditorPage::onFieldEdited);
    else if (auto* lineEdit = qobject_cast<QLineEdit*>(editor))
        connect(lineEdit, &QLineEdit::textEdited, this, &SingleRowEditorPage::onFieldEdited);
    else if (auto* spinBox = qobject_cast<QSpinBox*>(editor))
    {
        connect(spinBox, qOverload<int>(&QSpinBox::valueChanged), this, &SingleRowEditorPage::onFieldEdited);
        if (!field.entityRef.isEmpty())
        {
            connect(spinBox, qOverload<int>(&QSpinBox::valueChanged), this, [this, fieldName = field.name](int)
            {
                refreshEntityPreview(fieldName);
            });
        }
    }
    else if (auto* doubleSpinBox = qobject_cast<QDoubleSpinBox*>(editor))
        connect(doubleSpinBox, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &SingleRowEditorPage::onFieldEdited);

    if (_tableName == QStringLiteral("item_template")
        && (field.name == QStringLiteral("RandomProperty") || field.name == QStringLiteral("RandomSuffix")))
    {
        if (auto* spinBox = qobject_cast<QSpinBox*>(editor))
        {
            connect(spinBox, qOverload<int>(&QSpinBox::valueChanged), this, [this](int)
            {
                refreshRelatedLinks();
            });
        }
    }
}

void SingleRowEditorPage::refreshEntityPreview(const QString& fieldName)
{
    QLabel* preview = _previewLabels.value(fieldName);
    QWidget* editor = _editors.value(fieldName);
    if (!preview || !editor)
        return;

    const FieldDefinition* field = nullptr;
    for (const FieldDefinition& candidate : _fields)
    {
        if (candidate.name == fieldName)
        {
            field = &candidate;
            break;
        }
    }

    if (!field || field->entityRef.isEmpty())
        return;

    const int id = editorValue(editor, *field).toInt();
    if (id <= 0)
    {
        preview->setText(QStringLiteral("<span style=\"color:#888888;\">—</span>"));
        preview->setToolTip(QString());
        return;
    }

    const QString name = EntityNameResolver::formatPreview(connection(), field->entityRef, id).toHtmlEscaped();
    const QString url = EntityNameResolver::wowheadUrl(field->entityRef, id);

    if (!url.isEmpty())
    {
        preview->setText(QStringLiteral("<a href=\"%1\">%2</a>").arg(url, name));
        preview->setToolTip(tr("Open on Wowhead: %1").arg(url));
    }
    else
    {
        preview->setText(QStringLiteral("<span style=\"color:#d8d8d8;\">%1</span>").arg(name));
        preview->setToolTip(QString());
    }
}

void SingleRowEditorPage::refreshAllEntityPreviews()
{
    for (auto it = _previewLabels.constBegin(); it != _previewLabels.constEnd(); ++it)
        refreshEntityPreview(it.key());
}

QWidget* SingleRowEditorPage::createOptionEditor(const FieldDefinition& field)
{
    auto* editor = new QComboBox(_scrollArea);
    editor->setEditable(true);
    if (!field.tooltip.isEmpty())
        editor->setToolTip(field.tooltip);

    const QVector<FieldOption> options = StaticFieldOptions::optionsForGroup(field.optionGroup);
    for (const FieldOption& option : options)
    {
        editor->addItem(option.label, option.value);
        if (!option.tooltip.isEmpty())
            editor->setItemData(editor->count() - 1, option.tooltip, Qt::ToolTipRole);
    }

    installWheelInputGuard(editor);
    return editor;
}

QWidget* SingleRowEditorPage::createEditorForField(const FieldDefinition& field)
{
    if (!field.flagGroup.isEmpty())
    {
        auto* editor = new FlagValueEditor(field.flagGroup, _scrollArea);
        editor->setToolTip(FieldTooltip::build(field));
        return editor;
    }

    if (!field.optionGroup.isEmpty())
        return createOptionEditor(field);

    switch (field.type)
    {
        case FieldType::String:
        {
            auto* editor = new QLineEdit(_scrollArea);
            editor->setToolTip(FieldTooltip::build(field));
            if (field.readOnly || field.primaryKey)
                editor->setReadOnly(field.readOnly);
            return editor;
        }
        case FieldType::Float:
        {
            auto* editor = new QDoubleSpinBox(_scrollArea);
            editor->setDecimals(6);
            editor->setRange(-1000000.0, 1000000.0);
            editor->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
            editor->setToolTip(FieldTooltip::build(field));
            installWheelInputGuard(editor);
            return editor;
        }
        case FieldType::Integer:
        default:
        {
            auto* editor = new QSpinBox(_scrollArea);
            editor->setRange(-2147483647, 2147483647);
            editor->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
            editor->setToolTip(FieldTooltip::build(field));
            if (field.readOnly)
                editor->setEnabled(false);
            installWheelInputGuard(editor);
            return editor;
        }
    }
}

void SingleRowEditorPage::setEditorValue(QWidget* editor, const FieldDefinition& field, const QVariant& value)
{
    if (auto* comboBox = qobject_cast<QComboBox*>(editor))
    {
        const int index = comboBox->findData(value);
        if (index >= 0)
        {
            comboBox->setCurrentIndex(index);
            return;
        }

        comboBox->setEditText(value.toString());
        return;
    }

    if (auto* flagEditor = qobject_cast<FlagValueEditor*>(editor))
    {
        flagEditor->setValue(value);
        return;
    }

    switch (field.type)
    {
        case FieldType::String:
            qobject_cast<QLineEdit*>(editor)->setText(value.toString());
            break;
        case FieldType::Float:
            qobject_cast<QDoubleSpinBox*>(editor)->setValue(value.toDouble());
            break;
        case FieldType::Integer:
        default:
            qobject_cast<QSpinBox*>(editor)->setValue(value.toInt());
            break;
    }
}

QVariant SingleRowEditorPage::editorValue(QWidget* editor, const FieldDefinition& field) const
{
    if (auto* comboBox = qobject_cast<QComboBox*>(editor))
    {
        const QVariant data = comboBox->currentData();
        if (data.isValid() && comboBox->currentIndex() >= 0)
            return data;

        if (field.type == FieldType::String)
            return comboBox->currentText();

        return comboBox->currentText().toInt();
    }

    if (auto* flagEditor = qobject_cast<FlagValueEditor*>(editor))
        return flagEditor->value();

    switch (field.type)
    {
        case FieldType::String:
            return qobject_cast<QLineEdit*>(editor)->text();
        case FieldType::Float:
            return qobject_cast<QDoubleSpinBox*>(editor)->value();
        case FieldType::Integer:
        default:
            return qobject_cast<QSpinBox*>(editor)->value();
    }
}

void SingleRowEditorPage::clearForm()
{
    for (const FieldDefinition& field : _fields)
    {
        QWidget* editor = _editors.value(field.name);
        if (!editor)
            continue;

        if (auto* comboBox = qobject_cast<QComboBox*>(editor))
        {
            comboBox->setCurrentIndex(0);
            continue;
        }

        if (auto* flagEditor = qobject_cast<FlagValueEditor*>(editor))
        {
            flagEditor->setValue(0);
            continue;
        }

        switch (field.type)
        {
            case FieldType::String:
                if (auto* lineEdit = qobject_cast<QLineEdit*>(editor))
                    lineEdit->clear();
                break;
            case FieldType::Float:
                if (auto* doubleSpinBox = qobject_cast<QDoubleSpinBox*>(editor))
                    doubleSpinBox->setValue(0.0);
                break;
            case FieldType::Integer:
            default:
                if (auto* spinBox = qobject_cast<QSpinBox*>(editor))
                    spinBox->setValue(0);
                break;
        }
    }

    refreshAllEntityPreviews();
}

DatabaseRow SingleRowEditorPage::collectCurrentRow() const
{
    const DatabaseRow& source = _currentRow.isEmpty() ? _originalRow : _currentRow;
    DatabaseRow row = source;
    for (const FieldDefinition& field : _fields)
    {
        if (QWidget* editor = _editors.value(field.name))
            row.insert(field.name, editorValue(editor, field));
        else
        {
            const QVariant value = DatabaseRowUtils::valueForColumn(source, field.name);
            if (value.isValid())
                row.insert(field.name, value);
        }
    }
    return row;
}

void SingleRowEditorPage::setCurrentRow(const DatabaseRow& row, bool isNewEntity)
{
    _loadingRow = true;
    _isNewEntity = isNewEntity;

    QStringList columnNames;
    columnNames.reserve(_fields.size());
    for (const FieldDefinition& field : _fields)
        columnNames << field.name;

    const DatabaseRow canonicalRow = DatabaseRowUtils::canonicalizeRow(row, columnNames);
    _originalRow = canonicalRow;
    _currentRow = canonicalRow;

    for (const FieldDefinition& field : _fields)
    {
        QWidget* editor = _editors.value(field.name);
        if (!editor)
            continue;
        setEditorValue(editor, field, canonicalRow.value(field.name));
    }

    if (QWidget* idEditor = _editors.value(_idColumn))
    {
        if (auto* lineEdit = qobject_cast<QLineEdit*>(idEditor))
            lineEdit->setReadOnly(!isNewEntity);
        else if (auto* spinBox = qobject_cast<QSpinBox*>(idEditor))
            spinBox->setEnabled(isNewEntity);
    }

    if (!isNewEntity)
    {
        const DatabaseRow normalizedRow = collectCurrentRow();
        _originalRow = normalizedRow;
        _currentRow = normalizedRow;
    }

    _loadingRow = false;

    onEntityLoaded(row);
    refreshAllEntityPreviews();
    refreshRelatedLinks();
    if (_smartAiWidget)
    {
        if (!isNewEntity)
            _smartAiWidget->setEntry(row.value(_idColumn).toString(), true);
        else
            _smartAiWidget->clearScripts();
    }
    refreshCombinedSql();
    emit unsavedChangesChanged(hasUnsavedChanges());

    if (_entityContextKind != EntityContextKind::None && !isNewEntity)
    {
        const QString entry = DatabaseRowUtils::valueForColumn(row, _idColumn).toString().trimmed();
        if (!entry.isEmpty() && entry != QStringLiteral("0"))
            emit activeEntityEntryChanged(_entityContextKind, entry);
    }
}

void SingleRowEditorPage::refreshRelatedLinks()
{
    while (QLayoutItem* item = _relatedLinksLayout->takeAt(0))
    {
        if (QWidget* widget = item->widget())
            widget->deleteLater();
        delete item;
    }

    if (_isNewEntity || _currentRow.isEmpty() || DatabaseRowUtils::valueForColumn(_currentRow, _idColumn).isNull())
    {
        _relatedLinksHost->setVisible(false);
        return;
    }

    const QVariant entryValue = DatabaseRowUtils::valueForColumn(collectCurrentRow(), _idColumn);
    const QVector<CrossReferenceLink> links = EditorCrossReferences::linksForTable(_tableName);
    if (links.isEmpty())
    {
        _relatedLinksHost->setVisible(false);
        return;
    }

    constexpr int maxColumns = 6;
    int buttonCount = 0;
    int gridRow = 0;
    int gridColumn = 0;
    const DatabaseRow linkRow = collectCurrentRow();

    for (const CrossReferenceLink& link : links)
    {
        QVariant linkValue = EditorCrossReferences::resolveLinkValue(link, linkRow, entryValue);
        if (linkValue.toInt() <= 0 && !link.valueField.isEmpty())
            linkValue = EditorCrossReferences::resolveLinkValue(link, _originalRow, entryValue);

        if (linkValue.toInt() <= 0 && !link.valueField.isEmpty() && !link.showWhenValueMissing)
            continue;

        const bool actionable = linkValue.toInt() > 0;
        const int rowCount = actionable ? EditorCrossReferences::rowCount(connection(), link, linkValue) : 0;
        auto* button = new QPushButton(
            rowCount > 0 ? QStringLiteral("%1 (%2)").arg(link.label, QString::number(rowCount)) : link.label,
            _relatedLinksHost);
        button->setToolTip(
            actionable
                ? tr("Open %1 for entry %2").arg(link.label, linkValue.toString())
                : tr("Set RandomProperty or RandomSuffix on this item to open %1.").arg(link.label));
        button->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        button->setEnabled(actionable);
        if (rowCount == 0)
            button->setFlat(true);

        connect(button, &QPushButton::clicked, this, [this, link, linkValue, actionable]()
        {
            if (!actionable)
                return;

            QVariantMap context = link.navigationContext;
            context.insert(QStringLiteral("entry"), linkValue);
            context.insert(QStringLiteral("load"), true);
            emit navigationRequested(link.editorId, context);
        });

        _relatedLinksLayout->addWidget(button, gridRow, gridColumn);
        ++buttonCount;
        ++gridColumn;
        if (gridColumn >= maxColumns)
        {
            gridColumn = 0;
            ++gridRow;
        }
    }

    if (buttonCount == 0)
    {
        _relatedLinksHost->setVisible(false);
        return;
    }

    _relatedLinksHost->setVisible(true);
    _relatedLinksHost->updateGeometry();
}

void SingleRowEditorPage::refreshGeneratedSql()
{
    const DatabaseRow current = collectCurrentRow();
    if (current.isEmpty() || !current.contains(_idColumn))
    {
        if (!_smartAiWidget)
            sqlOutput()->clearQueries();
        refreshCombinedSql();
        return;
    }

    const QVariant idValue = current.value(_idColumn);
    if (_isNewEntity)
    {
        if (!_smartAiWidget)
            sqlOutput()->setDiffQuery(QString());
        refreshCombinedSql();
        return;
    }

    refreshCombinedSql();
}

void SingleRowEditorPage::refreshCombinedSql()
{
    QString diffQuery;
    QString fullQuery;

    const DatabaseRow current = collectCurrentRow();
    if (!current.isEmpty() && current.contains(_idColumn))
    {
        const QVariant idValue = current.value(_idColumn);
        if (_isNewEntity)
        {
            fullQuery = SqlQueryBuilder::buildFullInsert(
                _tableName,
                current,
                connection(),
                SqlQueryBuilder::columnOrderFromFields(current, _fields, true, true));
        }
        else
        {
            const QStringList columnOrder = SqlQueryBuilder::columnOrderFromFields(current, _fields, true, true);
            diffQuery = SqlQueryBuilder::buildDiffUpdate(
                _tableName, _idColumn, idValue, _originalRow, current, connection());
            fullQuery = SqlQueryBuilder::buildFullReplace(
                _tableName, _idColumn, idValue, current, connection(), columnOrder);
        }
    }

    if (_smartAiWidget)
    {
        _smartAiWidget->refreshSqlOutput();
        if (!diffQuery.isEmpty() && !_smartAiWidget->diffSql().isEmpty())
            diffQuery += QStringLiteral("\n") + _smartAiWidget->diffSql();
        else if (!diffQuery.isEmpty())
            {}
        else
            diffQuery = _smartAiWidget->diffSql();

        if (!fullQuery.isEmpty() && !_smartAiWidget->fullSql().isEmpty())
            fullQuery += QStringLiteral("\n") + _smartAiWidget->fullSql();
        else if (fullQuery.isEmpty())
            fullQuery = _smartAiWidget->fullSql();
    }

    if (diffQuery.isEmpty() && fullQuery.isEmpty())
        sqlOutput()->clearQueries();
    else
    {
        sqlOutput()->setDiffQuery(diffQuery);
        sqlOutput()->setFullQuery(fullQuery);
    }
}

void SingleRowEditorPage::onFieldEdited()
{
    if (_loadingRow)
        return;

    refreshGeneratedSql();
    emit unsavedChangesChanged(hasUnsavedChanges());
}

void SingleRowEditorPage::openBrowseDialog()
{
    QString selectedId;
    const auto provider = [this](const QString& filter) { return searchSql(filter); };
    if (!EntitySearchDialog::pick(
            connection(),
            searchDialogTitle(),
            _idColumn,
            provider,
            &selectedId,
            this,
            _searchInput->text().trimmed()))
    {
        return;
    }

    _searchInput->setText(selectedId);
    loadEntityById(selectedId);
}

void SingleRowEditorPage::loadEntityById(const QString& id)
{
    QString errorMessage;
    const DatabaseResult loaded = connection()->query(
        QStringLiteral("SELECT * FROM `%1` WHERE `%2` = %3 LIMIT 1")
            .arg(_tableName, _idColumn, id),
        &errorMessage);

    if (loaded.isEmpty())
    {
        QMessageBox::critical(this, searchDialogTitle(), errorMessage.isEmpty() ? tr("Entity not found.") : errorMessage);
        return;
    }

    setCurrentRow(loaded.first(), false);
    emit statusMessage(tr("Loaded %1 %2.").arg(_tableName, id));
}

void SingleRowEditorPage::searchById()
{
    const QString filter = _searchInput->text().trimmed();
    if (filter.isEmpty())
    {
        openBrowseDialog();
        return;
    }

    QString errorMessage;
    const DatabaseResult result = connection()->query(searchSql(filter), &errorMessage);
    if (!errorMessage.isEmpty())
    {
        QMessageBox::critical(this, searchDialogTitle(), errorMessage);
        return;
    }

    if (result.isEmpty())
    {
        QMessageBox::information(this, searchDialogTitle(), tr("No matching entity was found."));
        return;
    }

    if (result.size() > 1)
    {
        openBrowseDialog();
        return;
    }

    const DatabaseRow first = result.first();
    loadEntityById(DatabaseRowUtils::valueForColumn(first, _idColumn).toString());
}

void SingleRowEditorPage::applyNavigationContext(const QVariantMap& context)
{
    const QVariant entry = context.value(QStringLiteral("entry"));
    if (!entry.isValid())
        return;

    _searchInput->setText(entry.toString());
    if (context.value(QStringLiteral("load"), false).toBool())
        loadEntityById(entry.toString());

    if (_smartAiWidget && context.contains(QStringLiteral("smartai")))
        _tabs->setCurrentWidget(_smartAiWidget);
}

void SingleRowEditorPage::createNewEntity()
{
    DatabaseRow row;
    for (const FieldDefinition& field : _fields)
        row.insert(field.name, field.type == FieldType::String ? QVariant(QString()) : QVariant(0));

    setCurrentRow(row, true);
    emit statusMessage(tr("Creating new %1.").arg(_tableName));
}

void SingleRowEditorPage::reload()
{
    if (_smartAiWidget && _tabs && _tabs->currentWidget() == _smartAiWidget)
    {
        _smartAiWidget->reloadScripts();
        return;
    }

    if (_currentRow.isEmpty() || _isNewEntity)
        return;

    const QVariant idValue = _currentRow.value(_idColumn);
    QString errorMessage;
    const DatabaseResult result = connection()->query(
        QStringLiteral("SELECT * FROM `%1` WHERE `%2` = %3 LIMIT 1")
            .arg(_tableName, _idColumn, idValue.toString()),
        &errorMessage);

    if (result.isEmpty())
    {
        QMessageBox::critical(this, tr("Reload"), errorMessage.isEmpty() ? tr("Entity not found.") : errorMessage);
        return;
    }

    setCurrentRow(result.first(), false);
    emit statusMessage(tr("Reloaded %1 %2.").arg(_tableName, idValue.toString()));
}
