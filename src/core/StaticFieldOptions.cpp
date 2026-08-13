#include "StaticFieldOptions.h"

#include "SmartAiOptions.h"

namespace
{
QVector<FieldOption> makeStringOptions(std::initializer_list<const char*> values)
{
    QVector<FieldOption> options;
    options.reserve(static_cast<int>(values.size()));
    for (const char* value : values)
    {
        FieldOption option;
        option.label = QString::fromUtf8(value);
        option.value = QString::fromUtf8(value);
        options.append(option);
    }
    return options;
}

QVector<FieldOption> makeIntOptions(std::initializer_list<QPair<const char*, int>> values)
{
    QVector<FieldOption> options;
    options.reserve(static_cast<int>(values.size()));
    for (const auto& pair : values)
    {
        FieldOption option;
        option.label = QStringLiteral("%1 - %2").arg(pair.second).arg(QString::fromUtf8(pair.first));
        option.value = pair.second;
        options.append(option);
    }
    return options;
}
} // namespace

QVector<FieldOption> StaticFieldOptions::optionsForGroup(const QString& group)
{
    if (group == QStringLiteral("creature_ainame"))
    {
        return makeStringOptions({
            "",
            "NullCreatureAI",
            "SmartAI",
            "PassiveAI",
            "AggressorAI",
            "ReactorAI",
            "CombatAI",
            "ArcherAI",
            "TurretAI",
            "GuardAI",
            "PetAI",
            "TotemAI",
            "CritterAI",
            "TriggerAI",
            "VehicleAI",
            "OutdoorPvPObjectiveAI",
        });
    }

    if (group == QStringLiteral("gameobject_ainame"))
    {
        return makeStringOptions({
            "",
            "GameObjectAI",
            "SmartGameObjectAI",
        });
    }

    if (group == QStringLiteral("movement_type"))
    {
        return makeIntOptions({
            {"Idle", 0},
            {"Random", 1},
            {"Waypoint", 2},
        });
    }

    if (group == QStringLiteral("item_quality"))
    {
        return makeIntOptions({
            {"Poor", 0},
            {"Normal", 1},
            {"Uncommon", 2},
            {"Rare", 3},
            {"Epic", 4},
            {"Legendary", 5},
            {"Artifact", 6},
        });
    }

    if (group == QStringLiteral("item_bonding"))
    {
        return makeIntOptions({
            {"No bind", 0},
            {"Bind on pickup", 1},
            {"Bind on equip", 2},
            {"Bind on use", 3},
            {"Quest item", 4},
        });
    }

    if (group == QStringLiteral("item_class"))
    {
        return makeIntOptions({
            {"Consumable", 0},
            {"Container", 1},
            {"Weapon", 2},
            {"Gem", 3},
            {"Armor", 4},
            {"Reagent", 5},
            {"Projectile", 6},
            {"Trade Goods", 7},
            {"Generic", 8},
            {"Recipe", 9},
            {"Money", 10},
            {"Quiver", 11},
            {"Quest", 12},
            {"Key", 13},
            {"Permanent", 14},
            {"Miscellaneous", 15},
            {"Glyph", 16},
        });
    }

    if (group == QStringLiteral("condition_type"))
    {
        return makeIntOptions({
            {"None", 0},
            {"Aura", 1},
            {"Item", 2},
            {"Item Equipped", 3},
            {"Zone ID", 4},
            {"Reputation Rank", 5},
            {"Team", 6},
            {"Skill", 7},
            {"Quest Rewarded", 8},
            {"Quest Taken", 9},
            {"Drunken State", 10},
            {"World State", 11},
            {"Active Event", 12},
            {"Instance Info", 13},
            {"Quest None", 14},
            {"Class", 15},
            {"Race", 16},
            {"Achievement", 17},
            {"Title", 18},
            {"Spawn Mask", 19},
            {"Gender", 20},
            {"Unit State", 21},
            {"Map ID", 22},
            {"Area ID", 23},
            {"Creature Type", 24},
            {"Spell", 25},
            {"Phase ID", 26},
            {"Level", 27},
            {"Quest Complete", 28},
            {"Near Creature", 29},
            {"Near Gameobject", 30},
            {"Object Entry", 31},
            {"Type Mask", 32},
            {"Relation To", 33},
            {"Reaction To", 34},
            {"Distance To", 35},
            {"Alive", 36},
            {"HP Value", 37},
            {"HP Pct", 38},
            {"Terrain Swap", 39},
            {"In Water", 40},
            {"Stand State", 42},
            {"Charmed", 44},
            {"Pet Type", 45},
            {"Taxi", 46},
            {"Quest State", 47},
            {"Quest Objective Progress", 48},
        });
    }

    if (group == QStringLiteral("smart_event"))
        return SmartAiOptions::eventOptions();
    if (group == QStringLiteral("smart_action"))
        return SmartAiOptions::actionOptions();
    if (group == QStringLiteral("smart_target"))
        return SmartAiOptions::targetOptions();

    return {};
}
