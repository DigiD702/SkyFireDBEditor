#include "TableMetadata.h"
#include "WikiFieldHints.h"

namespace
{
FieldDefinition integerField(const char* name, const char* group, const char* tooltip = nullptr, bool primaryKey = false)
{
    FieldDefinition field;
    field.name = QString::fromUtf8(name);
    field.type = FieldType::Integer;
    field.group = QString::fromUtf8(group);
    if (tooltip)
        field.tooltip = QString::fromUtf8(tooltip);
    field.primaryKey = primaryKey;
    return field;
}

FieldDefinition floatField(const char* name, const char* group, const char* tooltip = nullptr)
{
    FieldDefinition field;
    field.name = QString::fromUtf8(name);
    field.type = FieldType::Float;
    field.group = QString::fromUtf8(group);
    if (tooltip)
        field.tooltip = QString::fromUtf8(tooltip);
    return field;
}

FieldDefinition stringField(const char* name, const char* group, const char* tooltip = nullptr)
{
    FieldDefinition field;
    field.name = QString::fromUtf8(name);
    field.type = FieldType::String;
    field.group = QString::fromUtf8(group);
    if (tooltip)
        field.tooltip = QString::fromUtf8(tooltip);
    return field;
}

FieldDefinition optionStringField(const char* name, const char* group, const char* optionGroup, const char* tooltip = nullptr)
{
    FieldDefinition field = stringField(name, group, tooltip);
    field.optionGroup = QString::fromUtf8(optionGroup);
    return field;
}

FieldDefinition optionIntegerField(const char* name, const char* group, const char* optionGroup, const char* tooltip = nullptr)
{
    FieldDefinition field = integerField(name, group, tooltip);
    field.optionGroup = QString::fromUtf8(optionGroup);
    return field;
}

FieldDefinition flagIntegerField(const char* name, const char* group, const char* flagGroup, const char* tooltip = nullptr)
{
    FieldDefinition field = integerField(name, group, tooltip);
    field.flagGroup = QString::fromUtf8(flagGroup);
    return field;
}

FieldDefinition entityIntegerField(
    const char* name,
    const char* group,
    const char* entityRef,
    const char* tooltip = nullptr)
{
    FieldDefinition field = integerField(name, group, tooltip);
    field.entityRef = QString::fromUtf8(entityRef);
    return field;
}

FieldDefinition displayStringField(const char* name, const char* group, const char* tooltip = nullptr)
{
    FieldDefinition field = stringField(name, group, tooltip);
    field.readOnly = true;
    return field;
}

QVector<FieldDefinition> fieldsFromGroups(
    const QVector<FieldDefinition>& source,
    const QStringList& groups,
    bool includeReadOnlyEntry = true)
{
    QVector<FieldDefinition> fields;
    for (const FieldDefinition& field : source)
    {
        if (field.name == QStringLiteral("entry"))
        {
            if (!includeReadOnlyEntry)
                continue;

            FieldDefinition entryField = field;
            entryField.readOnly = true;
            fields.append(entryField);
            continue;
        }

        if (groups.contains(field.group))
            fields.append(field);
    }
    return fields;
}
} // namespace

QVector<FieldDefinition> TableMetadata::gameTeleFields()
{
    return {
        integerField("id", "Identity", "Teleport entry ID (auto-increment).", true),
        stringField("name", "Identity", "Teleport name used with GM .tele commands."),
        floatField("position_x", "Position", "World X coordinate."),
        floatField("position_y", "Position", "World Y coordinate."),
        floatField("position_z", "Position", "World Z coordinate."),
        floatField("orientation", "Position", "Facing orientation in radians."),
        integerField("map", "Position", "Map ID (0 = Eastern Kingdoms, 1 = Kalimdor, etc.)."),
    };
}

