#include "FlagDefinitions.h"

namespace
{
QVector<FlagBit> makeBits(std::initializer_list<FlagBit> bits)
{
    return QVector<FlagBit>(bits);
}

#define FLAG(name, value, desc) FlagBit{QStringLiteral(name), static_cast<quint32>(value), QStringLiteral(desc)}
} // namespace

QVector<FlagBit> FlagDefinitions::bitsForGroup(const QString& group)
{
    if (group == QStringLiteral("npcflag"))
    {
        return makeBits({
            FLAG("GOSSIP", 0x00000001, "Has gossip interaction"),
            FLAG("QUESTGIVER", 0x00000002, "Can give quests"),
            FLAG("TRAINER", 0x00000010, "Trainer NPC"),
            FLAG("TRAINER_CLASS", 0x00000020, "Class trainer"),
            FLAG("TRAINER_PROFESSION", 0x00000040, "Profession trainer"),
            FLAG("VENDOR", 0x00000080, "Vendor"),
            FLAG("VENDOR_AMMO", 0x00000100, "Ammo vendor"),
            FLAG("VENDOR_FOOD", 0x00000200, "Food vendor"),
            FLAG("VENDOR_POISON", 0x00000400, "Poison vendor"),
            FLAG("VENDOR_REAGENT", 0x00000800, "Reagent vendor"),
            FLAG("REPAIR", 0x00001000, "Can repair items"),
            FLAG("FLIGHTMASTER", 0x00002000, "Flight master"),
            FLAG("SPIRITHEALER", 0x00004000, "Spirit healer"),
            FLAG("SPIRITGUIDE", 0x00008000, "Spirit guide"),
            FLAG("INNKEEPER", 0x00010000, "Innkeeper"),
            FLAG("BANKER", 0x00020000, "Banker"),
            FLAG("PETITIONER", 0x00040000, "Guild/arena petitioner"),
            FLAG("TABARDDESIGNER", 0x00080000, "Tabard designer"),
            FLAG("BATTLEMASTER", 0x00100000, "Battlemaster"),
            FLAG("AUCTIONEER", 0x00200000, "Auctioneer"),
            FLAG("STABLEMASTER", 0x00400000, "Stable master"),
            FLAG("GUILD_BANKER", 0x00800000, "Guild banker"),
            FLAG("SPELLCLICK", 0x01000000, "Spell click interaction"),
            FLAG("PLAYER_VEHICLE", 0x02000000, "Player vehicle"),
            FLAG("REFORGER", 0x08000000, "Reforger"),
            FLAG("TRANSMOGRIFIER", 0x10000000, "Transmogrifier"),
            FLAG("VAULTKEEPER", 0x20000000, "Void storage keeper"),
            FLAG("WILDPET_CAPTURABLE", 0x40000000, "Wild pet capturable"),
            FLAG("BMAH", 0x80000000, "Black Market Auction House"),
        });
    }

    if (group == QStringLiteral("unit_flags"))
    {
        return makeBits({
            FLAG("SERVER_CONTROLLED", 0x00000001, "Server controlled movement"),
            FLAG("NON_ATTACKABLE", 0x00000002, "Not attackable"),
            FLAG("DISABLE_MOVE", 0x00000004, "Movement disabled"),
            FLAG("PVP_ATTACKABLE", 0x00000008, "PvP attackable"),
            FLAG("RENAME", 0x00000010, "Rename allowed"),
            FLAG("PREPARATION", 0x00000020, "Preparation phase"),
            FLAG("NOT_ATTACKABLE_1", 0x00000080, "Non-attackable variant"),
            FLAG("IMMUNE_TO_PC", 0x00000100, "Immune to players"),
            FLAG("IMMUNE_TO_NPC", 0x00000200, "Immune to NPCs"),
            FLAG("LOOTING", 0x00000400, "Looting animation"),
            FLAG("PET_IN_COMBAT", 0x00000800, "Pet in combat"),
            FLAG("PVP", 0x00001000, "PvP flagged"),
            FLAG("SILENCED", 0x00002000, "Silenced"),
            FLAG("PACIFIED", 0x00020000, "Pacified"),
            FLAG("STUNNED", 0x00040000, "Stunned"),
            FLAG("IN_COMBAT", 0x00080000, "In combat"),
            FLAG("DISARMED", 0x00200000, "Disarmed"),
            FLAG("CONFUSED", 0x00400000, "Confused"),
            FLAG("FLEEING", 0x00800000, "Fleeing"),
            FLAG("NOT_SELECTABLE", 0x02000000, "Not selectable"),
            FLAG("SKINNABLE", 0x04000000, "Skinnable"),
            FLAG("MOUNT", 0x08000000, "Mounted display"),
            FLAG("SHEATHE", 0x40000000, "Weapon sheathed"),
        });
    }

    if (group == QStringLiteral("unit_flags2"))
    {
        return makeBits({
            FLAG("FEIGN_DEATH", 0x00000001, "Feign death"),
            FLAG("IGNORE_REPUTATION", 0x00000004, "Ignore reputation"),
            FLAG("COMPREHEND_LANG", 0x00000008, "Comprehend language"),
            FLAG("FORCE_MOVEMENT", 0x00000040, "Force movement"),
            FLAG("DISARM_OFFHAND", 0x00000080, "Disarm offhand"),
            FLAG("DISARM_RANGED", 0x00000400, "Disarm ranged"),
            FLAG("REGENERATE_POWER", 0x00000800, "Regenerate power"),
            FLAG("PREVENT_SPELL_CLICK", 0x00002000, "Prevent spell click"),
            FLAG("ALLOW_ENEMY_INTERACT", 0x00004000, "Allow enemy interact"),
            FLAG("DISABLE_TURN", 0x00008000, "Disable turning"),
            FLAG("PLAY_DEATH_ANIM", 0x00020000, "Play death animation"),
        });
    }

    if (group == QStringLiteral("dynamicflags"))
    {
        return makeBits({
            FLAG("LOOTABLE", 0x0002, "Shows loot sparkles"),
            FLAG("TRACK_UNIT", 0x0004, "Track unit"),
            FLAG("TAPPED", 0x0008, "Tapped"),
            FLAG("TAPPED_BY_PLAYER", 0x0010, "Tapped by player"),
            FLAG("SPECIALINFO", 0x0020, "Special info"),
            FLAG("DEAD", 0x0040, "Appears dead"),
            FLAG("REFER_A_FRIEND", 0x0080, "Recruit-a-friend"),
            FLAG("TAPPED_BY_ALL_THREAT_LIST", 0x0100, "Tapped by threat list"),
        });
    }

    if (group == QStringLiteral("type_flags"))
    {
        return makeBits({
            FLAG("TAMEABLE", 0x00000001, "Tameable by hunters"),
            FLAG("GHOST", 0x00000002, "Visible to dead players"),
            FLAG("BOSS", 0x00000004, "Boss creature"),
            FLAG("DEAD_INTERACT", 0x00000080, "Interact while dead"),
            FLAG("HERBLOOT", 0x00000100, "Herbalism loot"),
            FLAG("MININGLOOT", 0x00000200, "Mining loot"),
            FLAG("MOUNTED_COMBAT", 0x00000800, "Mounted combat allowed"),
            FLAG("AID_PLAYERS", 0x00001000, "Aids players in combat"),
            FLAG("ENGINEERLOOT", 0x00008000, "Engineering loot"),
            FLAG("EXOTIC", 0x00010000, "Exotic hunter pet"),
            FLAG("PARTY_MEMBER", 0x04000000, "Counts as party member for spells"),
        });
    }

    if (group == QStringLiteral("flags_extra"))
    {
        return makeBits({
            FLAG("INSTANCE_BIND", 0x00000001, "Kill binds instance"),
            FLAG("CIVILIAN", 0x00000002, "Civilian, no aggro"),
            FLAG("NO_PARRY", 0x00000004, "Cannot parry"),
            FLAG("NO_PARRY_HASTEN", 0x00000008, "No parry haste"),
            FLAG("NO_BLOCK", 0x00000010, "Cannot block"),
            FLAG("NO_CRUSH", 0x00000020, "Cannot crush"),
            FLAG("NO_XP_AT_KILL", 0x00000040, "No XP on kill"),
            FLAG("TRIGGER", 0x00000080, "Trigger creature"),
            FLAG("NO_TAUNT", 0x00000100, "Immune to taunt"),
            FLAG("WORLDEVENT", 0x00004000, "World event creature"),
            FLAG("GUARD", 0x00008000, "Guard"),
            FLAG("NO_CRIT", 0x00020000, "Cannot crit"),
            FLAG("NO_SKILLGAIN", 0x00040000, "No weapon skill gain"),
            FLAG("TAUNT_DIMINISH", 0x00080000, "Taunt diminishing returns"),
            FLAG("ALL_DIMINISH", 0x00100000, "All diminishing returns"),
        });
    }

    if (group == QStringLiteral("gameobject_flags"))
    {
        return makeBits({
            FLAG("IN_USE", 0x00000001, "In use"),
            FLAG("LOCKED", 0x00000002, "Locked"),
            FLAG("INTERACT_COND", 0x00000004, "Interaction condition"),
            FLAG("TRANSPORT", 0x00000008, "Transport"),
            FLAG("NOT_SELECTABLE", 0x00000010, "Not selectable"),
            FLAG("NODESPAWN", 0x00000020, "No spawn"),
            FLAG("TRIGGERED", 0x00000040, "Triggered"),
            FLAG("DAMAGED", 0x00000200, "Damaged state"),
            FLAG("DESTROYED", 0x00000400, "Destroyed state"),
        });
    }

    return {};
}

#undef FLAG
