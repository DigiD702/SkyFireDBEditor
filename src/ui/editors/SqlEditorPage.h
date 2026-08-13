#ifndef SKYFIRE_DB_EDITOR_SQL_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_SQL_EDITOR_PAGE_H

#include "ui/editors/EditorPage.h"

#include "core/DatabaseConnection.h"

class QPlainTextEdit;
class QTableWidget;

class SqlEditorPage : public EditorPage
{
    Q_OBJECT

public:
    SqlEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent = nullptr);

    [[nodiscard]] QString editorId() const override { return QStringLiteral("sql"); }
    [[nodiscard]] QString editorTitle() const override { return tr("SQL Editor"); }

private slots:
    void onRunQuery();

private:
    void populateResults(const DatabaseResult& rows, const QStringList& columnOrder);

    QPlainTextEdit* _queryInput;
    QTableWidget* _results;
};

#endif