QVector<FieldDefinition> TableMetadata::creatureTemplateFields()
{
    QVector<FieldDefinition> fields = {
        integerField("entry", "Identity", "Unique creature template ID.", true),
        stringField("name", "Identity", "Display name shown in-game."),
        stringField("subname", "Identity", "Subtitle shown below the creature name."),
        stringField("IconName", "Identity", "Minimap icon name, if any."),
        integerField("modelid1", "Models", "Primary display model ID."),
        integerField("modelid2", "Models", "Alternate display model ID."),
        integerField("modelid3", "Models", "Alternate display model ID."),
        integerField("modelid4", "Models", "Alternate display model ID."),
        integerField("minlevel", "Levels", "Minimum level of the creature."),
        integerField("maxlevel", "Levels", "Maximum level of the creature."),
        integerField("exp", "Levels", "Expansion content group for level scaling."),
        integerField("exp_unk", "Levels", "Unknown expansion field retained for compatibility."),
        integerField("faction_A", "Factions", "Alliance faction template ID."),
        integerField("faction_H", "Factions", "Horde faction template ID."),
        flagIntegerField("npcflag", "Flags", "npcflag", "NPC interaction flags bitmask."),
        flagIntegerField("unit_flags", "Flags", "unit_flags", "Unit flags bitmask."),
        flagIntegerField("unit_flags2", "Flags", "unit_flags2", "Secondary unit flags bitmask."),
        flagIntegerField("dynamicflags", "Flags", "dynamicflags", "Dynamic flags bitmask."),
        flagIntegerField("type_flags", "Flags", "type_flags", "Creature type flags bitmask."),
        integerField("type_flags2", "Flags", "Secondary creature type flags bitmask."),
        flagIntegerField("flags_extra", "Flags", "flags_extra", "Extra creature flags bitmask."),
        floatField("speed_walk", "Movement", "Walking speed multiplier."),
        floatField("speed_run", "Movement", "Running speed multiplier."),
        floatField("scale", "Movement", "Model scale multiplier."),
        optionIntegerField("MovementType", "Movement", "movement_type", "Idle movement generator type."),
        integerField("InhabitType", "Movement", "Ground/water/air inhabiting flags."),
        floatField("HoverHeight", "Movement", "Hover height above ground."),
        integerField("movementId", "Movement", "Movement override ID."),
        integerField("mindmg", "Combat", "Minimum melee damage."),
        integerField("maxdmg", "Combat", "Maximum melee damage."),
        integerField("dmgschool", "Combat", "Damage school for melee attacks."),
        integerField("attackpower", "Combat", "Melee attack power."),
        floatField("dmg_multiplier", "Combat", "Global damage multiplier."),
        integerField("baseattacktime", "Combat", "Base melee attack time in milliseconds."),
        integerField("rangeattacktime", "Combat", "Base ranged attack time in milliseconds."),
        integerField("minrangedmg", "Combat", "Minimum ranged damage."),
        integerField("maxrangedmg", "Combat", "Maximum ranged damage."),
        integerField("rangedattackpower", "Combat", "Ranged attack power."),
        integerField("unit_class", "Combat", "Unit class (warrior, mage, etc.)."),
        integerField("type", "Combat", "Creature type (beast, humanoid, etc.)."),
        integerField("family", "Combat", "Creature family for hunter pets."),
        integerField("npc_rank", "Combat", "NPC rank (normal, elite, boss)."),
        integerField("lootid", "Loot", "Creature loot template entry. Usually matches this creature's entry."),
        integerField("pickpocketloot", "Loot", "Pickpocket loot template entry."),
        integerField("skinloot", "Loot", "Skinning loot template entry."),
        integerField("mingold", "Loot", "Minimum copper dropped."),
        integerField("maxgold", "Loot", "Maximum copper dropped."),
        integerField("resistance1", "Resistances", "Physical resistance."),
        integerField("resistance2", "Resistances", "Holy resistance."),
        integerField("resistance3", "Resistances", "Fire resistance."),
        integerField("resistance4", "Resistances", "Nature resistance."),
        integerField("resistance5", "Resistances", "Frost resistance."),
        integerField("resistance6", "Resistances", "Shadow resistance."),
        entityIntegerField("spell1", "Spells", "spell", "Passive or cast spell slot 1."),
        entityIntegerField("spell2", "Spells", "spell", "Passive or cast spell slot 2."),
        entityIntegerField("spell3", "Spells", "spell", "Passive or cast spell slot 3."),
        entityIntegerField("spell4", "Spells", "spell", "Passive or cast spell slot 4."),
        entityIntegerField("spell5", "Spells", "spell", "Passive or cast spell slot 5."),
        entityIntegerField("spell6", "Spells", "spell", "Passive or cast spell slot 6."),
        entityIntegerField("spell7", "Spells", "spell", "Passive or cast spell slot 7."),
        entityIntegerField("spell8", "Spells", "spell", "Passive or cast spell slot 8."),
        integerField("PetSpellDataId", "Spells", "Pet spell data template ID."),
        integerField("VehicleId", "Scripts", "Vehicle template ID."),
        optionStringField("AIName", "Scripts", "creature_ainame", "Core AI script name (SmartAI, NullCreatureAI, etc.)."),
        stringField("ScriptName", "Scripts", "C++ script name bound in core."),
        integerField("gossip_menu_id", "Scripts", "Gossip menu ID linked to this creature. See Gossip editor."),
        integerField("trainer_type", "Trainer", "Trainer type if this NPC trains players."),
        integerField("trainer_class", "Trainer", "Class restriction for trainer."),
        integerField("trainer_race", "Trainer", "Race restriction for trainer."),
        integerField("difficulty_entry_1", "Difficulty", "Heroic or difficulty entry 1."),
        integerField("difficulty_entry_2", "Difficulty", "Difficulty entry 2."),
        integerField("difficulty_entry_3", "Difficulty", "Difficulty entry 3."),
        entityIntegerField("KillCredit1", "Quest", "creature", "Quest kill credit creature entry 1."),
        entityIntegerField("KillCredit2", "Quest", "creature", "Quest kill credit creature entry 2."),
        entityIntegerField("questItem1", "Quest", "item", "Required quest item ID 1."),
        entityIntegerField("questItem2", "Quest", "item", "Required quest item ID 2."),
        entityIntegerField("questItem3", "Quest", "item", "Required quest item ID 3."),
        entityIntegerField("questItem4", "Quest", "item", "Required quest item ID 4."),
        entityIntegerField("questItem5", "Quest", "item", "Required quest item ID 5."),
        entityIntegerField("questItem6", "Quest", "item", "Required quest item ID 6."),
        floatField("Health_mod", "Modifiers", "Health modifier multiplier."),
        floatField("Mana_mod", "Modifiers", "Mana modifier multiplier."),
        floatField("Mana_mod_extra", "Modifiers", "Extra mana modifier multiplier."),
        floatField("Armor_mod", "Modifiers", "Armor modifier multiplier."),
        floatField("ModLevel", "Modifiers", "Additional level modifier used by SkyFire."),
        integerField("RegenHealth", "Modifiers", "Whether the creature regenerates health."),
        integerField("mechanic_immune_mask", "Modifiers", "Mechanic immunity bitmask."),
        integerField("RacialLeader", "Modifiers", "Racial leader flag."),
        integerField("WDBVerified", "Meta", "WDB verification flag."),
    };

    return fields;
}

QVector<FieldDefinition> TableMetadata::creatureTemplateMovementFields()
{
    return fieldsFromGroups(creatureTemplateFields(), {QStringLiteral("Movement")});
}

QVector<FieldDefinition> TableMetadata::creatureTemplateResistanceFields()
{
    return fieldsFromGroups(creatureTemplateFields(), {QStringLiteral("Resistances")});
}

QVector<FieldDefinition> TableMetadata::creatureTemplateSpellFields()
{
    return fieldsFromGroups(creatureTemplateFields(), {QStringLiteral("Spells")});
}

QVector<FieldDefinition> TableMetadata::creatureTemplateQuestItemFields()
{
    return fieldsFromGroups(creatureTemplateFields(), {QStringLiteral("Quest")});
}

QVector<FieldDefinition> TableMetadata::creatureTemplateAddonFields()
{
    QVector<FieldDefinition> fields = {
        integerField("entry", "Addon", "Creature template entry.", true),
        integerField("path_id", "Addon", "Default waypoint path ID (`waypoint_data.id`) for all spawns."),
        entityIntegerField("mount", "Addon", "creature", "Default mounted creature template entry."),
        integerField("bytes1", "Addon", "Default unit bytes1 (stand state, vis flags, etc.)."),
        integerField("bytes2", "Addon", "Default unit bytes2 (sheath state, etc.)."),
        integerField("emote", "Addon", "Default emote ID."),
        stringField("auras", "Addon", "Default space-separated aura spell IDs."),
    };
    return fields;
}

QVector<FieldDefinition> TableMetadata::creatureModelInfoFields()
{
    QVector<FieldDefinition> fields = {
        integerField("modelid", "Model", "Display model ID.", true),
        floatField("bounding_radius", "Model", "Bounding radius for combat reach."),
        floatField("combat_reach", "Model", "Melee combat reach."),
        integerField("gender", "Model", "Model gender (0=male, 1=female, 2=none)."),
        integerField("modelid_other_gender", "Model", "Alternate gender model ID."),
    };
    return fields;
}

QVector<FieldDefinition> TableMetadata::creatureOnkillReputationFields()
{
    QVector<FieldDefinition> fields = {
        integerField("creature_id", "Reputation", "Creature template entry.", true),
        integerField("RewOnKillRepFaction1", "Reputation", "First faction rewarded on kill."),
        integerField("MaxStanding1", "Reputation", "Maximum standing for faction 1 reward."),
        integerField("IsTeamAward1", "Reputation", "Whether faction 1 reward is a team award."),
        integerField("RewOnKillRepValue1", "Reputation", "Reputation value for faction 1."),
        integerField("RewOnKillRepFaction2", "Reputation", "Second faction rewarded on kill."),
        integerField("MaxStanding2", "Reputation", "Maximum standing for faction 2 reward."),
        integerField("IsTeamAward2", "Reputation", "Whether faction 2 reward is a team award."),
        integerField("RewOnKillRepValue2", "Reputation", "Reputation value for faction 2."),
        integerField("TeamDependent", "Reputation", "Whether the reward depends on player team."),
    };
    return fields;
}

