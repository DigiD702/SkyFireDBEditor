#include "EntityNameResolver.h"

#include "DbcCsvResolver.h"

#include <QHash>

namespace
{
struct EntityLookup
{
    QString table;
    QString idColumn;
    QString nameColumn;
    QString wowheadPath;
};

const QHash<QString, EntityLookup>& lookups()
{
    static const QHash<QString, EntityLookup> table = {
        {QStringLiteral("creature"),
         {QStringLiteral("creature_template"), QStringLiteral("entry"), QStringLiteral("name"), QStringLiteral("npc")}},
        {QStringLiteral("item"),
         {QStringLiteral("item_template"), QStringLiteral("entry"), QStringLiteral("name"), QStringLiteral("item")}},
        {QStringLiteral("quest"),
         {QStringLiteral("quest_template"), QStringLiteral("Id"), QStringLiteral("Title"), QStringLiteral("quest")}},
        {QStringLiteral("gameobject"),
         {QStringLiteral("gameobject_template"), QStringLiteral("entry"), QStringLiteral("name"), QStringLiteral("object")}},
        {QStringLiteral("page_text"),
         {QStringLiteral("page_text"), QStringLiteral("entry"), QStringLiteral("text"), QStringLiteral("")}},
        {QStringLiteral("spell"),
         {QStringLiteral("spell_dbc"), QStringLiteral("Id"), QStringLiteral("Comment"), QStringLiteral("spell")}},
    };
    return table;
}

const EntityLookup* lookupFor(const QString& entityRef)
{
    const auto it = lookups().constFind(entityRef);
    if (it == lookups().cend())
        return nullptr;
    return &(*it);
}
} // namespace

QString EntityNameResolver::resolve(DatabaseConnection* connection, const QString& entityRef, int id)
{
    if (!connection || id <= 0 || entityRef.isEmpty())
        return {};

    if (entityRef == QStringLiteral("spell"))
    {
        QString errorMessage;
        const DatabaseResult result = connection->query(
            QStringLiteral("SELECT Comment FROM spell_dbc WHERE Id = %1 LIMIT 1").arg(id),
            &errorMessage);

        if (!result.isEmpty() && errorMessage.isEmpty())
        {
            const QString comment = result.first().value(QStringLiteral("Comment")).toString().trimmed();
            if (!comment.isEmpty())
                return comment;
        }

        return DbcCsvResolver::spellName(id);
    }

    const EntityLookup* lookup = lookupFor(entityRef);
    if (!lookup)
        return {};

    QString errorMessage;
    const DatabaseResult result = connection->query(
        QStringLiteral("SELECT `%1` AS resolved_name FROM `%2` WHERE `%3` = %4 LIMIT 1")
            .arg(lookup->nameColumn, lookup->table, lookup->idColumn)
            .arg(id),
        &errorMessage);

    if (result.isEmpty() || !errorMessage.isEmpty())
        return {};

    return result.first().value(QStringLiteral("resolved_name")).toString();
}

QString EntityNameResolver::wowheadUrl(const QString& entityRef, int id)
{
    if (id <= 0)
        return {};

    const EntityLookup* lookup = lookupFor(entityRef);
    if (!lookup || lookup->wowheadPath.isEmpty())
        return {};

    return QStringLiteral("https://wowhead.com/mop-classic/%1=%2").arg(lookup->wowheadPath).arg(id);
}

QString EntityNameResolver::formatPreview(DatabaseConnection* connection, const QString& entityRef, int id)
{
    if (id <= 0)
        return QStringLiteral("—");

    const QString name = resolve(connection, entityRef, id);
    if (!name.isEmpty())
        return name;

    if (entityRef == QStringLiteral("spell"))
        return QStringLiteral("Spell #%1").arg(id);

    return QStringLiteral("Unknown %1 #%2").arg(entityRef).arg(id);
}
