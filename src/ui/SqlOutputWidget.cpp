#include "SqlOutputWidget.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QCoreApplication>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextStream>
#include <QVBoxLayout>

namespace
{
QString defaultPendingUpdatesDirectory()
{
    QDir dir(QCoreApplication::applicationDirPath());
    for (int depth = 0; depth < 10; ++depth)
    {
        const QString candidate = dir.filePath(QStringLiteral("sql/pending_updates/world"));
        if (QDir(candidate).exists())
            return QDir(candidate).absolutePath();

        if (!dir.cdUp())
            break;
    }

    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

QString sanitizeDescription(QString description)
{
    description = description.trimmed().toLower();
    description.replace(QRegularExpression(QStringLiteral("[^a-z0-9_]+")), QStringLiteral("_"));
    description.replace(QRegularExpression(QStringLiteral("_+")), QStringLiteral("_"));
    return description.remove(QRegularExpression(QStringLiteral("^_+|_+$")));
}
} // namespace

SqlOutputWidget::SqlOutputWidget(DatabaseConnection* connection, QWidget* parent)
    : QWidget(parent)
    , _connection(connection)
    , _queryType(new QComboBox(this))
    , _output(new QPlainTextEdit(this))
    , _copyButton(new QPushButton(tr("Copy"), this))
    , _exportButton(new QPushButton(tr("Export..."), this))
    , _executeButton(new QPushButton(tr("Execute"), this))
{
    _queryType->addItem(tr("Diff query"));
    _queryType->addItem(tr("Full query"));

    _output->setReadOnly(true);
    _output->setPlaceholderText(tr("Generated SQL will appear here as you edit fields."));

    auto* buttonRow = new QHBoxLayout;
    buttonRow->addWidget(new QLabel(tr("Query type:"), this));
    buttonRow->addWidget(_queryType);
    buttonRow->addStretch();
    buttonRow->addWidget(_copyButton);
    buttonRow->addWidget(_exportButton);
    buttonRow->addWidget(_executeButton);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(buttonRow);
    layout->addWidget(_output);

    connect(_queryType, qOverload<int>(&QComboBox::currentIndexChanged), this, &SqlOutputWidget::onQueryTypeChanged);
    connect(_copyButton, &QPushButton::clicked, this, &SqlOutputWidget::onCopyClicked);
    connect(_exportButton, &QPushButton::clicked, this, &SqlOutputWidget::onExportClicked);
    connect(_executeButton, &QPushButton::clicked, this, &SqlOutputWidget::onExecuteClicked);
}

void SqlOutputWidget::setDiffQuery(const QString& query)
{
    _diffQuery = query;
    if (_queryType->currentIndex() == 0)
        _output->setPlainText(query);
}

void SqlOutputWidget::setFullQuery(const QString& query)
{
    _fullQuery = query;
    if (_queryType->currentIndex() == 1)
        _output->setPlainText(query);
}

void SqlOutputWidget::clearQueries()
{
    _diffQuery.clear();
    _fullQuery.clear();
    _output->clear();
}

QString SqlOutputWidget::activeQuery() const
{
    return _queryType->currentIndex() == 0 ? _diffQuery : _fullQuery;
}

void SqlOutputWidget::onCopyClicked()
{
    const QString query = activeQuery();
    if (query.isEmpty())
        return;

    QApplication::clipboard()->setText(query);
}

void SqlOutputWidget::onExportClicked()
{
    const QString query = activeQuery();
    if (query.isEmpty())
    {
        QMessageBox::information(this, tr("Export SQL"), tr("There is no SQL to export."));
        return;
    }

    bool accepted = false;
    QString description = QInputDialog::getText(
        this,
        tr("Export SQL"),
        tr("Update description (letters, numbers, underscores):"),
        QLineEdit::Normal,
        QStringLiteral("db_editor_export"),
        &accepted);
    if (!accepted)
        return;

    description = sanitizeDescription(description);
    if (description.isEmpty())
    {
        QMessageBox::warning(this, tr("Export SQL"), tr("Enter a valid description for the SQL file name."));
        return;
    }

    const QString fileName = QStringLiteral("%1_world_00_%2.sql")
        .arg(QDate::currentDate().toString(QStringLiteral("yyyy_MM_dd")), description);
    const QString defaultPath = QDir(defaultPendingUpdatesDirectory()).filePath(fileName);
    const QString path = QFileDialog::getSaveFileName(
        this,
        tr("Export SQL"),
        defaultPath,
        tr("SQL files (*.sql)"));

    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::critical(this, tr("Export SQL"), tr("Could not write to %1.").arg(path));
        return;
    }

    QTextStream stream(&file);
    stream << query;
    if (!query.endsWith(QLatin1Char('\n')))
        stream << QLatin1Char('\n');

    QMessageBox::information(this, tr("Export SQL"), tr("Saved SQL update to:\n%1").arg(path));
}

void SqlOutputWidget::onExecuteClicked()
{
    const QString query = activeQuery();
    if (query.isEmpty())
    {
        QMessageBox::information(this, tr("Execute SQL"), tr("There is no SQL to execute."));
        return;
    }

    const auto reply = QMessageBox::question(
        this,
        tr("Execute SQL"),
        tr("Execute the generated SQL directly against the connected database?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (reply != QMessageBox::Yes)
        return;

    QString errorMessage;
    const bool success = _connection->execute(query, &errorMessage);
    emit queryExecuted(success, success ? tr("SQL executed successfully.") : errorMessage);

    if (success)
        QMessageBox::information(this, tr("Execute SQL"), tr("SQL executed successfully."));
    else
        QMessageBox::critical(this, tr("Execute SQL"), errorMessage);
}

void SqlOutputWidget::onQueryTypeChanged(int index)
{
    _output->setPlainText(index == 0 ? _diffQuery : _fullQuery);
}
