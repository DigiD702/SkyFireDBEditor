#ifndef SKYFIRE_DB_EDITOR_FLAG_SELECTOR_DIALOG_H
#define SKYFIRE_DB_EDITOR_FLAG_SELECTOR_DIALOG_H

#include <QDialog>

class QLabel;
class QScrollArea;

class FlagSelectorDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FlagSelectorDialog(quint32 currentValue, const QString& flagGroup, QWidget* parent = nullptr);

    [[nodiscard]] quint32 value() const { return _value; }

private slots:
    void onToggleChanged();
    void onSelectAll();
    void onClearAll();

private:
    void refreshSummary();

    quint32 _value;
    QString _flagGroup;
    QLabel* _summaryLabel;
    QScrollArea* _scrollArea;
};

#endif
