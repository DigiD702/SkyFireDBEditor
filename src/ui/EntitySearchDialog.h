#ifndef SKYFIRE_DB_EDITOR_ENTITY_SEARCH_DIALOG_H
#define SKYFIRE_DB_EDITOR_ENTITY_SEARCH_DIALOG_H

#include "core/DatabaseConnection.h"

#include <QDialog>
#include <functional>

class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class EntitySearchDialog : public QDialog
{
    Q_OBJECT

public:
    using QueryProvider = std::function<QString(const QString& filter)>;

    EntitySearchDialog(
        DatabaseConnection* connection,
        const QString& title,
        const QString& idColumn,
        QWidget* parent = nullptr);

    void setQueryProvider(QueryProvider provider);
    void setPrompt(const QString& prompt);
    void setInitialFilter(const QString& filter);
    void searchNow();

    [[nodiscard]] QString selectedId() const;

    static bool pick(
        DatabaseConnection* connection,
        const QString& title,
        const QString& idColumn,
        QueryProvider provider,
        QString* selectedId,
        QWidget* parent,
        const QString& initialFilter = QString());

private slots:
    void onSearchClicked();
    void onResultDoubleClicked(int row, int column);
    void onAcceptSelection();

private:
    void runSearch(const QString& filter);
    void populateResults(const DatabaseResult& results);
    [[nodiscard]] QString detectNameColumn(const DatabaseRow& row) const;

    DatabaseConnection* _connection;
    QString _idColumn;
    QString _nameColumn;
    QueryProvider _queryProvider;
    QString _selectedId;

    QLineEdit* _filterInput;
    QTableWidget* _resultsTable;
    QLabel* _statusLabel;
    QPushButton* _selectButton;
};

#endif
