#include "EditorCrossReferences.h"

#include "DatabaseRowUtils.h"

namespace
{
CrossReferenceLink makeLink(
    const QString& editorId,
    const QString& label,
    const QString& tableName,
    const QString& entryColumn = QStringLiteral("entry"),
    const QString& extraWhere = QString(),
    const QVariantMap& navigationContext = {})
{
    CrossReferenceLink link;
    link.editorId = editorId;
    link.label = label;
    link.tableName = tableName;
    link.entryColumn = entryColumn;
    link.extraWhere = extraWhere;
    link.navigationContext = navigationContext;
    return link;
}
} // namespace

QVector<CrossReferenceLink> EditorCrossReferences::linksForTable(const QString& tableName)
{
    if (tableName == QStringLiteral("creature_template"))
    {
        return {
            makeLink(QStringLiteral("creature_template_addon"), QStringLiteral("Template Addon"), QStringLiteral("creature_template_addon")),
            []() {
                CrossReferenceLink link = makeLink(
                    QStringLiteral("creature_model_info"),
                    QStringLiteral("Model Info"),
                    QStringLiteral("creature_model_info"),
                    QStringLiteral("modelid"));
                link.countSql = QStringLiteral(
                    "SELECT COUNT(*) AS row_count FROM creature_model_info cmi "
                    "WHERE cmi.modelid IN ("
                    "  SELECT modelid1 FROM creature_template WHERE entry = %1 AND modelid1 > 0 "
                    "  UNION SELECT modelid2 FROM creature_template WHERE entry = %1 AND modelid2 > 0 "
                    "  UNION SELECT modelid3 FROM creature_template WHERE entry = %1 AND modelid3 > 0 "
                    "  UNION SELECT modelid4 FROM creature_template WHERE entry = %1 AND modelid4 > 0"
                    ")");
                return link;
            }(),
            makeLink(QStringLiteral("creature_movement"), QStringLiteral("Movement"), QStringLiteral("creature_template")),
            makeLink(QStringLiteral("creature_resistances"), QStringLiteral("Resistances"), QStringLiteral("creature_template")),
            makeLink(QStringLiteral("creature_spells"), QStringLiteral("Spells"), QStringLiteral("creature_template")),
            makeLink(QStringLiteral("creature_quest_items"), QStringLiteral("Quest Items"), QStringLiteral("creature_template")),
            makeLink(QStringLiteral("creature_onkill_reputation"), QStringLiteral("Onkill Rep"), QStringLiteral("creature_onkill_reputation"), QStringLiteral("creature_id")),
            makeLink(QStringLiteral("creature_equip"), QStringLiteral("Equip"), QStringLiteral("creature_equip_template")),
            makeLink(QStringLiteral("creature_loot"), QStringLiteral("Loot"), QStringLiteral("creature_loot_template")),
            makeLink(QStringLiteral("creature_quest_loot"), QStringLiteral("Quest Loot"), QStringLiteral("creature_loot_template")),
            makeLink(QStringLiteral("creature_pickpocket_loot"), QStringLiteral("Pickpocket"), QStringLiteral("pickpocketing_loot_template")),
            makeLink(QStringLiteral("creature_skinning_loot"), QStringLiteral("Skinning"), QStringLiteral("skinning_loot_template")),
            makeLink(QStringLiteral("creature_vendor"), QStringLiteral("Vendor"), QStringLiteral("npc_vendor")),
            makeLink(QStringLiteral("creature_trainer"), QStringLiteral("Trainer"), QStringLiteral("npc_trainer")),
            []() {
                CrossReferenceLink link = makeLink(
                    QStringLiteral("gossip_menu"),
                    QStringLiteral("Gossip Menu"),
                    QStringLiteral("gossip_menu"),
                    QStringLiteral("MenuID"));
                link.valueField = QStringLiteral("gossip_menu_id");
                return link;
            }(),
            []() {
                CrossReferenceLink link = makeLink(
                    QStringLiteral("creature_conditions"),
                    QStringLiteral("Conditions"),
                    QStringLiteral("conditions"),
                    QStringLiteral("SourceEntry"),
                    QStringLiteral("AND SourceTypeOrReferenceId = 23"));
                link.navigationContext.insert(QStringLiteral("source_type"), 23);
                return link;
            }(),
            []() {
                CrossReferenceLink link = makeLink(
                    QStringLiteral("creature"),
                    QStringLiteral("SmartAI"),
                    QStringLiteral("smart_scripts"),
                    QStringLiteral("entryorguid"),
                    QStringLiteral("AND source_type = 0"));
                link.navigationContext.insert(QStringLiteral("smartai"), true);
                link.navigationContext.insert(QStringLiteral("source_type"), 0);
                return link;
            }(),
            makeLink(QStringLiteral("creature_spawn"), QStringLiteral("Spawns"), QStringLiteral("creature"), QStringLiteral("id")),
            []() {
                CrossReferenceLink link = makeLink(
                    QStringLiteral("creature_addon"),
                    QStringLiteral("Spawn Addon"),
                    QStringLiteral("creature_addon"),
                    QStringLiteral("guid"));
                link.countSql = QStringLiteral(
                    "SELECT COUNT(*) AS row_count FROM creature_addon ca "
                    "INNER JOIN creature c ON ca.guid = c.guid WHERE c.id = %1");
                return link;
            }(),
            makeLink(QStringLiteral("creature_text"), QStringLiteral("Text"), QStringLiteral("creature_text")),
            []() {
                CrossReferenceLink link = makeLink(
                    QStringLiteral("creature_formations"),
                    QStringLiteral("Formations"),
                    QStringLiteral("creature_formations"),
                    QStringLiteral("memberGUID"));
                link.countSql = QStringLiteral(
                    "SELECT COUNT(*) AS row_count FROM creature_formations cf "
                    "INNER JOIN creature c ON cf.memberGUID = c.guid WHERE c.id = %1");
                return link;
            }(),
        };
    }

    if (tableName == QStringLiteral("item_template"))
    {
        return {
            []() {
                CrossReferenceLink link = makeLink(
                    QStringLiteral("item_enchantment"),
                    QStringLiteral("Enchantment Template"),
                    QStringLiteral("item_enchantment_template"),
                    QStringLiteral("entry"));
                link.valueField = QStringLiteral("RandomProperty");
                link.fallbackValueFields = {QStringLiteral("RandomSuffix")};
                link.showWhenValueMissing = true;
                return link;
            }(),
            makeLink(QStringLiteral("item_loot"), QStringLiteral("Item Loot"), QStringLiteral("item_loot_template")),
            makeLink(QStringLiteral("disenchant_loot"), QStringLiteral("Disenchant"), QStringLiteral("disenchant_loot_template")),
            makeLink(QStringLiteral("prospecting_loot"), QStringLiteral("Prospecting"), QStringLiteral("prospecting_loot_template")),
            makeLink(QStringLiteral("milling_loot"), QStringLiteral("Milling"), QStringLiteral("milling_loot_template")),
        };
    }

    if (tableName == QStringLiteral("gameobject_template"))
    {
        return {
            makeLink(QStringLiteral("gameobject_quest_items"), QStringLiteral("Quest Items"), QStringLiteral("gameobject_template")),
            makeLink(QStringLiteral("gameobject_loot"), QStringLiteral("Gameobject Loot"), QStringLiteral("gameobject_loot_template")),
            []() {
                CrossReferenceLink link = makeLink(
                    QStringLiteral("gameobject"),
                    QStringLiteral("SmartAI"),
                    QStringLiteral("smart_scripts"),
                    QStringLiteral("entryorguid"),
                    QStringLiteral("AND source_type = 1"));
                link.navigationContext.insert(QStringLiteral("smartai"), true);
                link.navigationContext.insert(QStringLiteral("source_type"), 1);
                return link;
            }(),
            makeLink(QStringLiteral("gameobject_spawn"), QStringLiteral("Spawns"), QStringLiteral("gameobject"), QStringLiteral("id")),
        };
    }

    if (tableName == QStringLiteral("quest_template"))
    {
        return {
            makeLink(QStringLiteral("locales_quest"), QStringLiteral("Template Locale"), QStringLiteral("locales_quest"), QStringLiteral("Id")),
            makeLink(QStringLiteral("quest_offer_reward"), QStringLiteral("Offer Reward"), QStringLiteral("quest_template"), QStringLiteral("Id")),
            makeLink(QStringLiteral("quest_request_items"), QStringLiteral("Request Items"), QStringLiteral("quest_template"), QStringLiteral("Id")),
            makeLink(QStringLiteral("creature_queststarter"), QStringLiteral("Creature Queststarter"), QStringLiteral("creature_queststarter"), QStringLiteral("quest")),
            makeLink(QStringLiteral("creature_questender"), QStringLiteral("Creature Questender"), QStringLiteral("creature_questender"), QStringLiteral("quest")),
            makeLink(QStringLiteral("gameobject_queststarter"), QStringLiteral("Gameobject Queststarter"), QStringLiteral("gameobject_queststarter"), QStringLiteral("quest")),
            makeLink(QStringLiteral("gameobject_questender"), QStringLiteral("Gameobject Questender"), QStringLiteral("gameobject_questender"), QStringLiteral("quest")),
        };
    }

    if (tableName == QStringLiteral("creature_template_addon"))
    {
        return {
            []() {
                CrossReferenceLink link = makeLink(
                    QStringLiteral("waypoint_data"),
                    QStringLiteral("Waypoint Data"),
                    QStringLiteral("waypoint_data"),
                    QStringLiteral("id"));
                link.valueField = QStringLiteral("path_id");
                return link;
            }(),
        };
    }

    return {};
}

