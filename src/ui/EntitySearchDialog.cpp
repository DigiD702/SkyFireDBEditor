#include "EntitySearchDialog.h"

#include "core/EntitySearchQueries.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

EntitySearchDialog::EntitySearchDialog(
    DatabaseConnection* connection,
    const QString& title,
    const QString& idColumn,
    QWidget* parent)
    : QDialog(parent)
    , _connection(connection)
    , _idColumn(idColumn)
    , _filterInput(new QLineEdit(this))
    , _resultsTable(new QTableWidget(this))
    , _statusLabel(new QLabel(this))
    , _selectButton(new QPushButton(tr("Select"), this))
{
    setWindowTitle(title);
    setModal(true);
    resize(560, 420);

    _filterInput->setPlaceholderText(tr("Enter ID or name (leave empty for first %1)").arg(EntitySearchQueries::DefaultListingLimit));
    _filterInput->setClearButtonEnabled(true);

    auto* searchButton = new QPushButton(tr("Search"), this);
    auto* cancelButton = new QPushButton(tr("Cancel"), this);
    _selectButton->setEnabled(false);
    _selectButton->setDefault(true);

    auto* filterRow = new QHBoxLayout;
    filterRow->addWidget(new QLabel(tr("Search:"), this));
    filterRow->addWidget(_filterInput, 1);
    filterRow->addWidget(searchButton);

    _resultsTable->setColumnCount(2);
    _resultsTable->setHorizontalHeaderLabels({tr("ID"), tr("Name")});
    _resultsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    _resultsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    _resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _resultsTable->setAlternatingRowColors(true);
    _resultsTable->horizontalHeader()->setStretchLastSection(true);
    _resultsTable->verticalHeader()->setVisible(false);

    auto* buttonRow = new QHBoxLayout;
    buttonRow->addStretch();
    buttonRow->addWidget(_selectButton);
    buttonRow->addWidget(cancelButton);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(filterRow);
    layout->addWidget(_resultsTable, 1);
    layout->addWidget(_statusLabel);
    layout->addLayout(buttonRow);

    connect(searchButton, &QPushButton::clicked, this, &EntitySearchDialog::onSearchClicked);
    connect(_filterInput, &QLineEdit::returnPressed, this, &EntitySearchDialog::onSearchClicked);
    connect(_selectButton, &QPushButton::clicked, this, &EntitySearchDialog::onAcceptSelection);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(_resultsTable, &QTableWidget::cellDoubleClicked, this, &EntitySearchDialog::onResultDoubleClicked);
    connect(_resultsTable, &QTableWidget::itemSelectionChanged, this, [this]()
    {
        _selectButton->setEnabled(_resultsTable->currentRow() >= 0);
    });
}

void EntitySearchDialog::setQueryProvider(QueryProvider provider)
{
    _queryProvider = std::move(provider);
}

void EntitySearchDialog::setPrompt(const QString& prompt)
{
    _filterInput->setPlaceholderText(prompt);
}

void EntitySearchDialog::setInitialFilter(const QString& filter)
{
    _filterInput->setText(filter);
}

QString EntitySearchDialog::selectedId() const
{
    return _selectedId;
}

bool EntitySearchDialog::pick(
    DatabaseConnection* connection,
    const QString& title,
    const QString& idColumn,
    QueryProvider provider,
    QString* selectedId,
    QWidget* parent,
    const QString& initialFilter)
{
    if (!selectedId)
        return false;

    EntitySearchDialog dialog(connection, title, idColumn, parent);
    dialog.setQueryProvider(std::move(provider));
    dialog.setInitialFilter(initialFilter);
    dialog.searchNow();

    if (dialog.exec() != QDialog::Accepted)
        return false;

    *selectedId = dialog.selectedId();
    return !selectedId->isEmpty();
}

void EntitySearchDialog::searchNow()
{
    onSearchClicked();
}

void EntitySearchDialog::onSearchClicked()
{
    runSearch(_filterInput->text().trimmed());
}

void EntitySearchDialog::runSearch(const QString& filter)
{
    if (!_queryProvider)
    {
        QMessageBox::warning(this, windowTitle(), tr("No search query configured."));
        return;
    }

    QString errorMessage;
    const DatabaseResult results = _connection->query(_queryProvider(filter), &errorMessage);
    if (!errorMessage.isEmpty())
    {
        QMessageBox::critical(this, windowTitle(), errorMessage);
        return;
    }

    populateResults(results);
    if (results.isEmpty())
        _statusLabel->setText(tr("No matching entities found."));
    else if (filter.isEmpty())
        _statusLabel->setText(tr("Showing first %1 row(s). Double-click a row or select and click Select.").arg(results.size()));
    else
        _statusLabel->setText(tr("%1 result(s). Double-click a row or select and click Select.").arg(results.size()));
}

void EntitySearchDialog::populateResults(const DatabaseResult& results)
{
    _resultsTable->setRowCount(0);
    _nameColumn.clear();
    _selectButton->setEnabled(false);

    for (const DatabaseRow& row : results)
    {
        if (_nameColumn.isEmpty())
            _nameColumn = detectNameColumn(row);

        const int rowIndex = _resultsTable->rowCount();
        _resultsTable->insertRow(rowIndex);
        _resultsTable->setItem(rowIndex, 0, new QTableWidgetItem(row.value(_idColumn).toString()));
        _resultsTable->setItem(
            rowIndex,
            1,
            new QTableWidgetItem(_nameColumn.isEmpty() ? QString() : row.value(_nameColumn).toString()));
    }

    _resultsTable->resizeColumnsToContents();
    if (_resultsTable->rowCount() == 1)
    {
        _resultsTable->selectRow(0);
        _selectButton->setEnabled(true);
    }
}

QString EntitySearchDialog::detectNameColumn(const DatabaseRow& row) const
{
    for (auto it = row.constBegin(); it != row.constEnd(); ++it)
    {
        if (it.key() == _idColumn)
            continue;
        if (it.value().metaType().id() == QMetaType::QString)
            return it.key();
    }
    return {};
}

void EntitySearchDialog::onResultDoubleClicked(int row, int column)
{
    Q_UNUSED(column);
    if (row < 0)
        return;

    _resultsTable->selectRow(row);
    onAcceptSelection();
}

void EntitySearchDialog::onAcceptSelection()
{
    const int row = _resultsTable->currentRow();
    if (row < 0)
        return;

    QTableWidgetItem* idItem = _resultsTable->item(row, 0);
    if (!idItem)
        return;

    _selectedId = idItem->text();
    accept();
}
