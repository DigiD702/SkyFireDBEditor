#include "SqlEditorPage.h"

#include "core/DatabaseConnection.h"
#include "ui/SqlOutputWidget.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>

SqlEditorPage::SqlEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent)
    : EditorPage(connection, sqlOutput, parent)
    , _queryInput(new QPlainTextEdit(this))
    , _results(new QTableWidget(this))
{
    _queryInput->setPlaceholderText(tr("Write or paste SQL here. SELECT queries populate the result grid below."));

    auto* runButton = new QPushButton(tr("Run query"), this);
    auto* topRow = new QHBoxLayout;
    topRow->addWidget(new QLabel(tr("Manual SQL"), this));
    topRow->addStretch();
    topRow->addWidget(runButton);

    _results->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _results->setAlternatingRowColors(true);
    _results->horizontalHeader()->setStretchLastSection(true);

    auto* splitter = new QSplitter(Qt::Vertical, this);
    splitter->addWidget(_queryInput);
    splitter->addWidget(_results);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 3);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(topRow);
    layout->addWidget(splitter, 1);

    connect(runButton, &QPushButton::clicked, this, &SqlEditorPage::onRunQuery);
}

void SqlEditorPage::onRunQuery()
{
    const QString sql = _queryInput->toPlainText().trimmed();
    if (sql.isEmpty())
        return;

    sqlOutput()->setDiffQuery(QString());
    sqlOutput()->setFullQuery(sql.endsWith(';') ? sql : sql + QStringLiteral(";"));

    QString errorMessage;
    QStringList columnOrder;
    const DatabaseResult rows = connection()->query(sql, &errorMessage, &columnOrder);
    if (!errorMessage.isEmpty() && rows.isEmpty())
    {
        if (connection()->execute(sql, &errorMessage))
        {
            _results->clear();
            _results->setRowCount(0);
            _results->setColumnCount(0);
            emit statusMessage(tr("SQL executed successfully."));
            return;
        }

        QMessageBox::critical(this, tr("SQL Editor"), errorMessage);
        return;
    }

    populateResults(rows, columnOrder);
    emit statusMessage(tr("Query returned %1 row(s).").arg(rows.size()));
}

void SqlEditorPage::populateResults(const DatabaseResult& rows, const QStringList& columnOrder)
{
    _results->clear();

    const QStringList columns = !rows.isEmpty() ? rows.first().keys() : columnOrder;
    if (columns.isEmpty())
    {
        _results->setRowCount(0);
        _results->setColumnCount(0);
        return;
    }
    _results->setColumnCount(columns.size());
    _results->setHorizontalHeaderLabels(columns);
    _results->setRowCount(rows.size());

    for (int rowIndex = 0; rowIndex < rows.size(); ++rowIndex)
    {
        const DatabaseRow& row = rows.at(rowIndex);
        for (int columnIndex = 0; columnIndex < columns.size(); ++columnIndex)
        {
            const QString column = columns.at(columnIndex);
            _results->setItem(rowIndex, columnIndex, new QTableWidgetItem(row.value(column).toString()));
        }
    }

    _results->resizeColumnsToContents();
}
