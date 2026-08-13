#include "EditorPage.h"

EditorPage::EditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent)
    : QWidget(parent)
    , _connection(connection)
    , _sqlOutput(sqlOutput)
{
}
