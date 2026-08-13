#include "FlagValueEditor.h"

#include "FlagSelectorDialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpressionValidator>

FlagValueEditor::FlagValueEditor(const QString& flagGroup, QWidget* parent)
    : QWidget(parent)
    , _flagGroup(flagGroup)
    , _valueEdit(new QLineEdit(this))
    , _hexLabel(new QLabel(this))
    , _selectButton(new QPushButton(tr("Flags..."), this))
{
    _valueEdit->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("\\d*")), this));

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(_valueEdit, 1);
    layout->addWidget(_hexLabel);
    layout->addWidget(_selectButton);

    connect(_valueEdit, &QLineEdit::textEdited, this, &FlagValueEditor::onTextEdited);
    connect(_selectButton, &QPushButton::clicked, this, &FlagValueEditor::onOpenSelector);
}

void FlagValueEditor::setValue(const QVariant& value)
{
    _valueEdit->setText(QString::number(value.toULongLong()));
    refreshHexLabel();
}

QVariant FlagValueEditor::value() const
{
    return _valueEdit->text().isEmpty() ? QVariant(0) : QVariant(_valueEdit->text().toULongLong());
}

void FlagValueEditor::onOpenSelector()
{
    FlagSelectorDialog dialog(_valueEdit->text().toULongLong(), _flagGroup, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    setValue(dialog.value());
    emit valueChanged();
}

void FlagValueEditor::onTextEdited()
{
    refreshHexLabel();
    emit valueChanged();
}

void FlagValueEditor::refreshHexLabel()
{
    const quint32 numericValue = _valueEdit->text().toULongLong();
    _hexLabel->setText(QStringLiteral("0x%1").arg(numericValue, 0, 16));
}