QVector<FieldDefinition> TableMetadata::creatureEquipTemplateFields()
{
    QVector<FieldDefinition> fields = {
        integerField("entry", "Equip", "Creature template entry.", true),
        integerField("id", "Equip", "Equipment template ID (0 = default).", true),
        entityIntegerField("itemEntry1", "Equip", "item", "Main-hand item entry."),
        entityIntegerField("itemEntry2", "Equip", "item", "Off-hand item entry."),
        entityIntegerField("itemEntry3", "Equip", "item", "Ranged item entry."),
    };
    return fields;
}

QVector<FieldDefinition> TableMetadata::creatureTextFields()
{
    QVector<FieldDefinition> fields = {
        integerField("entry", "Text", "Creature template entry.", true),
        integerField("groupid", "Text", "Text group ID.", true),
        integerField("id", "Text", "Line ID within the group.", true),
        stringField("text", "Text", "Text broadcast to nearby players."),
        integerField("type", "Text", "Chat type (say, yell, emote, etc.)."),
        integerField("language", "Text", "Language ID."),
        floatField("probability", "Text", "Chance this line is chosen."),
        integerField("emote", "Text", "Emote played with this line."),
        integerField("duration", "Text", "Duration before next line."),
        integerField("sound", "Text", "Sound ID played with this line."),
        stringField("comment", "Text", "Editor comment."),
    };
    return fields;
}

QVector<FieldDefinition> TableMetadata::creatureFormationFields()
{
    QVector<FieldDefinition> fields = {
        integerField("leaderGUID", "Formation", "Leader spawn GUID."),
        integerField("memberGUID", "Formation", "Member spawn GUID.", true),
        floatField("dist", "Formation", "Follow distance from leader."),
        floatField("angle", "Formation", "Follow angle offset."),
        integerField("groupAI", "Formation", "Formation AI flags."),
        integerField("point_1", "Formation", "Optional waypoint point 1."),
        integerField("point_2", "Formation", "Optional waypoint point 2."),
    };
    return fields;
}

QVector<FieldDefinition> TableMetadata::questTemplateFields()
{
    QVector<FieldDefinition> fields = {
        integerField("Id", "Identity", "Unique quest template ID.", true),
        integerField("Method", "Identity", "Quest method / availability flags."),
        integerField("Level", "Identity", "Suggested quest level."),
        integerField("MinLevel", "Identity", "Minimum level required to accept."),
        integerField("MaxLevel", "Identity", "Maximum level allowed to accept."),
        integerField("ZoneOrSort", "Identity", "Zone ID or sorting category."),
        integerField("Type", "Identity", "Quest type (group, daily, etc.)."),
        integerField("SuggestedPlayers", "Identity", "Suggested number of players."),
        integerField("LimitTime", "Identity", "Time limit in seconds (0 = none)."),
        stringField("Title", "Text", "Quest title shown in the log."),
        stringField("Objectives", "Text", "Quest objectives summary."),
        stringField("Details", "Text", "Quest description text."),
        stringField("EndText", "Text", "Quest end text."),
        stringField("CompletedText", "Text", "Quest completed summary text."),
        stringField("OfferRewardText", "Text", "Quest giver reward offer text."),
        stringField("RequestItemsText", "Text", "Quest giver request items text."),
        integerField("RequiredClasses", "Requirements", "Required class bitmask."),
        integerField("RequiredRaces", "Requirements", "Required race bitmask."),
        integerField("RequiredSkillId", "Requirements", "Required skill ID."),
        integerField("RequiredSkillPoints", "Requirements", "Required skill points."),
        integerField("RequiredMinRepFaction", "Requirements", "Minimum reputation faction ID."),
        integerField("RequiredMaxRepFaction", "Requirements", "Maximum reputation faction ID."),
        integerField("RequiredMinRepValue", "Requirements", "Minimum reputation value."),
        integerField("RequiredMaxRepValue", "Requirements", "Maximum reputation value."),
        entityIntegerField("PrevQuestId", "Chain", "quest", "Previous quest in chain."),
        entityIntegerField("NextQuestId", "Chain", "quest", "Next quest in chain."),
        integerField("ExclusiveGroup", "Chain", "Exclusive quest group ID."),
        integerField("NextQuestIdChain", "Chain", "Next quest ID in chain sequence."),
        integerField("Flags", "Flags", "Quest flags bitmask."),
        integerField("Flags2", "Flags", "Secondary quest flags bitmask."),
        integerField("SpecialFlags", "Flags", "Special quest flags."),
        integerField("MinimapTargetMark", "Flags", "Minimap target marker."),
        entityIntegerField("SourceItemId", "Source", "item", "Source item required to start quest."),
        entityIntegerField("SourceSpellId", "Source", "spell", "Source spell required to start quest."),
        integerField("RewardXPId", "Rewards", "Reward XP lookup ID."),
        integerField("RewardMoney", "Rewards", "Money reward in copper."),
        integerField("RewardMoneyMaxLevel", "Rewards", "Money reward at max level."),
        entityIntegerField("RewardSpell", "Rewards", "spell", "Spell rewarded on completion."),
        entityIntegerField("RewardSpellCast", "Rewards", "spell", "Spell cast on quest completion."),
        integerField("RewardHonor", "Rewards", "Honor reward."),
        integerField("RewardHonorMultiplier", "Rewards", "Honor reward multiplier."),
        integerField("RewardMailTemplateId", "Rewards", "Mail template sent as reward."),
        integerField("RewardMailDelay", "Rewards", "Delay before reward mail is sent."),
        integerField("RewardTitleId", "Rewards", "Title rewarded on completion."),
        integerField("RewardTalents", "Rewards", "Talent points rewarded."),
        integerField("RewardArenaPoints", "Rewards", "Arena points rewarded."),
        integerField("RewardSkillId", "Rewards", "Skill ID rewarded."),
        integerField("RewardSkillPoints", "Rewards", "Skill points rewarded."),
        integerField("RewardReputationMask", "Rewards", "Reputation reward mask."),
        integerField("QuestGiverPortrait", "Text", "Quest giver portrait ID."),
        integerField("QuestTurnInPortrait", "Text", "Quest turn-in portrait ID."),
        integerField("RewardPackageItemId", "Rewards", "Reward package item ID."),
        integerField("PointMapId", "POI", "Point of interest map ID."),
        floatField("PointX", "POI", "Point of interest X coordinate."),
        floatField("PointY", "POI", "Point of interest Y coordinate."),
        integerField("PointOption", "POI", "Point of interest option."),
        stringField("QuestGiverTextWindow", "Text", "Quest giver text window."),
        stringField("QuestGiverTargetName", "Text", "Quest giver target name."),
        stringField("QuestTurnTextWindow", "Text", "Quest turn-in text window."),
        stringField("QuestTurnTargetName", "Text", "Quest turn-in target name."),
        integerField("SoundAccept", "Emotes", "Sound played on quest accept."),
        integerField("SoundTurnIn", "Emotes", "Sound played on quest turn-in."),
        integerField("EmoteOnIncomplete", "Emotes", "Emote when quest is incomplete."),
        integerField("EmoteOnComplete", "Emotes", "Emote when quest is complete."),
        integerField("WDBVerified", "Meta", "WDB verification flag."),
    };

    for (int i = 1; i <= 4; ++i)
    {
        auto addInt = [&fields](const QString& name, const QString& group, const char* tooltip, const char* entityRef = nullptr)
        {
            FieldDefinition field;
            field.name = name;
            field.type = FieldType::Integer;
            field.group = group;
            field.tooltip = QString::fromUtf8(tooltip);
            if (entityRef)
                field.entityRef = QString::fromUtf8(entityRef);
            fields.append(field);
        };

        addInt(QStringLiteral("RewardItemId%1").arg(i), QStringLiteral("Rewards"), "Reward item ID.", "item");
        addInt(QStringLiteral("RewardItemCount%1").arg(i), QStringLiteral("Rewards"), "Reward item count.");
        addInt(QStringLiteral("RequiredSourceItemId%1").arg(i), QStringLiteral("Source"), "Required source item ID.", "item");
        addInt(QStringLiteral("RequiredSourceItemCount%1").arg(i), QStringLiteral("Source"), "Required source item count.");
        addInt(QStringLiteral("RewardCurrencyId%1").arg(i), QStringLiteral("Rewards"), "Reward currency ID.");
        addInt(QStringLiteral("RewardCurrencyCount%1").arg(i), QStringLiteral("Rewards"), "Reward currency count.");
    }

    for (int i = 1; i <= 6; ++i)
    {
        FieldDefinition choiceId;
        choiceId.name = QStringLiteral("RewardChoiceItemId%1").arg(i);
        choiceId.type = FieldType::Integer;
        choiceId.group = QStringLiteral("Rewards");
        choiceId.tooltip = QStringLiteral("Optional reward item ID.");
        choiceId.entityRef = QStringLiteral("item");
        fields.append(choiceId);

        FieldDefinition choiceCount;
        choiceCount.name = QStringLiteral("RewardChoiceItemCount%1").arg(i);
        choiceCount.type = FieldType::Integer;
        choiceCount.group = QStringLiteral("Rewards");
        choiceCount.tooltip = QStringLiteral("Optional reward item count.");
        fields.append(choiceCount);
    }

    for (int i = 1; i <= 5; ++i)
    {
        auto addInt = [&fields](const QString& name, const char* tooltip)
        {
            FieldDefinition field;
            field.name = name;
            field.type = FieldType::Integer;
            field.group = QStringLiteral("Reputation");
            field.tooltip = QString::fromUtf8(tooltip);
            fields.append(field);
        };

        addInt(QStringLiteral("RewardFactionId%1").arg(i), "Reward reputation faction ID.");
        addInt(QStringLiteral("RewardFactionValueId%1").arg(i), "Reward reputation value ID.");
        addInt(QStringLiteral("RewardFactionValueIdOverride%1").arg(i), "Reward reputation value override.");
    }

    for (int i = 1; i <= 4; ++i)
    {
        auto addInt = [&fields](const QString& name, const char* tooltip)
        {
            FieldDefinition field;
            field.name = name;
            field.type = FieldType::Integer;
            field.group = QStringLiteral("Emotes");
            field.tooltip = QString::fromUtf8(tooltip);
            fields.append(field);
        };

        addInt(QStringLiteral("DetailsEmote%1").arg(i), "Details emote.");
        addInt(QStringLiteral("DetailsEmoteDelay%1").arg(i), "Details emote delay.");
        addInt(QStringLiteral("OfferRewardEmote%1").arg(i), "Offer reward emote.");
        addInt(QStringLiteral("OfferRewardEmoteDelay%1").arg(i), "Offer reward emote delay.");
    }

    WikiFieldHints::applyToFields(QStringLiteral("quest_template"), fields);
    return fields;
}

