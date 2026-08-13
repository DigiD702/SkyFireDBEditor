#ifndef SKYFIRE_DB_EDITOR_SQL_OUTPUT_WIDGET_H
#define SKYFIRE_DB_EDITOR_SQL_OUTPUT_WIDGET_H

#include "core/DatabaseConnection.h"

#include <QWidget>

class QComboBox;
class QPlainTextEdit;
class QPushButton;

class SqlOutputWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SqlOutputWidget(DatabaseConnection* connection, QWidget* parent = nullptr);

    void setDiffQuery(const QString& query);
    void setFullQuery(const QString& query);
    void clearQueries();

signals:
    void queryExecuted(bool success, const QString& message);

private slots:
    void onCopyClicked();
    void onExportClicked();
    void onExecuteClicked();
    void onQueryTypeChanged(int index);

private:
    [[nodiscard]] QString activeQuery() const;

    DatabaseConnection* _connection;
    QComboBox* _queryType;
    QPlainTextEdit* _output;
    QPushButton* _copyButton;
    QPushButton* _exportButton;
    QPushButton* _executeButton;
    QString _diffQuery;
    QString _fullQuery;
};

#endif
