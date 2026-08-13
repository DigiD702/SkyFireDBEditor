#include "WikiFieldHints.h"

#include <QHash>

namespace
{
QString tcLink(const char* url, const char* label = nullptr)
{
    if (label)
        return QStringLiteral("%1\n%2").arg(QString::fromUtf8(label), QString::fromUtf8(url));
    return QString::fromUtf8(url);
}

const QHash<QString, QString>& columnHintsForTable(const QString& tableName)
{
    static const QHash<QString, QHash<QString, QString>> hintsByTable = {
        {QStringLiteral("creature_template"),
         {
             {QStringLiteral("entry"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130047/creature+template",
                     "Primary key. TC wiki: creature_template")},
             {QStringLiteral("modelid1"),
              tcLink("https://wowhead.com/mop-classic/model=", "Display ID. Wowhead model lookup:")},
             {QStringLiteral("faction_A"),
              tcLink("https://wowhead.com/mop-classic/faction=", "Faction template. Wowhead faction lookup:")},
             {QStringLiteral("faction_H"),
              tcLink("https://wowhead.com/mop-classic/faction=", "Faction template. Wowhead faction lookup:")},
             {QStringLiteral("InhabitType"),
              QStringLiteral("Bitmask: 1=ground, 2=water, 4=air, 8=root. TC wiki: creature_template")},
             {QStringLiteral("MovementType"),
              QStringLiteral("0=idle, 1=random, 2=waypoint. TC wiki: creature_template")},
             {QStringLiteral("trainer_type"),
              QStringLiteral("0=class, 1=mount, 2=tradeskill, 3=pet. TC wiki: creature_template")},
             {QStringLiteral("lootid"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130048/creature+loot+template",
                     "Loot template entry. Usually equals creature entry. TC wiki:")},
             {QStringLiteral("gossip_menu_id"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130042/gossip+menu",
                     "Gossip menu ID. TC wiki:")},
             {QStringLiteral("AIName"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130067/smart_scripts",
                     "Use SmartAI for scripted behavior. TC wiki:")},
             {QStringLiteral("ScriptName"),
              QStringLiteral("Optional C++ script in core. Leave empty for DB-only scripting.")},
             {QStringLiteral("mechanic_immune_mask"),
              QStringLiteral("Mechanic immunity bitmask. TC wiki: creature_template")},
             {QStringLiteral("VehicleId"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130096/Vehicle+Template",
                     "Vehicle template ID. TC wiki:")},
         }},
        {QStringLiteral("creature"),
         {
             {QStringLiteral("guid"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130046/creature",
                     "Spawn GUID (unique). Use Tools → GUID Search. TC wiki:")},
             {QStringLiteral("id"),
              tcLink("https://wowhead.com/mop-classic/npc=", "Creature template entry. Wowhead:")},
             {QStringLiteral("map"),
              tcLink("https://wowhead.com/mop-classic/zone=", "Map ID. Wowhead zone lookup:")},
             {QStringLiteral("spawnMask"),
              QStringLiteral("1=normal, 2=heroic, 4=10-man, 8=25-man, etc. TC wiki: creature")},
             {QStringLiteral("phaseId"),
              QStringLiteral("Phase ID from phase definitions. TC wiki: creature")},
             {QStringLiteral("MovementType"),
              QStringLiteral("0=idle, 1=random, 2=waypoint path. TC wiki: creature")},
             {QStringLiteral("equipment_id"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130044/creature+equip+template",
                     "Equipment template. TC wiki:")},
         }},
        {QStringLiteral("creature_addon"),
         {
             {QStringLiteral("guid"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130045/creature+addon",
                     "Must match creature.guid. TC wiki:")},
             {QStringLiteral("path_id"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130058/waypoint+data",
                     "Waypoint path ID. TC wiki:")},
             {QStringLiteral("bytes1"),
              QStringLiteral("Stand state, vis flags, anim tier. TC wiki: creature_addon")},
             {QStringLiteral("bytes2"),
              QStringLiteral("Sheath state and PvP flag. TC wiki: creature_addon")},
             {QStringLiteral("auras"),
              QStringLiteral("Space-separated spell IDs applied at spawn.")},
         }},
        {QStringLiteral("item_template"),
         {
             {QStringLiteral("entry"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130051/item+template",
                     "Primary key. TC wiki: item_template")},
             {QStringLiteral("displayid"),
              tcLink("https://wowhead.com/mop-classic/item=", "Client display ID. Wowhead item lookup:")},
             {QStringLiteral("InventoryType"),
              QStringLiteral("Equipment slot / bag type. TC wiki: item_template")},
             {QStringLiteral("Flags"),
              QStringLiteral("Item flags bitmask. TC wiki: item_template")},
             {QStringLiteral("FlagsExtra"),
              QStringLiteral("Extra item flags (Flags2 in client). TC wiki: item_template")},
             {QStringLiteral("startquest"),
              tcLink("https://wowhead.com/mop-classic/quest=", "Quest started on use. Wowhead:")},
             {QStringLiteral("lockid"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130053/lock",
                     "Lock picking entry. TC wiki:")},
             {QStringLiteral("itemset"),
              tcLink("https://wowhead.com/mop-classic/item-set=", "Item set ID. Wowhead:")},
         }},
        {QStringLiteral("gameobject_template"),
         {
             {QStringLiteral("entry"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130050/gameobject+template",
                     "Primary key. TC wiki: gameobject_template")},
             {QStringLiteral("type"),
              QStringLiteral("Gameobject type (door, chest, button, etc.). data0-data31 meaning depends on type. TC wiki:")},
             {QStringLiteral("displayId"),
              tcLink("https://wowhead.com/mop-classic/object=", "Display ID. Wowhead gameobject lookup:")},
             {QStringLiteral("AIName"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130067/smart_scripts",
                     "Use SmartGameObjectAI for scripted objects. TC wiki:")},
         }},
        {QStringLiteral("gameobject"),
         {
             {QStringLiteral("guid"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130049/gameobject",
                     "Spawn GUID (unique). Use Tools → GUID Search. TC wiki:")},
             {QStringLiteral("id"),
              tcLink("https://wowhead.com/mop-classic/object=", "Gameobject template entry. Wowhead:")},
             {QStringLiteral("state"),
              QStringLiteral("0=ready, 1=active/not ready. TC wiki: gameobject")},
         }},
        {QStringLiteral("quest_template"),
         {
             {QStringLiteral("Id"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130059/quest+template",
                     "Primary key. TC wiki: quest_template")},
             {QStringLiteral("Flags"),
              QStringLiteral("Quest flags bitmask. TC wiki: quest_template")},
             {QStringLiteral("Flags2"),
              QStringLiteral("Secondary quest flags. TC wiki: quest_template")},
             {QStringLiteral("SpecialFlags"),
              QStringLiteral("Special flags (auto-accept, etc.). TC wiki: quest_template")},
             {QStringLiteral("RequiredClasses"),
              QStringLiteral("Class bitmask. TC wiki: quest_template")},
             {QStringLiteral("RequiredRaces"),
              QStringLiteral("Race bitmask. TC wiki: quest_template")},
             {QStringLiteral("RewardMoney"),
              QStringLiteral("Copper reward. TC wiki: quest_template")},
         }},
        {QStringLiteral("smart_scripts"),
         {
             {QStringLiteral("entryorguid"),
              QStringLiteral("Positive = template entry, negative = spawn GUID. TC wiki: smart_scripts")},
             {QStringLiteral("source_type"),
              QStringLiteral("0=creature, 1=gameobject, 2=map, 9=areatrigger. TC wiki: smart_scripts")},
             {QStringLiteral("event_type"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130067/smart_scripts",
                     "Event type enum. TC wiki:")},
             {QStringLiteral("action_type"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130067/smart_scripts",
                     "Action type enum. TC wiki:")},
             {QStringLiteral("target_type"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130067/smart_scripts",
                     "Target type enum. TC wiki:")},
             {QStringLiteral("link"),
              QStringLiteral("Links to another script line id (runs immediately after). TC wiki: smart_scripts")},
         }},
        {QStringLiteral("creature_loot_template"),
         {
             {QStringLiteral("item"),
              QStringLiteral("Item entry, or negative reference_loot_template entry. TC wiki: creature_loot_template")},
             {QStringLiteral("ChanceOrQuestChance"),
              QStringLiteral("Positive = drop %, negative = quest-required drop %. TC wiki: creature_loot_template")},
             {QStringLiteral("mincountOrRef"),
              QStringLiteral("Min count, or negative reference template ID. TC wiki: creature_loot_template")},
             {QStringLiteral("lootmode"),
              QStringLiteral("Loot mode bitmask for which passes include this row. TC wiki: creature_loot_template")},
         }},
        {QStringLiteral("npc_vendor"),
         {
             {QStringLiteral("entry"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130056/npc+vendor",
                     "Creature template entry. TC wiki:")},
             {QStringLiteral("ExtendedCost"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130038/Item+Extended+Cost",
                     "Honor/badge currency cost. TC wiki:")},
         }},
        {QStringLiteral("npc_trainer"),
         {
             {QStringLiteral("entry"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130055/npc+trainer",
                     "Creature template entry. TC wiki:")},
             {QStringLiteral("reqskill"),
              tcLink("https://wowhead.com/mop-classic/skill=", "Required skill. Wowhead skill lookup:")},
         }},
        {QStringLiteral("gossip_menu"),
         {
             {QStringLiteral("MenuID"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130042/gossip+menu",
                     "Gossip menu ID. TC wiki:")},
             {QStringLiteral("TextID"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130057/npc+text",
                     "npc_text ID for this menu line. TC wiki:")},
         }},
        {QStringLiteral("gossip_menu_option"),
         {
             {QStringLiteral("OptionType"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130043/gossip+menu+option",
                     "Gossip option action type. TC wiki:")},
             {QStringLiteral("OptionNpcflag"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130087/NPC+flags",
                     "NPC flags while option is shown. TC wiki:")},
             {QStringLiteral("ActionMenuID"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130042/gossip+menu",
                     "Sub-menu opened when selected. TC wiki:")},
         }},
        {QStringLiteral("conditions"),
         {
             {QStringLiteral("SourceTypeOrReferenceId"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130039/conditions",
                     "Condition source type. TC wiki:")},
             {QStringLiteral("ConditionTypeOrReference"),
              tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130039/conditions",
                     "Condition type or negative reference ID. TC wiki:")},
         }},
    };

