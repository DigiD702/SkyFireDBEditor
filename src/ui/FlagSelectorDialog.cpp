#include "FlagSelectorDialog.h"

#include "core/FlagDefinitions.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

FlagSelectorDialog::FlagSelectorDialog(quint32 currentValue, const QString& flagGroup, QWidget* parent)
    : QDialog(parent)
    , _value(currentValue)
    , _flagGroup(flagGroup)
    , _summaryLabel(new QLabel(this))
    , _scrollArea(new QScrollArea(this))
{
    setWindowTitle(tr("Select flags"));
    resize(520, 520);

    _summaryLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    auto* selectAllButton = new QPushButton(tr("Select all"), this);
    auto* clearAllButton = new QPushButton(tr("Clear all"), this);
    auto* buttonRow = new QHBoxLayout;
    buttonRow->addWidget(selectAllButton);
    buttonRow->addWidget(clearAllButton);
    buttonRow->addStretch();

    auto* content = new QWidget;
    auto* contentLayout = new QVBoxLayout(content);

    const QVector<FlagBit> bits = FlagDefinitions::bitsForGroup(flagGroup);
    for (const FlagBit& bit : bits)
    {
        auto* checkBox = new QCheckBox(QStringLiteral("%1 (0x%2)").arg(bit.name).arg(bit.value, 0, 16), content);
        checkBox->setChecked((_value & bit.value) != 0);
        if (!bit.description.isEmpty())
            checkBox->setToolTip(bit.description);

        connect(checkBox, &QCheckBox::toggled, this, [this, bit](bool checked)
        {
            if (checked)
                _value |= bit.value;
            else
                _value &= ~bit.value;
            refreshSummary();
        });

        contentLayout->addWidget(checkBox);
    }
    contentLayout->addStretch();

    _scrollArea->setWidgetResizable(true);
    _scrollArea->setWidget(content);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(selectAllButton, &QPushButton::clicked, this, &FlagSelectorDialog::onSelectAll);
    connect(clearAllButton, &QPushButton::clicked, this, &FlagSelectorDialog::onClearAll);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(_summaryLabel);
    layout->addLayout(buttonRow);
    layout->addWidget(_scrollArea, 1);
    layout->addWidget(buttons);

    refreshSummary();
}

void FlagSelectorDialog::refreshSummary()
{
    _summaryLabel->setText(tr("Decimal: %1 | Hex: 0x%2")
        .arg(_value)
        .arg(_value, 0, 16));
}

void FlagSelectorDialog::onToggleChanged()
{
    refreshSummary();
}

void FlagSelectorDialog::onSelectAll()
{
    const QVector<FlagBit> bits = FlagDefinitions::bitsForGroup(_flagGroup);
    for (const FlagBit& bit : bits)
        _value |= bit.value;

    const auto checkBoxes = _scrollArea->widget()->findChildren<QCheckBox*>();
    for (QCheckBox* checkBox : checkBoxes)
        checkBox->setChecked(true);

    refreshSummary();
}

void FlagSelectorDialog::onClearAll()
{
    _value = 0;
    const auto checkBoxes = _scrollArea->widget()->findChildren<QCheckBox*>();
    for (QCheckBox* checkBox : checkBoxes)
        checkBox->setChecked(false);
    refreshSummary();
}