CrossReferenceLink EditorCrossReferences::parentTemplateLinkForLootEditor(const QString& lootEditorId)
{
    if (lootEditorId == QStringLiteral("creature_loot")
        || lootEditorId == QStringLiteral("creature_quest_loot")
        || lootEditorId == QStringLiteral("creature_pickpocket_loot")
        || lootEditorId == QStringLiteral("creature_skinning_loot"))
        return makeLink(QStringLiteral("creature"), QStringLiteral("Creature Template"), QStringLiteral("creature_template"));
    if (lootEditorId == QStringLiteral("creature_vendor"))
        return makeLink(QStringLiteral("creature"), QStringLiteral("Creature Template"), QStringLiteral("creature_template"));
    if (lootEditorId == QStringLiteral("creature_trainer"))
        return makeLink(QStringLiteral("creature"), QStringLiteral("Creature Template"), QStringLiteral("creature_template"));
    if (lootEditorId == QStringLiteral("gossip_menu"))
        return makeLink(QStringLiteral("creature"), QStringLiteral("Creature Template"), QStringLiteral("creature_template"));
    if (lootEditorId == QStringLiteral("creature_conditions"))
        return makeLink(QStringLiteral("creature"), QStringLiteral("Creature Template"), QStringLiteral("creature_template"));
    if (lootEditorId == QStringLiteral("creature_spawn") || lootEditorId == QStringLiteral("creature_addon"))
        return makeLink(QStringLiteral("creature"), QStringLiteral("Creature Template"), QStringLiteral("creature_template"));
    if (lootEditorId == QStringLiteral("creature_template_addon")
        || lootEditorId == QStringLiteral("creature_onkill_reputation")
        || lootEditorId == QStringLiteral("creature_equip")
        || lootEditorId == QStringLiteral("creature_text")
        || lootEditorId == QStringLiteral("creature_formations")
        || lootEditorId == QStringLiteral("creature_model_info")
        || lootEditorId == QStringLiteral("creature_movement")
        || lootEditorId == QStringLiteral("creature_resistances")
        || lootEditorId == QStringLiteral("creature_spells")
        || lootEditorId == QStringLiteral("creature_quest_items"))
    {
        return makeLink(QStringLiteral("creature"), QStringLiteral("Creature Template"), QStringLiteral("creature_template"));
    }
    if (lootEditorId == QStringLiteral("gameobject_spawn"))
        return makeLink(QStringLiteral("gameobject"), QStringLiteral("Gameobject Template"), QStringLiteral("gameobject_template"));
    if (lootEditorId == QStringLiteral("gameobject_quest_items"))
        return makeLink(QStringLiteral("gameobject"), QStringLiteral("Gameobject Template"), QStringLiteral("gameobject_template"));
    if (lootEditorId == QStringLiteral("gossip_menu_option"))
        return makeLink(QStringLiteral("gossip_menu"), QStringLiteral("Gossip Menu"), QStringLiteral("gossip_menu"), QStringLiteral("MenuID"));
    if (lootEditorId == QStringLiteral("gameobject_loot"))
        return makeLink(QStringLiteral("gameobject"), QStringLiteral("Gameobject Template"), QStringLiteral("gameobject_template"));
    if (lootEditorId == QStringLiteral("item_loot")
        || lootEditorId == QStringLiteral("disenchant_loot")
        || lootEditorId == QStringLiteral("prospecting_loot")
        || lootEditorId == QStringLiteral("milling_loot")
        || lootEditorId == QStringLiteral("item_enchantment"))
    {
        return makeLink(QStringLiteral("item"), QStringLiteral("Item Template"), QStringLiteral("item_template"));
    }

    return {};
}