    static const QHash<QString, QString> empty;
    const auto it = hintsByTable.constFind(tableName);
    if (it != hintsByTable.cend())
        return *it;
    return empty;
}
} // namespace

QString WikiFieldHints::wowheadEntityHint(const QString& entityRef)
{
    if (entityRef == QStringLiteral("creature"))
        return QStringLiteral("Wowhead: https://wowhead.com/mop-classic/npc=");
    if (entityRef == QStringLiteral("item"))
        return QStringLiteral("Wowhead: https://wowhead.com/mop-classic/item=");
    if (entityRef == QStringLiteral("quest"))
        return QStringLiteral("Wowhead: https://wowhead.com/mop-classic/quest=");
    if (entityRef == QStringLiteral("gameobject"))
        return QStringLiteral("Wowhead: https://wowhead.com/mop-classic/object=");
    if (entityRef == QStringLiteral("spell"))
        return QStringLiteral("Wowhead: https://wowhead.com/mop-classic/spell=");
    return {};
}

QString WikiFieldHints::flagGroupHint(const QString& flagGroup)
{
    if (flagGroup == QStringLiteral("npcflag"))
    {
        return tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130087/NPC+flags",
                      "NPC interaction flags. TC wiki:");
    }
    if (flagGroup == QStringLiteral("unit_flags"))
    {
        return tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130093/Unit+flags",
                      "Unit flags bitmask. TC wiki:");
    }
    if (flagGroup == QStringLiteral("unit_flags2"))
    {
        return tcLink("https://trinitycore.atlassian.net/wiki/spaces/tc/pages/2130093/Unit+flags",
                      "Secondary unit flags. TC wiki:");
    }
    if (flagGroup == QStringLiteral("dynamicflags"))
    {
        return QStringLiteral("Dynamic flags (tap, loot sparkles, etc.). TC wiki: creature_template");
    }
    if (flagGroup == QStringLiteral("type_flags"))
    {
        return QStringLiteral("Creature type flags. TC wiki: creature_template");
    }
    if (flagGroup == QStringLiteral("flags_extra"))
    {
        return QStringLiteral("Extra creature flags. TC wiki: creature_template");
    }
    if (flagGroup == QStringLiteral("gameobject_flags"))
    {
        return QStringLiteral("Gameobject flags bitmask. TC wiki: gameobject_template");
    }
    return {};
}

QString WikiFieldHints::columnHint(const QString& tableName, const QString& columnName)
{
    return columnHintsForTable(tableName).value(columnName);
}

void WikiFieldHints::applyToFields(const QString& tableName, QVector<FieldDefinition>& fields)
{
    for (FieldDefinition& field : fields)
    {
        if (!field.wikiHint.isEmpty())
            continue;

        if (!field.entityRef.isEmpty())
        {
            field.wikiHint = wowheadEntityHint(field.entityRef);
            continue;
        }

        if (!field.flagGroup.isEmpty())
        {
            field.wikiHint = flagGroupHint(field.flagGroup);
            if (!field.wikiHint.isEmpty())
                continue;
        }

        const QString hint = columnHint(tableName, field.name);
        if (!hint.isEmpty())
            field.wikiHint = hint;
    }
}
