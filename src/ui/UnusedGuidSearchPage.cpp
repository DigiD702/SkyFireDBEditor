#include "UnusedGuidSearchPage.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

UnusedGuidSearchPage::UnusedGuidSearchPage(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    QWidget* parent)
    : EditorPage(connection, sqlOutput, parent)
    , _tableInput(new QComboBox(this))
    , _startGuidInput(new QSpinBox(this))
    , _countInput(new QSpinBox(this))
    , _fillGapsInput(new QCheckBox(tr("Prefer gaps in the range"), this))
    , _strictCheckInput(new QCheckBox(tr("Check related spawn tables"), this))
    , _statsLabel(new QLabel(this))
    , _results(new QListWidget(this))
    , _summaryLabel(new QLabel(this))
{
    _tableInput->addItem(tr("Creature spawns"), static_cast<int>(SpawnGuidTable::Creature));
    _tableInput->addItem(tr("Gameobject spawns"), static_cast<int>(SpawnGuidTable::Gameobject));

    _startGuidInput->setRange(1, 2147483647);
    _countInput->setRange(1, 1000);
    _countInput->setValue(1);
    _fillGapsInput->setChecked(true);
    _strictCheckInput->setChecked(true);

    auto* intro = new QLabel(
        tr("Find unused spawn GUIDs for creature or gameobject placement. "
           "Strict mode also checks addon, pool, game event, and other tables that reference spawn GUIDs."),
        this);
    intro->setWordWrap(true);

    auto* optionsGroup = new QGroupBox(tr("Search options"), this);
    auto* optionsLayout = new QFormLayout(optionsGroup);
    optionsLayout->addRow(tr("Spawn table:"), _tableInput);
    optionsLayout->addRow(tr("Start GUID:"), _startGuidInput);
    optionsLayout->addRow(tr("Count:"), _countInput);
    optionsLayout->addRow(QString(), _fillGapsInput);
    optionsLayout->addRow(QString(), _strictCheckInput);

    auto* searchButton = new QPushButton(tr("Search"), this);
    auto* copyButton = new QPushButton(tr("Copy results"), this);
    auto* buttonRow = new QHBoxLayout;
    buttonRow->addWidget(searchButton);
    buttonRow->addWidget(copyButton);
    buttonRow->addStretch();

    _statsLabel->setWordWrap(true);
    _summaryLabel->setWordWrap(true);

    auto* resultsGroup = new QGroupBox(tr("Available GUIDs"), this);
    auto* resultsLayout = new QVBoxLayout(resultsGroup);
    resultsLayout->addWidget(_summaryLabel);
    resultsLayout->addWidget(_results, 1);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(intro);
    layout->addWidget(optionsGroup);
    layout->addLayout(buttonRow);
    layout->addWidget(_statsLabel);
    layout->addWidget(resultsGroup, 1);

    connect(_tableInput, qOverload<int>(&QComboBox::currentIndexChanged), this, &UnusedGuidSearchPage::onTableChanged);
    connect(searchButton, &QPushButton::clicked, this, &UnusedGuidSearchPage::onSearchClicked);
    connect(copyButton, &QPushButton::clicked, this, &UnusedGuidSearchPage::onCopyResults);

    setSpawnTable(SpawnGuidTable::Creature);
}

void UnusedGuidSearchPage::reload()
{
    if (connection()->isConnected())
        refreshStats();
}

void UnusedGuidSearchPage::applyNavigationContext(const QVariantMap& context)
{
    const QString table = context.value(QStringLiteral("table")).toString();
    if (table == QStringLiteral("gameobject"))
        setSpawnTable(SpawnGuidTable::Gameobject);
    else if (table == QStringLiteral("creature"))
        setSpawnTable(SpawnGuidTable::Creature);

    const QVariant startGuid = context.value(QStringLiteral("start_guid"));
    if (startGuid.isValid())
        _startGuidInput->setValue(startGuid.toUInt());

    if (context.value(QStringLiteral("search"), false).toBool())
        onSearchClicked();
}

void UnusedGuidSearchPage::onTableChanged(int index)
{
    Q_UNUSED(index);
    setSpawnTable(currentTable());
}

void UnusedGuidSearchPage::setSpawnTable(SpawnGuidTable table)
{
    const int comboIndex = _tableInput->findData(static_cast<int>(table));
    if (comboIndex >= 0 && _tableInput->currentIndex() != comboIndex)
    {
        QSignalBlocker blocker(_tableInput);
        _tableInput->setCurrentIndex(comboIndex);
    }

    _startGuidInput->setValue(UnusedGuidFinder::defaultStartGuid(table));
    refreshStats();
}

SpawnGuidTable UnusedGuidSearchPage::currentTable() const
{
    return static_cast<SpawnGuidTable>(_tableInput->currentData().toInt());
}

void UnusedGuidSearchPage::refreshStats()
{
    QString errorMessage;
    const GuidTableStats stats = UnusedGuidFinder::tableStats(connection(), currentTable(), &errorMessage);
    if (!errorMessage.isEmpty())
    {
        _statsLabel->setText(errorMessage);
        return;
    }

    const QString tableName = currentTable() == SpawnGuidTable::Creature ? tr("creature") : tr("gameobject");
    _statsLabel->setText(
        tr("%1 table: %2 rows, GUID range %3 - %4, next after max is %5.")
            .arg(tableName)
            .arg(stats.rowCount)
            .arg(stats.minGuid)
            .arg(stats.maxGuid)
            .arg(stats.suggestedNext));
}

void UnusedGuidSearchPage::onSearchClicked()
{
    if (!connection()->isConnected())
    {
        QMessageBox::information(this, editorTitle(), tr("Connect to the database first."));
        return;
    }

    UnusedGuidSearchOptions options;
    options.table = currentTable();
    options.startGuid = static_cast<quint32>(_startGuidInput->value());
    options.count = _countInput->value();
    options.fillGaps = _fillGapsInput->isChecked();
    options.strictCheck = _strictCheckInput->isChecked();

    QString errorMessage;
    const QVector<quint32> guids = UnusedGuidFinder::findUnusedGuids(connection(), options, &errorMessage);
    if (!errorMessage.isEmpty() && guids.isEmpty())
    {
        QMessageBox::critical(this, editorTitle(), errorMessage);
        return;
    }

    displayResults(guids);
    refreshStats();

    if (!errorMessage.isEmpty())
        _summaryLabel->setText(errorMessage);
    else if (guids.isEmpty())
        _summaryLabel->setText(tr("No unused GUIDs were found."));
    else
        _summaryLabel->setText(tr("Found %1 unused GUID(s) starting from %2.").arg(guids.size()).arg(options.startGuid));

    emit statusMessage(tr("GUID search complete."));
}

void UnusedGuidSearchPage::displayResults(const QVector<quint32>& guids)
{
    _results->clear();
    for (quint32 guid : guids)
        _results->addItem(QString::number(guid));
}

void UnusedGuidSearchPage::onCopyResults()
{
    QStringList values;
    for (int index = 0; index < _results->count(); ++index)
        values << _results->item(index)->text();

    if (values.isEmpty())
        return;

    QApplication::clipboard()->setText(values.join(QStringLiteral(", ")));
    emit statusMessage(tr("Copied %1 GUID(s) to the clipboard.").arg(values.size()));
}
