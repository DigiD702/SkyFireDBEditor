#ifndef SKYFIRE_DB_EDITOR_FLAG_VALUE_EDITOR_H
#define SKYFIRE_DB_EDITOR_FLAG_VALUE_EDITOR_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;

class FlagValueEditor : public QWidget
{
    Q_OBJECT

public:
    FlagValueEditor(const QString& flagGroup, QWidget* parent = nullptr);

    void setValue(const QVariant& value);
    [[nodiscard]] QVariant value() const;

signals:
    void valueChanged();

private slots:
    void onOpenSelector();
    void onTextEdited();

private:
    void refreshHexLabel();

    QString _flagGroup;
    QLineEdit* _valueEdit;
    QLabel* _hexLabel;
    QPushButton* _selectButton;
};

#endif