namespace
{
QVector<FieldDefinition> questTemplateFieldsByName(
    const QStringList& exactNames,
    const QStringList& namePrefixes = {})
{
    const QVector<FieldDefinition> allFields = TableMetadata::questTemplateFields();
    QVector<FieldDefinition> filtered;
    filtered.reserve(exactNames.size() + namePrefixes.size() * 4);

    for (const FieldDefinition& field : allFields)
    {
        if (exactNames.contains(field.name))
            filtered.append(field);
        else
        {
            for (const QString& prefix : namePrefixes)
            {
                if (field.name.startsWith(prefix))
                {
                    filtered.append(field);
                    break;
                }
            }
        }
    }

    return filtered;
}
} // namespace

QVector<FieldDefinition> TableMetadata::questTemplateOfferRewardFields()
{
    return questTemplateFieldsByName(
        {
            QStringLiteral("OfferRewardText"),
            QStringLiteral("QuestTurnTextWindow"),
            QStringLiteral("QuestTurnTargetName"),
            QStringLiteral("CompletedText"),
            QStringLiteral("EndText"),
            QStringLiteral("QuestTurnInPortrait"),
            QStringLiteral("SoundTurnIn"),
            QStringLiteral("EmoteOnComplete"),
            QStringLiteral("EmoteOnIncomplete"),
        },
        {
            QStringLiteral("OfferRewardEmote"),
            QStringLiteral("OfferRewardEmoteDelay"),
        });
}

QVector<FieldDefinition> TableMetadata::questTemplateRequestItemsFields()
{
    return questTemplateFieldsByName(
        {
            QStringLiteral("RequestItemsText"),
            QStringLiteral("SourceItemId"),
            QStringLiteral("SourceSpellId"),
        },
        {
            QStringLiteral("RequiredSourceItemId"),
            QStringLiteral("RequiredSourceItemCount"),
        });
}

QVector<FieldDefinition> TableMetadata::localesQuestFields()
{
    QVector<FieldDefinition> fields = {
        integerField("Id", "Identity", "Quest template ID.", true),
    };

    const QStringList localizedBases = {
        QStringLiteral("Title"),
        QStringLiteral("Details"),
        QStringLiteral("Objectives"),
        QStringLiteral("OfferRewardText"),
        QStringLiteral("RequestItemsText"),
        QStringLiteral("EndText"),
        QStringLiteral("CompletedText"),
        QStringLiteral("QuestGiverTextWindow"),
        QStringLiteral("QuestGiverTargetName"),
        QStringLiteral("QuestTurnTextWindow"),
        QStringLiteral("QuestTurnTargetName"),
    };

    for (const QString& base : localizedBases)
    {
        for (int locale = 1; locale <= 11; ++locale)
        {
            FieldDefinition field;
            field.name = QStringLiteral("%1_loc%2").arg(base).arg(locale);
            field.type = FieldType::String;
            field.group = base;
            field.tooltip = QStringLiteral("Localized quest text.");
            fields.append(field);
        }
    }

    return fields;
}

QVector<FieldDefinition> TableMetadata::questCreatureRelationFields()
{
    return {
        entityIntegerField("id", "Creature", "creature", "Creature template entry that offers or completes the quest."),
        displayStringField("id_name", "Creature", "Resolved creature name (display only)."),
    };
}

QVector<FieldDefinition> TableMetadata::questGameObjectRelationFields()
{
    return {
        entityIntegerField("id", "Gameobject", "gameobject", "Gameobject template entry that offers or completes the quest."),
        displayStringField("id_name", "Gameobject", "Resolved gameobject name (display only)."),
    };
}