QVariant EditorCrossReferences::resolveLinkValue(
    const CrossReferenceLink& link,
    const DatabaseRow& row,
    const QVariant& entryValue)
{
    if (link.valueField.isEmpty())
        return entryValue;

    const auto valueForField = [&row](const QString& fieldName) -> QVariant
    {
        return DatabaseRowUtils::valueForColumn(row, fieldName);
    };

    QVariant linkValue = valueForField(link.valueField);
    if (linkValue.toInt() > 0)
        return linkValue;

    for (const QString& fallbackField : link.fallbackValueFields)
    {
        linkValue = valueForField(fallbackField);
        if (linkValue.toInt() > 0)
            return linkValue;
    }

    return linkValue;
}

int EditorCrossReferences::rowCount(DatabaseConnection* connection, const CrossReferenceLink& link, const QVariant& entryValue)
{
    if (!connection || entryValue.isNull())
        return 0;

    QString errorMessage;
    const QString sql = link.countSql.isEmpty()
        ? QStringLiteral("SELECT COUNT(*) AS row_count FROM `%1` WHERE `%2` = %3 %4")
              .arg(link.tableName, link.entryColumn, entryValue.toString(), link.extraWhere)
        : link.countSql.arg(entryValue.toString());

    const DatabaseResult result = connection->query(sql, &errorMessage);

    if (result.isEmpty() || !errorMessage.isEmpty())
        return 0;

    return result.first().value(QStringLiteral("row_count")).toInt();
}
