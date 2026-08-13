#ifndef SKYFIRE_DB_EDITOR_TABLE_METADATA_H
#define SKYFIRE_DB_EDITOR_TABLE_METADATA_H

#include "FieldDefinition.h"

#include <QVector>

class TableMetadata
{
public:
    static QVector<FieldDefinition> creatureTemplateFields();
    static QVector<FieldDefinition> creatureTemplateMovementFields();
    static QVector<FieldDefinition> creatureTemplateResistanceFields();
    static QVector<FieldDefinition> creatureTemplateSpellFields();
    static QVector<FieldDefinition> creatureTemplateQuestItemFields();
    static QVector<FieldDefinition> creatureTemplateAddonFields();
    static QVector<FieldDefinition> creatureModelInfoFields();
    static QVector<FieldDefinition> creatureOnkillReputationFields();
    static QVector<FieldDefinition> creatureEquipTemplateFields();
    static QVector<FieldDefinition> creatureTextFields();
    static QVector<FieldDefinition> creatureFormationFields();
    static QVector<FieldDefinition> questTemplateFields();
    static QVector<FieldDefinition> questTemplateOfferRewardFields();
    static QVector<FieldDefinition> questTemplateRequestItemsFields();
    static QVector<FieldDefinition> localesQuestFields();
    static QVector<FieldDefinition> questCreatureRelationFields();
    static QVector<FieldDefinition> questGameObjectRelationFields();
    static QVector<FieldDefinition> itemTemplateFields();
    static QVector<FieldDefinition> itemEnchantmentTemplateFields();
    static QVector<FieldDefinition> gameObjectTemplateFields();
    static QVector<FieldDefinition> gameObjectTemplateQuestItemFields();
    static QVector<FieldDefinition> smartScriptFields();
    static QVector<FieldDefinition> lootTemplateFields();
    static QVector<FieldDefinition> npcVendorFields();
    static QVector<FieldDefinition> npcTrainerFields();
    static QVector<FieldDefinition> gossipMenuFields();
    static QVector<FieldDefinition> gossipMenuOptionFields();
    static QVector<FieldDefinition> creatureSpawnFields();
    static QVector<FieldDefinition> gameObjectSpawnFields();
    static QVector<FieldDefinition> creatureAddonFields();
    static QVector<FieldDefinition> waypointDataFields();
    static QVector<FieldDefinition> smartAiWaypointFields();
    static QVector<FieldDefinition> waypointScriptFields();
    static QVector<FieldDefinition> conditionFields();
    static QVector<FieldDefinition> skyfireStringFields();
    static QVector<FieldDefinition> npcTextFields();
    static QVector<FieldDefinition> pageTextFields();
    static QVector<FieldDefinition> spellDbcFields();
    static QVector<FieldDefinition> gameTeleFields();
};

#endif