QVector<FieldDefinition> TableMetadata::itemTemplateFields()
{
    QVector<FieldDefinition> fields = {
        integerField("entry", "Identity", "Unique item entry ID.", true),
        stringField("name", "Identity", "Item name displayed in-game."),
        integerField("displayid", "Identity", "Item display ID (model/icon)."),
        optionIntegerField("class", "Identity", "item_class", "Item class (weapon, armor, consumable, etc.)."),
        integerField("subclass", "Identity", "Item subclass within the class."),
        integerField("SoundOverrideSubclass", "Identity", "Sound override subclass."),
        optionIntegerField("Quality", "Identity", "item_quality", "Item quality (poor through artifact)."),
        optionIntegerField("bonding", "Identity", "item_bonding", "Binding type (BoE, BoP, etc.)."),
        stringField("description", "Identity", "Item description tooltip text."),
        integerField("Flags", "Flags", "Primary item flags bitmask."),
        integerField("FlagsExtra", "Flags", "Extra item flags (Flags2 in client data)."),
        integerField("Flags3", "Flags", "Additional item flags."),
        integerField("Unk430_1", "Flags", "MoP 5.4 unknown flag field 1."),
        integerField("Unk430_2", "Flags", "MoP 5.4 unknown flag field 2."),
        integerField("flagsCustom", "Flags", "Custom item flags used by the core."),
        integerField("BuyCount", "Economy", "Vendor stack size when purchased."),
        integerField("BuyPrice", "Economy", "Vendor buy price in copper."),
        integerField("SellPrice", "Economy", "Vendor sell price in copper."),
        integerField("InventoryType", "Requirements", "Equipment slot / bag type."),
        integerField("AllowableClass", "Requirements", "Allowed class bitmask."),
        integerField("AllowableRace", "Requirements", "Allowed race bitmask."),
        integerField("ItemLevel", "Requirements", "Base item level."),
        integerField("RequiredLevel", "Requirements", "Minimum level to use."),
        integerField("RequiredSkill", "Requirements", "Required skill ID."),
        integerField("RequiredSkillRank", "Requirements", "Required skill rank."),
        integerField("requiredspell", "Requirements", "Required known spell ID."),
        integerField("requiredhonorrank", "Requirements", "Required PvP honor rank."),
        integerField("RequiredCityRank", "Requirements", "Required city rank."),
        integerField("RequiredReputationFaction", "Requirements", "Required reputation faction."),
        integerField("RequiredReputationRank", "Requirements", "Required reputation rank."),
        integerField("maxcount", "Requirements", "Maximum count a player can hold (0 = unlimited)."),
        integerField("stackable", "Requirements", "Maximum stack size."),
        integerField("ContainerSlots", "Requirements", "Bag slot count if the item is a container."),
        integerField("ScalingStatDistribution", "Combat", "Scaling stat distribution ID."),
        integerField("DamageType", "Combat", "Damage school for weapons."),
        integerField("delay", "Combat", "Weapon swing delay in milliseconds."),
        integerField("RangedModRange", "Combat", "Ranged weapon mod range."),
        integerField("PageText", "Misc", "Page text ID for readable items."),
        integerField("LanguageID", "Misc", "Language ID for readable items."),
        integerField("PageMaterial", "Misc", "Page material for readable items."),
        entityIntegerField("startquest", "Misc", "quest", "Quest started when the item is used."),
        integerField("lockid", "Misc", "Lock picking skill requirement ID."),
        integerField("Material", "Misc", "Item material type."),
        integerField("sheath", "Misc", "Weapon sheath location."),
        integerField("RandomProperty", "Misc", "Random enchantment property ID."),
        integerField("RandomSuffix", "Misc", "Random suffix ID."),
        integerField("itemset", "Misc", "Item set ID."),
        integerField("MaxDurability", "Misc", "Maximum durability."),
        integerField("area", "Misc", "Area restriction ID."),
        integerField("Map", "Misc", "Map restriction ID."),
        integerField("BagFamily", "Misc", "Bag family bitmask (ammo, herbs, etc.)."),
        integerField("TotemCategory", "Misc", "Totem category for shaman items."),
        integerField("socketColor_1", "Sockets", "Socket 1 color."),
        integerField("socketContent_1", "Sockets", "Socket 1 content enchant ID."),
        integerField("socketColor_2", "Sockets", "Socket 2 color."),
        integerField("socketContent_2", "Sockets", "Socket 2 content enchant ID."),
        integerField("socketColor_3", "Sockets", "Socket 3 color."),
        integerField("socketContent_3", "Sockets", "Socket 3 content enchant ID."),
        integerField("socketBonus", "Sockets", "Socket bonus enchant ID."),
        integerField("GemProperties", "Sockets", "Gem properties ID."),
        integerField("ArmorDamageModifier", "Misc", "Armor damage modifier."),
        integerField("duration", "Misc", "Item duration in seconds (0 = permanent)."),
        integerField("ItemLimitCategory", "Misc", "Item limit category ID."),
        integerField("HolidayId", "Misc", "Holiday restriction ID."),
        integerField("StatScalingFactor", "Misc", "Stat scaling factor."),
        integerField("CurrencySubstitutionId", "Misc", "Currency substitution ID."),
        integerField("CurrencySubstitutionCount", "Misc", "Currency substitution count."),
        integerField("WDBVerified", "Meta", "WDB verification flag."),
    };

    for (int i = 1; i <= 10; ++i)
    {
        auto addInt = [&fields](const QString& name, const char* tooltip)
        {
            FieldDefinition field;
            field.name = name;
            field.type = FieldType::Integer;
            field.group = QStringLiteral("Stats");
            field.tooltip = QString::fromUtf8(tooltip);
            fields.append(field);
        };

        addInt(QStringLiteral("stat_type%1").arg(i), "Item stat type for stat slot.");
        addInt(QStringLiteral("stat_value%1").arg(i), "Item stat value for stat slot.");
        addInt(QStringLiteral("stat_unk1_%1").arg(i), "Unknown stat field 1.");
        addInt(QStringLiteral("stat_unk2_%1").arg(i), "Unknown stat field 2.");
    }

    for (int i = 1; i <= 5; ++i)
    {
        auto addInt = [&fields](const QString& name, const char* tooltip)
        {
            FieldDefinition field;
            field.name = name;
            field.type = FieldType::Integer;
            field.group = QStringLiteral("Spells");
            field.tooltip = QString::fromUtf8(tooltip);
            fields.append(field);
        };

        addInt(QStringLiteral("spellid_%1").arg(i), "Spell ID on the item.");
        addInt(QStringLiteral("spelltrigger_%1").arg(i), "Spell trigger type (on use, equip, etc.).");
        addInt(QStringLiteral("spellcharges_%1").arg(i), "Spell charges (-1 = infinite).");
        addInt(QStringLiteral("spellcooldown_%1").arg(i), "Spell cooldown in milliseconds.");
        addInt(QStringLiteral("spellcategory_%1").arg(i), "Spell category for shared cooldown.");
        addInt(QStringLiteral("spellcategorycooldown_%1").arg(i), "Spell category cooldown in milliseconds.");
    }

    WikiFieldHints::applyToFields(QStringLiteral("item_template"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::itemEnchantmentTemplateFields()
{
    return {
        integerField("ench", "Enchantment", "SpellItemEnchantment.dbc ID for this random enchant row.", true),
        floatField("chance", "Enchantment", "Relative chance this enchant is selected for the template entry."),
    };
}

QVector<FieldDefinition> TableMetadata::gameObjectTemplateFields()
{
    QVector<FieldDefinition> fields = {
        integerField("entry", "Identity", "Unique gameobject template ID.", true),
        stringField("name", "Identity", "Gameobject name displayed in-game."),
        integerField("type", "Identity", "Gameobject type (door, chest, button, etc.)."),
        integerField("displayId", "Identity", "Display ID for the model."),
        stringField("IconName", "Identity", "Minimap icon name."),
        stringField("castBarCaption", "Identity", "Cast bar caption text."),
        stringField("unk1", "Identity", "Unknown string field."),
        integerField("faction", "Flags", "Faction template ID."),
        flagIntegerField("flags", "Flags", "gameobject_flags", "Gameobject flags bitmask."),
        floatField("size", "Flags", "Model scale/size multiplier."),
        integerField("questItem1", "Quest", "Required quest item ID 1."),
        integerField("questItem2", "Quest", "Required quest item ID 2."),
        integerField("questItem3", "Quest", "Required quest item ID 3."),
        integerField("questItem4", "Quest", "Required quest item ID 4."),
        integerField("questItem5", "Quest", "Required quest item ID 5."),
        integerField("questItem6", "Quest", "Required quest item ID 6."),
        optionStringField("AIName", "Scripts", "gameobject_ainame", "Core AI script name (SmartGameObjectAI, etc.)."),
        stringField("ScriptName", "Scripts", "C++ script name bound in core."),
        integerField("unkInt32", "Scripts", "Unknown integer field."),
        integerField("WDBVerified", "Meta", "WDB verification flag."),
    };

    for (int i = 0; i <= 31; ++i)
    {
        FieldDefinition field;
        field.name = QStringLiteral("data%1").arg(i);
        field.type = FieldType::Integer;
        field.group = QStringLiteral("Raw Data");
        field.tooltip = QStringLiteral("Type-specific raw data field %1 (meaning depends on gameobject type).").arg(i);
        fields.append(field);
    }

    WikiFieldHints::applyToFields(QStringLiteral("gameobject_template"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::gameObjectTemplateQuestItemFields()
{
    return fieldsFromGroups(gameObjectTemplateFields(), {QStringLiteral("Quest")});
}

QVector<FieldDefinition> TableMetadata::smartScriptFields()
{
    QVector<FieldDefinition> fields = {
        integerField("entryorguid", "Identity", "Creature entry or spawn GUID.", true),
        integerField("source_type", "Identity", "SmartAI source type (0=creature, 1=gameobject, ...).", true),
        integerField("id", "Identity", "Script line ID within the entity.", true),
        integerField("link", "Script", "Linked script line ID."),
        optionIntegerField("event_type", "Script", "smart_event", "SmartAI event type."),
        integerField("event_phase_mask", "Script", "Phase mask for this event."),
        integerField("event_chance", "Script", "Chance for event to trigger (0-100)."),
        integerField("event_flags", "Script", "Event flags bitmask."),
        integerField("event_param1", "Event", "Event parameter 1."),
        integerField("event_param2", "Event", "Event parameter 2."),
        integerField("event_param3", "Event", "Event parameter 3."),
        integerField("event_param4", "Event", "Event parameter 4."),
        integerField("event_param5", "Event", "Event parameter 5."),
        optionIntegerField("action_type", "Script", "smart_action", "SmartAI action type."),
        integerField("action_param1", "Script", "Action parameter 1."),
        integerField("action_param2", "Script", "Action parameter 2."),
        integerField("action_param3", "Script", "Action parameter 3."),
        integerField("action_param4", "Script", "Action parameter 4."),
        integerField("action_param5", "Script", "Action parameter 5."),
        integerField("action_param6", "Script", "Action parameter 6."),
        optionIntegerField("target_type", "Script", "smart_target", "SmartAI target type."),
        integerField("target_param1", "Script", "Target parameter 1."),
        integerField("target_param2", "Script", "Target parameter 2."),
        integerField("target_param3", "Script", "Target parameter 3."),
        floatField("target_x", "Target Position", "Target X coordinate."),
        floatField("target_y", "Target Position", "Target Y coordinate."),
        floatField("target_z", "Target Position", "Target Z coordinate."),
        floatField("target_o", "Target Position", "Target orientation."),
        stringField("comment", "Script", "Human-readable SmartAI comment."),
    };
    WikiFieldHints::applyToFields(QStringLiteral("smart_scripts"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::lootTemplateFields()
{
    QVector<FieldDefinition> fields = {
        integerField("item", "Loot", "Item entry or negative reference loot template ID.", true),
        stringField("item_name", "Loot", "Resolved item name (display only)."),
        floatField("ChanceOrQuestChance", "Loot", "Drop chance (%) or negative quest-required chance."),
        integerField("lootmode", "Loot", "Loot mode bitmask for which loot generation passes include this row."),
        integerField("groupid", "Loot", "Loot group ID. Only one item per group is selected."),
        integerField("mincountOrRef", "Loot", "Minimum item count, or negative reference template ID."),
        integerField("maxcount", "Loot", "Maximum item count when this row is selected."),
    };
    WikiFieldHints::applyToFields(QStringLiteral("creature_loot_template"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::npcVendorFields()
{
    QVector<FieldDefinition> fields = {
        integerField("entry", "Vendor", "Creature template entry for this vendor.", true),
        integerField("slot", "Vendor", "Vendor slot index (display order)."),
        entityIntegerField("item", "Vendor", "item", "Item entry sold by this vendor."),
        displayStringField("item_name", "Vendor", "Resolved item name (display only)."),
        integerField("maxcount", "Vendor", "Maximum stack sold (0 = unlimited)."),
        integerField("incrtime", "Vendor", "Seconds until item restocks."),
        integerField("ExtendedCost", "Vendor", "Extended cost entry for honor/badge currencies."),
        integerField("type", "Vendor", "Vendor type (1 = item vendor).", true),
    };
    WikiFieldHints::applyToFields(QStringLiteral("npc_vendor"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::npcTrainerFields()
{
    QVector<FieldDefinition> fields = {
        integerField("entry", "Trainer", "Creature template entry for this trainer.", true),
        entityIntegerField(
            "spell",
            "Trainer",
            "spell",
            "Spell taught by this trainer."),
        displayStringField("spell_name", "Trainer", "Resolved spell name (display only)."),
        integerField("spellcost", "Trainer", "Copper cost to learn the spell."),
        integerField("reqskill", "Trainer", "Required skill ID (0 = none)."),
        integerField("reqskillvalue", "Trainer", "Required skill rank."),
        integerField("reqlevel", "Trainer", "Required player level."),
    };
    WikiFieldHints::applyToFields(QStringLiteral("npc_trainer"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::gossipMenuFields()
{
    QVector<FieldDefinition> fields = {
        integerField("MenuID", "Gossip", "Gossip menu ID.", true),
        integerField("TextID", "Gossip", "npc_text ID for this menu line.", true),
        displayStringField("text_preview", "Gossip", "Preview of npc_text (display only)."),
        integerField("VerifiedBuild", "Gossip", "Client build verification flag."),
    };
    WikiFieldHints::applyToFields(QStringLiteral("gossip_menu"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::gossipMenuOptionFields()
{
    QVector<FieldDefinition> fields = {
        integerField("MenuID", "Gossip", "Gossip menu ID.", true),
        integerField("OptionID", "Gossip", "Option index within the menu.", true),
        integerField("OptionIcon", "Gossip", "Gossip option icon type."),
        stringField("OptionText", "Gossip", "Player-visible option text."),
        integerField("OptionBroadcastTextID", "Gossip", "broadcast_text ID for OptionText."),
        integerField("OptionType", "Gossip", "Gossip option action type."),
        integerField("OptionNpcflag", "Gossip", "NPC flags applied when this option is shown."),
        integerField("ActionMenuID", "Gossip", "Sub-menu opened when this option is chosen."),
        integerField("ActionPoiID", "Gossip", "Point of interest ID for taxi/bank/etc."),
        integerField("BoxCoded", "Gossip", "Whether the confirmation box expects typed input."),
        integerField("BoxMoney", "Gossip", "Copper cost shown in the confirmation box."),
        stringField("BoxText", "Gossip", "Confirmation box body text."),
        integerField("BoxBroadcastTextID", "Gossip", "broadcast_text ID for BoxText."),
        integerField("VerifiedBuild", "Gossip", "Client build verification flag."),
    };
    WikiFieldHints::applyToFields(QStringLiteral("gossip_menu_option"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::creatureSpawnFields()
{
    QVector<FieldDefinition> fields = {
        integerField("guid", "Spawn", "Creature spawn GUID (primary key).", true),
        integerField("id", "Spawn", "Creature template entry."),
        integerField("map", "Spawn", "Map ID."),
        integerField("spawnMask", "Spawn", "Spawn mask (1 = normal, 2 = heroic, etc.)."),
        integerField("phaseId", "Spawn", "Phase ID."),
        integerField("phaseGroup", "Spawn", "Phase group ID."),
        integerField("modelid", "Spawn", "Override display ID (0 = template default)."),
        integerField("equipment_id", "Spawn", "Equipment template ID."),
        floatField("position_x", "Spawn", "World X coordinate."),
        floatField("position_y", "Spawn", "World Y coordinate."),
        floatField("position_z", "Spawn", "World Z coordinate."),
        floatField("orientation", "Spawn", "Facing orientation in radians."),
        integerField("spawntimesecs", "Spawn", "Respawn time in seconds."),
        floatField("spawndist", "Spawn", "Random movement radius."),
        integerField("currentwaypoint", "Spawn", "Current waypoint path index."),
        integerField("curhealth", "Spawn", "Current health at spawn."),
        integerField("curmana", "Spawn", "Current mana at spawn."),
        integerField("MovementType", "Spawn", "Waypoint/random movement type."),
        integerField("npcflag", "Spawn", "Per-spawn NPC flag override."),
        integerField("unit_flags", "Spawn", "Per-spawn unit flag override."),
        integerField("dynamicflags", "Spawn", "Per-spawn dynamic flag override."),
    };
    WikiFieldHints::applyToFields(QStringLiteral("creature"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::gameObjectSpawnFields()
{
    QVector<FieldDefinition> fields = {
        integerField("guid", "Spawn", "Gameobject spawn GUID (primary key).", true),
        integerField("id", "Spawn", "Gameobject template entry."),
        integerField("map", "Spawn", "Map ID."),
        integerField("spawnMask", "Spawn", "Spawn mask (1 = normal, 2 = heroic, etc.)."),
        integerField("phaseId", "Spawn", "Phase ID."),
        integerField("phaseGroup", "Spawn", "Phase group ID."),
        floatField("position_x", "Spawn", "World X coordinate."),
        floatField("position_y", "Spawn", "World Y coordinate."),
        floatField("position_z", "Spawn", "World Z coordinate."),
        floatField("orientation", "Spawn", "Facing orientation in radians."),
        floatField("rotation0", "Spawn", "Quaternion rotation component 0."),
        floatField("rotation1", "Spawn", "Quaternion rotation component 1."),
        floatField("rotation2", "Spawn", "Quaternion rotation component 2."),
        floatField("rotation3", "Spawn", "Quaternion rotation component 3."),
        integerField("spawntimesecs", "Spawn", "Respawn time in seconds."),
        integerField("animprogress", "Spawn", "Animation progress at spawn."),
        integerField("state", "Spawn", "Gameobject state (0 = ready, 1 = active, etc.)."),
    };
    WikiFieldHints::applyToFields(QStringLiteral("gameobject"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::creatureAddonFields()
{
    QVector<FieldDefinition> fields = {
        integerField("guid", "Addon", "Creature spawn GUID (matches creature.guid).", true),
        integerField("path_id", "Addon", "Waypoint path ID (`waypoint_data.id`) for MovementType 2."),
        entityIntegerField("mount", "Addon", "creature", "Mounted creature template entry."),
        integerField("bytes1", "Addon", "Unit bytes1 (stand state, vis flags, etc.)."),
        integerField("bytes2", "Addon", "Unit bytes2 (sheath state, etc.)."),
        integerField("emote", "Addon", "Emote ID played at spawn."),
        stringField("auras", "Addon", "Space-separated aura spell IDs."),
    };
    WikiFieldHints::applyToFields(QStringLiteral("creature_addon"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::waypointDataFields()
{
    return {
        integerField("id", "Path", "Waypoint path ID referenced by creature_addon.path_id / creature_template_addon.path_id.", true),
        integerField("point", "Path", "Point index within the path (ordered).", true),
        floatField("position_x", "Position", "World X coordinate."),
        floatField("position_y", "Position", "World Y coordinate."),
        floatField("position_z", "Position", "World Z coordinate."),
        floatField("orientation", "Position", "Facing orientation (radians). 0 often means keep previous facing."),
        integerField("delay", "Behavior", "Wait time at this point in milliseconds."),
        integerField("move_flag", "Behavior", "0 = walk, 1 = run."),
        integerField("action", "Scripts", "Optional waypoint_scripts.id to run at this point (0 = none)."),
        integerField("action_chance", "Scripts", "Chance (0-100) to run the waypoint script action."),
        integerField("wpguid", "Misc", "Optional helper GUID used by some tools (usually 0)."),
    };
}

QVector<FieldDefinition> TableMetadata::smartAiWaypointFields()
{
    return {
        integerField("entry", "Path", "SmartAI waypoint path ID used by SMART_ACTION_WP_START (action_param1).", true),
        integerField("pointid", "Path", "Point index within the SmartAI path.", true),
        floatField("position_x", "Position", "World X coordinate."),
        floatField("position_y", "Position", "World Y coordinate."),
        floatField("position_z", "Position", "World Z coordinate."),
        stringField("point_comment", "Misc", "Optional comment for this point."),
    };
}

QVector<FieldDefinition> TableMetadata::waypointScriptFields()
{
    return {
        integerField("id", "Script", "Script group ID referenced by waypoint_data.action.", true),
        integerField("delay", "Script", "Delay in milliseconds before this command runs."),
        integerField("command", "Script", "Script command type (see ScriptInfo / waypoint script docs)."),
        integerField("datalong", "Script", "Command datalong parameter."),
        integerField("datalong2", "Script", "Command datalong2 parameter."),
        integerField("dataint", "Script", "Command dataint parameter."),
        floatField("x", "Position", "Optional X coordinate for the command."),
        floatField("y", "Position", "Optional Y coordinate for the command."),
        floatField("z", "Position", "Optional Z coordinate for the command."),
        floatField("o", "Position", "Optional orientation for the command."),
        integerField("guid", "Identity", "Unique row GUID (primary key). Use an unused value when adding rows.", true),
    };
}

QVector<FieldDefinition> TableMetadata::conditionFields()
{
    QVector<FieldDefinition> fields = {
        integerField("SourceTypeOrReferenceId", "Source", "Condition source type (see ConditionMgr.h).", true),
        integerField("SourceGroup", "Source", "Source group ID.", true),
        integerField("SourceEntry", "Source", "Source entry ID.", true),
        integerField("SourceId", "Source", "Source ID.", true),
        integerField("ElseGroup", "Source", "Else group for branching conditions.", true),
        optionIntegerField("ConditionTypeOrReference", "Condition", "condition_type", "Condition type (ConditionMgr.h) or negative reference ID."),
        integerField("ConditionTarget", "Condition", "Condition target index (0-2)."),
        integerField("ConditionValue1", "Condition", "Condition value 1.", true),
        integerField("ConditionValue2", "Condition", "Condition value 2.", true),
        integerField("ConditionValue3", "Condition", "Condition value 3.", true),
        integerField("NegativeCondition", "Condition", "Whether this condition is negated."),
        integerField("ErrorType", "Condition", "Error type shown when condition fails."),
        integerField("ErrorTextId", "Condition", "Error broadcast text ID."),
        stringField("ScriptName", "Condition", "Optional C++ script name."),
        stringField("Comment", "Condition", "Human-readable comment."),
    };
    WikiFieldHints::applyToFields(QStringLiteral("conditions"), fields);
    return fields;
}

QVector<FieldDefinition> TableMetadata::skyfireStringFields()
{
    QVector<FieldDefinition> fields = {
        integerField("entry", "Identity", "Unique string entry ID.", true),
        stringField("content_default", "Content", "Default locale string text."),
    };

    for (int locale = 1; locale <= 11; ++locale)
    {
        FieldDefinition field;
        field.name = QStringLiteral("content_loc%1").arg(locale);
        field.type = FieldType::String;
        field.group = QStringLiteral("Locales");
        field.tooltip = QStringLiteral("Localized string text.");
        fields.append(field);
    }

    return fields;
}

QVector<FieldDefinition> TableMetadata::npcTextFields()
{
    QVector<FieldDefinition> fields = {
        integerField("ID", "Identity", "Unique npc_text ID.", true),
    };

    for (int block = 0; block < 8; ++block)
    {
        const QString group = QStringLiteral("Text %1").arg(block);

        FieldDefinition textPrimary;
        textPrimary.name = QStringLiteral("text%1_0").arg(block);
        textPrimary.type = FieldType::String;
        textPrimary.group = group;
        textPrimary.tooltip = QStringLiteral("Primary gossip text line.");
        fields.append(textPrimary);

        FieldDefinition textSecondary;
        textSecondary.name = QStringLiteral("text%1_1").arg(block);
        textSecondary.type = FieldType::String;
        textSecondary.group = group;
        textSecondary.tooltip = QStringLiteral("Secondary gossip text line.");
        fields.append(textSecondary);

        FieldDefinition language;
        language.name = QStringLiteral("lang%1").arg(block);
        language.type = FieldType::Integer;
        language.group = group;
        language.tooltip = QStringLiteral("Language ID for this text block.");
        fields.append(language);

        FieldDefinition probability;
        probability.name = QStringLiteral("prob%1").arg(block);
        probability.type = FieldType::Float;
        probability.group = group;
        probability.tooltip = QStringLiteral("Random selection weight for this text block.");
        fields.append(probability);

        for (int emote = 0; emote < 6; ++emote)
        {
            FieldDefinition emoteField;
            emoteField.name = QStringLiteral("em%1_%2").arg(block).arg(emote);
            emoteField.type = FieldType::Integer;
            emoteField.group = group;
            emoteField.tooltip = QStringLiteral("Emote played with this text line.");
            fields.append(emoteField);
        }
    }

    fields.append(integerField("WDBVerified", "Identity", "Client build verification flag."));
    return fields;
}

QVector<FieldDefinition> TableMetadata::pageTextFields()
{
    return {
        integerField("entry", "Identity", "Unique page_text entry ID.", true),
        stringField("text", "Content", "Book/sign page body text."),
        entityIntegerField("next_page", "Navigation", "page_text", "Next page entry (0 = end of book)."),
        integerField("WDBVerified", "Identity", "Client build verification flag."),
    };
}

QVector<FieldDefinition> TableMetadata::spellDbcFields()
{
    QVector<FieldDefinition> fields = {
        integerField("Id", "Identity", "Spell ID (must match client Spell.dbc).", true),
        stringField("Comment", "Identity", "Developer comment describing this override row."),
    };

    const char* attributeFields[] = {
        "Attributes",
        "AttributesEx",
        "AttributesEx2",
        "AttributesEx3",
        "AttributesEx4",
        "AttributesEx5",
        "AttributesEx6",
        "AttributesEx7",
        "AttributesEx8",
        "AttributesEx9",
        "AttributesEx10",
    };

    for (const char* name : attributeFields)
    {
        FieldDefinition field = integerField(name, "Attributes", "Spell attribute flags (SpellAttr*.dbc).");
        fields.append(field);
    }

    fields.append(integerField("CastingTimeIndex", "Casting", "Casting time index (SpellCastTimes.dbc)."));
    fields.append(integerField("DurationIndex", "Casting", "Duration index (SpellDuration.dbc)."));
    fields.append(integerField("RangeIndex", "Casting", "Range index (SpellRange.dbc)."));
    fields.append(integerField("SchoolMask", "Casting", "Spell school bitmask."));
    fields.append(integerField("SpellAuraOptionsId", "References", "SpellAuraOptions.dbc row ID."));
    fields.append(integerField("SpellCastingRequirementsId", "References", "SpellCastingRequirements.dbc row ID."));
    fields.append(integerField("SpellCategoriesId", "References", "SpellCategories.dbc row ID."));
    fields.append(integerField("SpellClassOptionsId", "References", "SpellClassOptions.dbc row ID."));
    fields.append(integerField("SpellEquippedItemsId", "References", "SpellEquippedItems.dbc row ID."));
    fields.append(integerField("SpellLevelsId", "References", "SpellLevels.dbc row ID."));
    fields.append(integerField("SpellTargetRestrictionsId", "References", "SpellTargetRestrictions.dbc row ID."));
    fields.append(integerField("SpellInterruptsId", "References", "SpellInterrupts.dbc row ID."));

    return fields;
}
