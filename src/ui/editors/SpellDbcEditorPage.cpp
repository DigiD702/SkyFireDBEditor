#include "SpellDbcEditorPage.h"

#include "core/EntitySearchQueries.h"
#include "core/TableMetadata.h"

#include <QMessageBox>

SpellDbcEditorPage::SpellDbcEditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent)
    : SingleRowEditorPage(
        connection,
        sqlOutput,
        QStringLiteral("spell_dbc"),
        QStringLiteral("Id"),
        TableMetadata::spellDbcFields(),
        parent)
{
}

QString SpellDbcEditorPage::searchDialogTitle() const
{
    return tr("Search spell override");
}

QString SpellDbcEditorPage::searchPrompt() const
{
    return tr("Enter a spell ID or part of the override comment.");
}

QString SpellDbcEditorPage::searchSql(const QString& filter) const
{
    return EntitySearchQueries::spellDbc(connection(), filter);
}

void SpellDbcEditorPage::loadEntityById(const QString& id)
{
    QString errorMessage;
    const DatabaseResult loaded = connection()->query(
        QStringLiteral("SELECT * FROM `%1` WHERE `%2` = %3 LIMIT 1")
            .arg(tableName(), idColumn(), id),
        &errorMessage);

    if (!errorMessage.isEmpty())
    {
        QMessageBox::critical(this, searchDialogTitle(), errorMessage);
        return;
    }

    if (loaded.isEmpty())
    {
        DatabaseRow row;
        for (const FieldDefinition& field : fields())
        {
            if (field.type == FieldType::String)
                row.insert(field.name, QString());
            else
                row.insert(field.name, 0);
        }
        row.insert(idColumn(), id.toInt());
        setCurrentRow(row, true);
        emit statusMessage(tr("Creating new spell_dbc override for spell %1.").arg(id));
        return;
    }

    setCurrentRow(loaded.first(), false);
    emit statusMessage(tr("Loaded %1 %2.").arg(tableName(), id));
}
