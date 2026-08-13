#include "MainWindow.h"

#include "ui/ConnectionDialog.h"
#include "ui/SidebarTreeWidget.h"
#include "ui/SidebarConnectionPanel.h"
#include "ui/DashboardPage.h"
#include "ui/UnusedGuidSearchPage.h"
#include "ui/SqlOutputWidget.h"
#include "ui/editors/CreatureEditorPage.h"
#include "ui/editors/CreatureLinkedEditorPage.h"
#include "ui/editors/GameObjectEditorPage.h"
#include "ui/editors/GameObjectLinkedEditorPage.h"
#include "ui/editors/ItemEditorPage.h"
#include "ui/editors/LootTemplateEditorPage.h"
#include "ui/editors/QuestEditorPage.h"
#include "ui/editors/QuestLinkedEditorPage.h"
#include "ui/editors/ConfiguredSingleRowEditorPage.h"
#include "ui/editors/SpellDbcEditorPage.h"
#include "ui/editors/SmartScriptsEditorPage.h"
#include "ui/editors/SqlEditorPage.h"
#include "ui/editors/TableRowsEditorPage.h"

#include "core/TableMetadata.h"
#include "core/EntityContextKind.h"

#include <QAction>
#include <QCloseEvent>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
EntityContextKind entityContextFromLootBrowse(LootBrowseType browseType)
{
    switch (browseType)
    {
        case LootBrowseType::Creature:
            return EntityContextKind::Creature;
        case LootBrowseType::Item:
            return EntityContextKind::Item;
        case LootBrowseType::GameObject:
            return EntityContextKind::GameObject;
        case LootBrowseType::Reference:
            return EntityContextKind::None;
    }

    return EntityContextKind::None;
}

LootEditorConfig makeLootConfig(
    const QString& tableName,
    const QString& editorId,
    const QString& title,
    const QString& entryPlaceholder,
    const QString& browseTitle,
    const QString& infoText,
    LootBrowseType browseType,
    const QString& creatureLootEntryColumn = QString(),
    const QString& loadFilterSuffix = QString(),
    bool syncEntityContext = false)
{
    LootEditorConfig config;
    config.tableName = tableName;
    config.editorId = editorId;
    config.title = title;
    config.entryPlaceholder = entryPlaceholder;
    config.browseTitle = browseTitle;
    config.infoText = infoText;
    config.browseType = browseType;
    config.creatureLootEntryColumn = creatureLootEntryColumn;
    config.loadFilterSuffix = loadFilterSuffix;
    if (syncEntityContext)
        config.entityContextKind = entityContextFromLootBrowse(browseType);
    return config;
}

LootTemplateEditorPage* makeDirectLootEditor(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    QWidget* parent,
    const QString& tableName,
    const QString& editorId,
    const QString& title,
    const QString& browseTitle,
    const QString& infoText)
{
    return new LootTemplateEditorPage(
        makeLootConfig(
            tableName,
            editorId,
            title,
            QStringLiteral("loot entry"),
            browseTitle,
            infoText,
            LootBrowseType::Reference),
        connection,
        sqlOutput,
        parent);
}

CreatureLinkedEditorPage* makeCreatureSectionEditor(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    QWidget* parent,
    const QString& editorId,
    const QString& title,
    const QVector<FieldDefinition>& fields)
{
    return new CreatureLinkedEditorPage(
        connection,
        sqlOutput,
        editorId,
        title,
        QStringLiteral("creature_template"),
        QStringLiteral("entry"),
        fields,
        parent);
}

GameObjectLinkedEditorPage* makeGameObjectSectionEditor(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    QWidget* parent,
    const QString& editorId,
    const QString& title,
    const QVector<FieldDefinition>& fields)
{
    return new GameObjectLinkedEditorPage(
        connection,
        sqlOutput,
        editorId,
        title,
        QStringLiteral("gameobject_template"),
        QStringLiteral("entry"),
        fields,
        parent);
}

QuestLinkedEditorPage* makeQuestSectionEditor(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    QWidget* parent,
    const QString& editorId,
    const QString& title,
    const QVector<FieldDefinition>& fields)
{
    return new QuestLinkedEditorPage(
        connection,
        sqlOutput,
        editorId,
        title,
        QStringLiteral("quest_template"),
        QStringLiteral("Id"),
        fields,
        parent);
}

TableRowsEditorPage* makeQuestRelationEditor(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    QWidget* parent,
    const QString& tableName,
    const QString& editorId,
    const QString& title,
    const QVector<FieldDefinition>& fields,
    const QString& entityTable,
    const QString& entityNameColumn)
{
    return new TableRowsEditorPage(
        TableRowsEditorConfig{
            .tableName = tableName,
            .editorId = editorId,
            .title = title,
            .infoText = QStringLiteral("Edit %1 rows linked to a quest ID.").arg(tableName),
            .filterColumn = QStringLiteral("quest"),
            .entryPlaceholder = QStringLiteral("quest ID"),
            .browseTitle = QStringLiteral("Search quest"),
            .browseType = RowsBrowseType::Quest,
            .browseIdColumn = QStringLiteral("Id"),
            .fields = fields,
            .keyColumns = {QStringLiteral("id"), QStringLiteral("quest")},
            .loadSql = QStringLiteral(
                            "SELECT rel.id, rel.quest, ent.%1 AS id_name "
                            "FROM `%2` rel "
                            "LEFT JOIN `%3` ent ON rel.id = ent.entry "
                            "WHERE rel.quest = %4 ORDER BY rel.id")
                            .arg(entityNameColumn, tableName, entityTable, QStringLiteral("%1")),
            .parentEditorId = QStringLiteral("quest"),
            .parentLabel = QStringLiteral("Quest Template"),
            .filterLabel = QStringLiteral("Quest ID:"),
            .entityContextKind = EntityContextKind::Quest},
        connection,
        sqlOutput,
        parent);
}

ConfiguredSingleRowEditorPage* makeOtherTextEditor(
    DatabaseConnection* connection,
    SqlOutputWidget* sqlOutput,
    QWidget* parent,
    const QString& editorId,
    const QString& title,
    const QString& searchTitle,
    const QString& searchPrompt,
    const QString& tableName,
    const QString& idColumn,
    const QVector<FieldDefinition>& fields,
    ConfiguredSingleRowEditorPage::SearchKind searchKind)
{
    return new ConfiguredSingleRowEditorPage(
        connection,
        sqlOutput,
        editorId,
        title,
        searchTitle,
        searchPrompt,
        tableName,
        idColumn,
        fields,
        searchKind,
        parent);
}
} // namespace

MainWindow::MainWindow(ApplicationSettings* settings, QWidget* parent)
    : QMainWindow(parent)
    , _settings(settings)
    , _sidebar(new SidebarTreeWidget(this))
    , _pages(new QStackedWidget(this))
    , _sqlOutput(new SqlOutputWidget(&_connection, this))
    , _statusLabel(new QLabel(this))
{
    setWindowTitle(tr("SkyFire Database Editor"));
    resize(1280, 860);

    styleSidebar();

    _connectionPanel = new SidebarConnectionPanel(this);

    auto* sidebarColumn = new QWidget(this);
    sidebarColumn->setFixedWidth(220);
    auto* sidebarLayout = new QVBoxLayout(sidebarColumn);
    sidebarLayout->setContentsMargins(0, 0, 0, 0);
    sidebarLayout->setSpacing(0);
    sidebarLayout->addWidget(_connectionPanel);
    sidebarLayout->addWidget(_sidebar, 1);

    auto* contentSplitter = new QSplitter(Qt::Horizontal, this);
    contentSplitter->addWidget(sidebarColumn);
    contentSplitter->addWidget(_pages);
    contentSplitter->setStretchFactor(1, 1);

    auto* rootSplitter = new QSplitter(Qt::Vertical, this);
    rootSplitter->addWidget(contentSplitter);
    rootSplitter->addWidget(_sqlOutput);
    rootSplitter->setStretchFactor(0, 4);
    rootSplitter->setStretchFactor(1, 1);
    setCentralWidget(rootSplitter);

    registerEditor(new DashboardPage(&_connection, _sqlOutput, this));
    addCollapseAllItem();

    registerEditor(new CreatureEditorPage(&_connection, _sqlOutput, this), tr("Creatures"), tr("Template"));
    registerEditor(
        new CreatureLinkedEditorPage(
            &_connection,
            _sqlOutput,
            QStringLiteral("creature_template_addon"),
            QStringLiteral("Creature Template Addon"),
            QStringLiteral("creature_template_addon"),
            QStringLiteral("entry"),
            TableMetadata::creatureTemplateAddonFields(),
            this),
        tr("Creatures"),
        tr("Template Addon"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("creature_model_info"),
                .editorId = QStringLiteral("creature_model_info"),
                .title = QStringLiteral("Creature Model Info"),
                .infoText = QStringLiteral(
                    "Edit creature_model_info rows for display models used by a creature template."),
                .filterColumn = QStringLiteral("entry"),
                .entryPlaceholder = QStringLiteral("creature entry"),
                .browseTitle = QStringLiteral("Search creature"),
                .browseType = RowsBrowseType::Creature,
                .fields = TableMetadata::creatureModelInfoFields(),
                .keyColumns = {QStringLiteral("modelid")},
                .loadSql = QStringLiteral(
                    "SELECT cmi.modelid, cmi.bounding_radius, cmi.combat_reach, cmi.gender, cmi.modelid_other_gender "
                    "FROM creature_model_info cmi "
                    "WHERE cmi.modelid IN ("
                    "  SELECT modelid1 FROM creature_template WHERE entry = %1 AND modelid1 > 0 "
                    "  UNION SELECT modelid2 FROM creature_template WHERE entry = %1 AND modelid2 > 0 "
                    "  UNION SELECT modelid3 FROM creature_template WHERE entry = %1 AND modelid3 > 0 "
                    "  UNION SELECT modelid4 FROM creature_template WHERE entry = %1 AND modelid4 > 0"
                    ") ORDER BY cmi.modelid"),
                .parentEditorId = QStringLiteral("creature"),
                .parentLabel = QStringLiteral("Creature Template"),
                .filterLabel = QStringLiteral("Creature entry:"),
                .injectFilterOnAdd = false},
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Model Info"));
    registerEditor(
        makeCreatureSectionEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("creature_movement"),
            QStringLiteral("Creature Movement"),
            TableMetadata::creatureTemplateMovementFields()),
        tr("Creatures"),
        tr("Movement"));
    registerEditor(
        makeCreatureSectionEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("creature_resistances"),
            QStringLiteral("Creature Resistances"),
            TableMetadata::creatureTemplateResistanceFields()),
        tr("Creatures"),
        tr("Resistances"));
    registerEditor(
        makeCreatureSectionEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("creature_spells"),
            QStringLiteral("Creature Spells"),
            TableMetadata::creatureTemplateSpellFields()),
        tr("Creatures"),
        tr("Spells"));
    registerEditor(
        makeCreatureSectionEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("creature_quest_items"),
            QStringLiteral("Creature Quest Items"),
            TableMetadata::creatureTemplateQuestItemFields()),
        tr("Creatures"),
        tr("Quest Items"));
    registerEditor(
        new CreatureLinkedEditorPage(
            &_connection,
            _sqlOutput,
            QStringLiteral("creature_onkill_reputation"),
            QStringLiteral("Creature Onkill Reputation"),
            QStringLiteral("creature_onkill_reputation"),
            QStringLiteral("creature_id"),
            TableMetadata::creatureOnkillReputationFields(),
            this),
        tr("Creatures"),
        tr("Onkill Reputation"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("creature_equip_template"),
                .editorId = QStringLiteral("creature_equip"),
                .title = QStringLiteral("Creature Equip Template"),
                .infoText = QStringLiteral("Edit creature_equip_template rows for a creature template entry."),
                .filterColumn = QStringLiteral("entry"),
                .entryPlaceholder = QStringLiteral("creature entry"),
                .browseTitle = QStringLiteral("Search creature"),
                .browseType = RowsBrowseType::Creature,
                .fields = TableMetadata::creatureEquipTemplateFields(),
                .keyColumns = {QStringLiteral("entry"), QStringLiteral("id")},
                .parentEditorId = QStringLiteral("creature"),
                .parentLabel = QStringLiteral("Creature Template")},
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Equip"));
    registerEditor(
        new LootTemplateEditorPage(
            makeLootConfig(
                QStringLiteral("creature_loot_template"),
                QStringLiteral("creature_loot"),
                tr("Creature Loot"),
                tr("creature entry"),
                tr("Search creature"),
                tr("Edit creature_loot_template rows. Negative mincountOrRef values reference another loot template."),
                LootBrowseType::Creature,
                QString(),
                QString(),
                true),
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Loot"));
    registerEditor(
        new LootTemplateEditorPage(
            makeLootConfig(
                QStringLiteral("creature_loot_template"),
                QStringLiteral("creature_quest_loot"),
                tr("Creature Quest Loot"),
                tr("creature entry"),
                tr("Search creature"),
                tr("Edit quest-required loot rows (negative ChanceOrQuestChance) for this creature."),
                LootBrowseType::Creature,
                QString(),
                QStringLiteral(" AND lt.ChanceOrQuestChance < 0"),
                true),
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Quest Loot"));
    registerEditor(
        new LootTemplateEditorPage(
            makeLootConfig(
                QStringLiteral("pickpocketing_loot_template"),
                QStringLiteral("creature_pickpocket_loot"),
                tr("Creature Pickpocket Loot"),
                tr("creature entry"),
                tr("Search creature"),
                tr("Edit pickpocketing_loot_template rows using creature_template.pickpocketloot."),
                LootBrowseType::Creature,
                QStringLiteral("pickpocketloot"),
                QString(),
                true),
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Pickpocket"));
    registerEditor(
        new LootTemplateEditorPage(
            makeLootConfig(
                QStringLiteral("skinning_loot_template"),
                QStringLiteral("creature_skinning_loot"),
                tr("Creature Skinning Loot"),
                tr("creature entry"),
                tr("Search creature"),
                tr("Edit skinning_loot_template rows using creature_template.skinloot."),
                LootBrowseType::Creature,
                QStringLiteral("skinloot"),
                QString(),
                true),
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Skinning"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("npc_vendor"),
                .editorId = QStringLiteral("creature_vendor"),
                .title = QStringLiteral("Creature Vendor"),
                .infoText = QStringLiteral("Edit npc_vendor rows for a creature template entry."),
                .filterColumn = QStringLiteral("entry"),
                .entryPlaceholder = QStringLiteral("creature entry"),
                .browseTitle = QStringLiteral("Search creature"),
                .browseType = RowsBrowseType::Creature,
                .fields = TableMetadata::npcVendorFields(),
                .keyColumns = {
                    QStringLiteral("entry"),
                    QStringLiteral("item"),
                    QStringLiteral("ExtendedCost"),
                    QStringLiteral("type")},
                .loadSql = QStringLiteral(
                    "SELECT v.entry, v.slot, v.item, it.name AS item_name, v.maxcount, v.incrtime, v.ExtendedCost, v.type "
                    "FROM npc_vendor v "
                    "LEFT JOIN item_template it ON v.item = it.entry "
                    "WHERE v.entry = %1 ORDER BY v.slot"),
                .parentEditorId = QStringLiteral("creature"),
                .parentLabel = QStringLiteral("Creature Template")},
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Vendor"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("npc_trainer"),
                .editorId = QStringLiteral("creature_trainer"),
                .title = QStringLiteral("Creature Trainer"),
                .infoText = QStringLiteral("Edit npc_trainer rows for a creature template entry."),
                .filterColumn = QStringLiteral("entry"),
                .entryPlaceholder = QStringLiteral("creature entry"),
                .browseTitle = QStringLiteral("Search creature"),
                .browseType = RowsBrowseType::Creature,
                .fields = TableMetadata::npcTrainerFields(),
                .keyColumns = {QStringLiteral("entry"), QStringLiteral("spell")},
                .loadSql = QStringLiteral(
                    "SELECT entry, spell, spellcost, reqskill, reqskillvalue, reqlevel "
                    "FROM npc_trainer "
                    "WHERE entry = %1 ORDER BY reqlevel, spell"),
                .parentEditorId = QStringLiteral("creature"),
                .parentLabel = QStringLiteral("Creature Template")},
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Trainer"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("creature"),
                .editorId = QStringLiteral("creature_spawn"),
                .title = QStringLiteral("Creature Spawns"),
                .infoText = QStringLiteral(
                    "Edit creature world spawns for a template entry. New rows need a unique GUID or omit guid=0 for auto-increment."),
                .filterColumn = QStringLiteral("id"),
                .entryPlaceholder = QStringLiteral("creature entry"),
                .browseTitle = QStringLiteral("Search creature"),
                .browseType = RowsBrowseType::Creature,
                .fields = TableMetadata::creatureSpawnFields(),
                .keyColumns = {QStringLiteral("guid")},
                .parentEditorId = QStringLiteral("creature"),
                .parentLabel = QStringLiteral("Creature Template"),
                .filterLabel = QStringLiteral("Creature entry:"),
                .guidSearchType = SpawnGuidSearchType::Creature,
                .entityContextKind = EntityContextKind::Creature},
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Spawn"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("creature_addon"),
                .editorId = QStringLiteral("creature_addon"),
                .title = QStringLiteral("Creature Addon"),
                .infoText = QStringLiteral(
                    "Edit creature_addon rows for spawns of a creature template. Each row is keyed by spawn GUID."),
                .filterColumn = QStringLiteral("id"),
                .entryPlaceholder = QStringLiteral("creature entry"),
                .browseTitle = QStringLiteral("Search creature"),
                .browseType = RowsBrowseType::Creature,
                .fields = TableMetadata::creatureAddonFields(),
                .keyColumns = {QStringLiteral("guid")},
                .loadSql = QStringLiteral(
                    "SELECT ca.guid, ca.path_id, ca.mount, ca.bytes1, ca.bytes2, ca.emote, ca.auras "
                    "FROM creature_addon ca "
                    "INNER JOIN creature c ON ca.guid = c.guid "
                    "WHERE c.id = %1 ORDER BY ca.guid"),
                .deleteSql = QStringLiteral(
                    "DELETE ca FROM creature_addon ca "
                    "INNER JOIN creature c ON ca.guid = c.guid "
                    "WHERE c.id = %1"),
                .parentEditorId = QStringLiteral("creature"),
                .parentLabel = QStringLiteral("Creature Template"),
                .relatedEditors = {
                    {QStringLiteral("waypoint_data"), QStringLiteral("Waypoint Data"), QStringLiteral("path_id")},
                },
                .filterLabel = QStringLiteral("Creature entry:"),
                .injectFilterOnAdd = false},
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Spawn Addon"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("creature_text"),
                .editorId = QStringLiteral("creature_text"),
                .title = QStringLiteral("Creature Text"),
                .infoText = QStringLiteral("Edit creature_text rows for a creature template entry."),
                .filterColumn = QStringLiteral("entry"),
                .entryPlaceholder = QStringLiteral("creature entry"),
                .browseTitle = QStringLiteral("Search creature"),
                .browseType = RowsBrowseType::Creature,
                .fields = TableMetadata::creatureTextFields(),
                .keyColumns = {
                    QStringLiteral("entry"),
                    QStringLiteral("groupid"),
                    QStringLiteral("id")},
                .parentEditorId = QStringLiteral("creature"),
                .parentLabel = QStringLiteral("Creature Template")},
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Text"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("creature_formations"),
                .editorId = QStringLiteral("creature_formations"),
                .title = QStringLiteral("Creature Formations"),
                .infoText = QStringLiteral(
                    "Edit creature_formations rows for spawns belonging to a creature template entry."),
                .filterColumn = QStringLiteral("entry"),
                .entryPlaceholder = QStringLiteral("creature entry"),
                .browseTitle = QStringLiteral("Search creature"),
                .browseType = RowsBrowseType::Creature,
                .fields = TableMetadata::creatureFormationFields(),
                .keyColumns = {QStringLiteral("memberGUID")},
                .loadSql = QStringLiteral(
                    "SELECT cf.leaderGUID, cf.memberGUID, cf.dist, cf.angle, cf.groupAI, cf.point_1, cf.point_2 "
                    "FROM creature_formations cf "
                    "INNER JOIN creature c ON cf.memberGUID = c.guid "
                    "WHERE c.id = %1 ORDER BY cf.leaderGUID, cf.memberGUID"),
                .deleteSql = QStringLiteral(
                    "DELETE cf FROM creature_formations cf "
                    "INNER JOIN creature c ON cf.memberGUID = c.guid "
                    "WHERE c.id = %1"),
                .parentEditorId = QStringLiteral("creature"),
                .parentLabel = QStringLiteral("Creature Template"),
                .filterLabel = QStringLiteral("Creature entry:"),
                .injectFilterOnAdd = false},
            &_connection,
            _sqlOutput,
            this),
        tr("Creatures"),
        tr("Formations"));

    registerEditor(new ItemEditorPage(&_connection, _sqlOutput, this), tr("Items"), tr("Template"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("item_enchantment_template"),
                .editorId = QStringLiteral("item_enchantment"),
                .title = QStringLiteral("Item Enchantment Template"),
                .infoText = QStringLiteral(
                    "Edit item_enchantment_template rows for a random property or random suffix entry "
                    "(item_template.RandomProperty / RandomSuffix). Each row defines one possible enchant and its chance."),
                .filterColumn = QStringLiteral("entry"),
                .entryPlaceholder = QStringLiteral("random property / suffix entry"),
                .browseTitle = QStringLiteral("Search enchantment template"),
                .browseType = RowsBrowseType::ItemEnchantmentEntry,
                .fields = TableMetadata::itemEnchantmentTemplateFields(),
                .keyColumns = {QStringLiteral("entry"), QStringLiteral("ench")},
                .filterLabel = QStringLiteral("Template entry:")},
            &_connection,
            _sqlOutput,
            this),
        tr("Items"),
        tr("Enchantment Template"));
    registerEditor(
        new LootTemplateEditorPage(
            makeLootConfig(
                QStringLiteral("item_loot_template"),
                QStringLiteral("item_loot"),
                tr("Item Loot"),
                tr("item entry"),
                tr("Search item"),
                tr("Edit item_loot_template rows for loot boxes, lockboxes, and openable items."),
                LootBrowseType::Item,
                QString(),
                QString(),
                true),
            &_connection,
            _sqlOutput,
            this),
        tr("Items"),
        tr("Loot"));
    registerEditor(
        new LootTemplateEditorPage(
            makeLootConfig(
                QStringLiteral("disenchant_loot_template"),
                QStringLiteral("disenchant_loot"),
                tr("Disenchant Loot"),
                tr("item entry"),
                tr("Search item"),
                tr("Edit disenchant_loot_template rows for disenchantable items."),
                LootBrowseType::Item,
                QString(),
                QString(),
                true),
            &_connection,
            _sqlOutput,
            this),
        tr("Items"),
        tr("Disenchant"));
    registerEditor(
        new LootTemplateEditorPage(
            makeLootConfig(
                QStringLiteral("prospecting_loot_template"),
                QStringLiteral("prospecting_loot"),
                tr("Prospecting Loot"),
                tr("item entry"),
                tr("Search item"),
                tr("Edit prospecting_loot_template rows for prospectable ores."),
                LootBrowseType::Item,
                QString(),
                QString(),
                true),
            &_connection,
            _sqlOutput,
            this),
        tr("Items"),
        tr("Prospecting"));
    registerEditor(
        new LootTemplateEditorPage(
            makeLootConfig(
                QStringLiteral("milling_loot_template"),
                QStringLiteral("milling_loot"),
                tr("Milling Loot"),
                tr("item entry"),
                tr("Search item"),
                tr("Edit milling_loot_template rows for millable herbs."),
                LootBrowseType::Item,
                QString(),
                QString(),
                true),
            &_connection,
            _sqlOutput,
            this),
        tr("Items"),
        tr("Milling"));

    registerEditor(new GameObjectEditorPage(&_connection, _sqlOutput, this), tr("Gameobjects"), tr("Template"));
    registerEditor(
        new LootTemplateEditorPage(
            makeLootConfig(
                QStringLiteral("gameobject_loot_template"),
                QStringLiteral("gameobject_loot"),
                tr("Gameobject Loot"),
                tr("gameobject entry"),
                tr("Search gameobject"),
                tr("Edit gameobject_loot_template rows for lootable gameobjects."),
                LootBrowseType::GameObject,
                QString(),
                QString(),
                true),
            &_connection,
            _sqlOutput,
            this),
        tr("Gameobjects"),
        tr("Loot"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("gameobject"),
                .editorId = QStringLiteral("gameobject_spawn"),
                .title = QStringLiteral("Gameobject Spawns"),
                .infoText = QStringLiteral(
                    "Edit gameobject world spawns for a template entry. New rows need a unique GUID or omit guid=0 for auto-increment."),
                .filterColumn = QStringLiteral("id"),
                .entryPlaceholder = QStringLiteral("gameobject entry"),
                .browseTitle = QStringLiteral("Search gameobject"),
                .browseType = RowsBrowseType::GameObject,
                .fields = TableMetadata::gameObjectSpawnFields(),
                .keyColumns = {QStringLiteral("guid")},
                .parentEditorId = QStringLiteral("gameobject"),
                .parentLabel = QStringLiteral("Gameobject Template"),
                .filterLabel = QStringLiteral("Gameobject entry:"),
                .guidSearchType = SpawnGuidSearchType::Gameobject,
                .entityContextKind = EntityContextKind::GameObject},
            &_connection,
            _sqlOutput,
            this),
        tr("Gameobjects"),
        tr("Spawn"));
    registerEditor(new QuestEditorPage(&_connection, _sqlOutput, this), tr("Quests"), tr("Template"));
    registerEditor(
        new QuestLinkedEditorPage(
            &_connection,
            _sqlOutput,
            QStringLiteral("locales_quest"),
            QStringLiteral("Quest Template Locale"),
            QStringLiteral("locales_quest"),
            QStringLiteral("Id"),
            TableMetadata::localesQuestFields(),
            this),
        tr("Quests"),
        tr("Template Locale"));
    registerEditor(
        makeQuestSectionEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("quest_offer_reward"),
            QStringLiteral("Quest Offer Reward"),
            TableMetadata::questTemplateOfferRewardFields()),
        tr("Quests"),
        tr("Offer Reward"));
    registerEditor(
        makeQuestSectionEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("quest_request_items"),
            QStringLiteral("Quest Request Items"),
            TableMetadata::questTemplateRequestItemsFields()),
        tr("Quests"),
        tr("Request Items"));
    registerEditor(
        makeQuestRelationEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("creature_queststarter"),
            QStringLiteral("creature_queststarter"),
            QStringLiteral("Creature Queststarter"),
            TableMetadata::questCreatureRelationFields(),
            QStringLiteral("creature_template"),
            QStringLiteral("name")),
        tr("Quests"),
        tr("Creature Queststarter"));
    registerEditor(
        makeQuestRelationEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("creature_questender"),
            QStringLiteral("creature_questender"),
            QStringLiteral("Creature Questender"),
            TableMetadata::questCreatureRelationFields(),
            QStringLiteral("creature_template"),
            QStringLiteral("name")),
        tr("Quests"),
        tr("Creature Questender"));
    registerEditor(
        makeQuestRelationEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("gameobject_queststarter"),
            QStringLiteral("gameobject_queststarter"),
            QStringLiteral("Gameobject Queststarter"),
            TableMetadata::questGameObjectRelationFields(),
            QStringLiteral("gameobject_template"),
            QStringLiteral("name")),
        tr("Quests"),
        tr("Gameobject Queststarter"));
    registerEditor(
        makeQuestRelationEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("gameobject_questender"),
            QStringLiteral("gameobject_questender"),
            QStringLiteral("Gameobject Questender"),
            TableMetadata::questGameObjectRelationFields(),
            QStringLiteral("gameobject_template"),
            QStringLiteral("name")),
        tr("Quests"),
        tr("Gameobject Questender"));
    registerEditor(
        makeDirectLootEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("reference_loot_template"),
            QStringLiteral("reference_loot"),
            tr("Reference Loot"),
            tr("Search reference loot"),
            tr("Edit reference_loot_template rows. These entries are referenced by negative mincountOrRef values in other loot tables.")),
        tr("Other Loots"),
        tr("Reference Loot"));
    registerEditor(
        makeDirectLootEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("spell_loot_template"),
            QStringLiteral("spell_loot"),
            tr("Spell Loot"),
            tr("Search spell loot"),
            tr("Edit spell_loot_template rows for spell-based loot rewards.")),
        tr("Other Loots"),
        tr("Spell Loot"));
    registerEditor(
        makeDirectLootEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("fishing_loot_template"),
            QStringLiteral("fishing_loot"),
            tr("Fishing Loot"),
            tr("Search fishing loot"),
            tr("Edit fishing_loot_template rows for fishing loot zones and schools.")),
        tr("Other Loots"),
        tr("Fishing Loot"));
    registerEditor(
        makeDirectLootEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("mail_loot_template"),
            QStringLiteral("mail_loot"),
            tr("Mail Loot"),
            tr("Search mail loot"),
            tr("Edit mail_loot_template rows for mailed item loot.")),
        tr("Other Loots"),
        tr("Mail Loot"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("gossip_menu"),
                .editorId = QStringLiteral("gossip_menu"),
                .title = QStringLiteral("Gossip Menu"),
                .infoText = QStringLiteral("Edit gossip_menu rows for a menu ID."),
                .filterColumn = QStringLiteral("MenuID"),
                .entryPlaceholder = QStringLiteral("menu ID"),
                .browseTitle = QStringLiteral("Search gossip menu"),
                .browseType = RowsBrowseType::GossipMenu,
                .fields = TableMetadata::gossipMenuFields(),
                .keyColumns = {QStringLiteral("MenuID"), QStringLiteral("TextID")},
                .loadSql = QStringLiteral(
                    "SELECT gm.MenuID, gm.TextID, LEFT(nt.text0_0, 120) AS text_preview, gm.VerifiedBuild "
                    "FROM gossip_menu gm "
                    "LEFT JOIN npc_text nt ON gm.TextID = nt.ID "
                    "WHERE gm.MenuID = %1 ORDER BY gm.TextID"),
                .childEditorId = QStringLiteral("gossip_menu_option"),
                .childLabel = QStringLiteral("Gossip Menu Option"),
                .filterLabel = QStringLiteral("Menu ID:")},
            &_connection,
            _sqlOutput,
            this),
        tr("Gossip"),
        tr("Gossip Menu"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("gossip_menu_option"),
                .editorId = QStringLiteral("gossip_menu_option"),
                .title = QStringLiteral("Gossip Menu Option"),
                .infoText = QStringLiteral("Edit gossip_menu_option rows for a menu ID."),
                .filterColumn = QStringLiteral("MenuID"),
                .entryPlaceholder = QStringLiteral("menu ID"),
                .browseTitle = QStringLiteral("Search gossip menu"),
                .browseType = RowsBrowseType::GossipMenu,
                .fields = TableMetadata::gossipMenuOptionFields(),
                .keyColumns = {QStringLiteral("MenuID"), QStringLiteral("OptionID")},
                .parentEditorId = QStringLiteral("gossip_menu"),
                .parentLabel = QStringLiteral("Gossip Menu"),
                .filterLabel = QStringLiteral("Menu ID:")},
            &_connection,
            _sqlOutput,
            this),
        tr("Gossip"),
        tr("Gossip Menu Option"));
    registerEditor(
        makeOtherTextEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("skyfire_string"),
            QStringLiteral("SkyFire Strings"),
            tr("Search SkyFire string"),
            tr("Enter a string entry ID or part of the default text."),
            QStringLiteral("skyfire_string"),
            QStringLiteral("entry"),
            TableMetadata::skyfireStringFields(),
            ConfiguredSingleRowEditorPage::SearchKind::SkyfireString),
        tr("Other Texts"),
        tr("SkyFire Strings"));
    registerEditor(
        makeOtherTextEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("npc_text"),
            QStringLiteral("NPC Text"),
            tr("Search NPC text"),
            tr("Enter an npc_text ID or part of the gossip text."),
            QStringLiteral("npc_text"),
            QStringLiteral("ID"),
            TableMetadata::npcTextFields(),
            ConfiguredSingleRowEditorPage::SearchKind::NpcText),
        tr("Other Texts"),
        tr("NPC Text"));
    registerEditor(
        makeOtherTextEditor(
            &_connection,
            _sqlOutput,
            this,
            QStringLiteral("page_text"),
            QStringLiteral("Page Text"),
            tr("Search page text"),
            tr("Enter a page_text entry ID or part of the book text."),
            QStringLiteral("page_text"),
            QStringLiteral("entry"),
            TableMetadata::pageTextFields(),
            ConfiguredSingleRowEditorPage::SearchKind::PageText),
        tr("Other Texts"),
        tr("Page Text"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("conditions"),
                .editorId = QStringLiteral("creature_conditions"),
                .title = QStringLiteral("Conditions"),
                .infoText = QStringLiteral("Edit conditions rows filtered by source type and source entry."),
                .filterColumn = QStringLiteral("SourceEntry"),
                .entryPlaceholder = QStringLiteral("source entry"),
                .browseTitle = QStringLiteral("Search creature"),
                .browseType = RowsBrowseType::Creature,
                .fields = TableMetadata::conditionFields(),
                .keyColumns = {
                    QStringLiteral("SourceTypeOrReferenceId"),
                    QStringLiteral("SourceGroup"),
                    QStringLiteral("SourceEntry"),
                    QStringLiteral("SourceId"),
                    QStringLiteral("ElseGroup"),
                    QStringLiteral("ConditionTypeOrReference"),
                    QStringLiteral("ConditionTarget"),
                    QStringLiteral("ConditionValue1"),
                    QStringLiteral("ConditionValue2"),
                    QStringLiteral("ConditionValue3")},
                .parentEditorId = QStringLiteral("creature"),
                .parentLabel = QStringLiteral("Creature Template"),
                .secondaryFilterColumn = QStringLiteral("SourceTypeOrReferenceId"),
                .secondaryFilterLabel = QStringLiteral("Source"),
                .secondaryFilterOptions = {
                    {14, QStringLiteral("Gossip Menu")},
                    {15, QStringLiteral("Gossip Option")},
                    {22, QStringLiteral("Smart Event")},
                    {23, QStringLiteral("NPC Vendor")},
                    {1, QStringLiteral("Creature Loot")}},
                .defaultSecondaryFilter = 23,
                .entityContextKind = EntityContextKind::Creature},
            &_connection,
            _sqlOutput,
            this),
        tr("Conditions"),
        tr("Editor"));
    registerEditor(new SpellDbcEditorPage(&_connection, _sqlOutput, this), tr("Spell DBC Overrides"), tr("Spell DBC Editor"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("waypoint_data"),
                .editorId = QStringLiteral("waypoint_data"),
                .title = QStringLiteral("Waypoint Data"),
                .infoText = QStringLiteral(
                    "Classic waypoint paths used by creature_addon.path_id / creature_template_addon.path_id "
                    "(MovementType 2). action references waypoint_scripts.id."),
                .filterColumn = QStringLiteral("id"),
                .entryPlaceholder = QStringLiteral("path id"),
                .browseTitle = QStringLiteral("Search waypoint path"),
                .browseType = RowsBrowseType::WaypointDataPath,
                .browseIdColumn = QStringLiteral("entry"),
                .fields = TableMetadata::waypointDataFields(),
                .keyColumns = {QStringLiteral("id"), QStringLiteral("point")},
                .relatedEditors = {
                    {QStringLiteral("waypoint_scripts"), QStringLiteral("Scripts for action"), QStringLiteral("action")},
                },
                .filterLabel = QStringLiteral("Path ID:")},
            &_connection,
            _sqlOutput,
            this),
        tr("Waypoints"),
        tr("Waypoint Data"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("waypoints"),
                .editorId = QStringLiteral("waypoints"),
                .title = QStringLiteral("SmartAI Waypoints"),
                .infoText = QStringLiteral(
                    "SmartAI waypoint paths used by SMART_ACTION_WP_START (action_type 53). "
                    "action_param1 is this path entry. Distinct from waypoint_data (creature addon paths)."),
                .filterColumn = QStringLiteral("entry"),
                .entryPlaceholder = QStringLiteral("SmartAI path entry"),
                .browseTitle = QStringLiteral("Search SmartAI waypoint path"),
                .browseType = RowsBrowseType::SmartAiWaypointPath,
                .fields = TableMetadata::smartAiWaypointFields(),
                .keyColumns = {QStringLiteral("entry"), QStringLiteral("pointid")},
                .filterLabel = QStringLiteral("Path entry:")},
            &_connection,
            _sqlOutput,
            this),
        tr("Waypoints"),
        tr("SmartAI Waypoints"));
    registerEditor(
        new TableRowsEditorPage(
            TableRowsEditorConfig{
                .tableName = QStringLiteral("waypoint_scripts"),
                .editorId = QStringLiteral("waypoint_scripts"),
                .title = QStringLiteral("Waypoint Scripts"),
                .infoText = QStringLiteral(
                    "Script command groups referenced by waypoint_data.action. "
                    "Filter by script id (not the unique guid primary key)."),
                .filterColumn = QStringLiteral("id"),
                .entryPlaceholder = QStringLiteral("script id"),
                .browseTitle = QStringLiteral("Search waypoint script"),
                .browseType = RowsBrowseType::WaypointScriptId,
                .browseIdColumn = QStringLiteral("entry"),
                .fields = TableMetadata::waypointScriptFields(),
                .keyColumns = {QStringLiteral("guid")},
                .filterLabel = QStringLiteral("Script ID:"),
                .injectFilterOnAdd = true},
            &_connection,
            _sqlOutput,
            this),
        tr("Waypoints"),
        tr("Waypoint Scripts"));
    registerEditor(
        new ConfiguredSingleRowEditorPage(
            &_connection,
            _sqlOutput,
            QStringLiteral("game_tele"),
            QStringLiteral("Game Tele Editor"),
            tr("Search game teleport"),
            tr("Enter a teleport ID or part of the teleport name."),
            QStringLiteral("game_tele"),
            QStringLiteral("id"),
            TableMetadata::gameTeleFields(),
            ConfiguredSingleRowEditorPage::SearchKind::GameTele,
            this),
        tr("Game Teleport"),
        tr("Game Tele Editor"));
    registerEditor(new SmartScriptsEditorPage(&_connection, _sqlOutput, this));
    registerEditor(new SqlEditorPage(&_connection, _sqlOutput, this));
    registerEditor(new UnusedGuidSearchPage(&_connection, _sqlOutput, this), tr("Tools"), tr("GUID Search"));

    connect(_sidebar, &QTreeWidget::currentItemChanged, this, &MainWindow::onEditorSelected);

    auto* fileMenu = menuBar()->addMenu(tr("&File"));
    auto* reconnectAction = fileMenu->addAction(tr("&Reconnect..."));
    fileMenu->addSeparator();
    auto* exitAction = fileMenu->addAction(tr("E&xit"));
    connect(reconnectAction, &QAction::triggered, this, &MainWindow::onReconnectRequested);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    statusBar()->addPermanentWidget(_statusLabel, 1);
    _statusLabel->setText(tr("Not connected"));

    if (QTreeWidgetItem* dashboardItem = treeItemForEditor(QStringLiteral("dashboard")))
        _sidebar->setCurrentItem(dashboardItem);

    refreshConnectionPanel();
}

void MainWindow::refreshConnectionPanel()
{
    if (!_connectionPanel)
        return;

    if (_connection.isConnected())
        _connectionPanel->setConnected(_connection.credentials());
    else
        _connectionPanel->setDisconnected();
}

void MainWindow::styleSidebar()
{
    _sidebar->setHeaderHidden(true);
    _sidebar->setRootIsDecorated(true);
    _sidebar->setIndentation(8);
    _sidebar->setAnimated(false);
    _sidebar->setUniformRowHeights(true);
    _sidebar->setIconSize(QSize(16, 16));
    _sidebar->setStyleSheet(QStringLiteral(
        "QTreeWidget {"
        "  border: none;"
        "  outline: 0;"
        "  padding: 4px;"
        "}"
        "QTreeWidget::item {"
        "  padding: 6px 8px;"
        "  margin: 1px 0;"
        "  border-radius: 4px;"
        "}"
        "QTreeWidget::item:selected {"
        "  background: palette(highlight);"
        "  color: palette(highlighted-text);"
        "}"
        "QTreeWidget::item:hover:!selected {"
        "  background: palette(alternate-base);"
        "}"
        "QTreeWidget::branch {"
        "  background: transparent;"
        "}"));
}

void MainWindow::addCollapseAllItem()
{
    _collapseAllItem = new QTreeWidgetItem(QStringList{tr("Collapse All")});
    _collapseAllItem->setData(0, Qt::UserRole, kCollapseAllAction);
    _sidebar->insertTopLevelItem(1, _collapseAllItem);

    QFont actionFont = _collapseAllItem->font(0);
    actionFont.setPointSizeF(actionFont.pointSizeF() - 0.5);
    _collapseAllItem->setFont(0, actionFont);
    _collapseAllItem->setForeground(0, palette().brush(QPalette::PlaceholderText));
}

void MainWindow::collapseAllCategories()
{
    for (QTreeWidgetItem* categoryItem : _categoryItems)
        categoryItem->setExpanded(false);
}

void MainWindow::registerEditor(EditorPage* page, const QString& category, const QString& label)
{
    _editorsById.insert(page->editorId(), page);
    _pages->addWidget(page);

    QTreeWidgetItem* item = nullptr;
    const QString itemLabel = label.isEmpty() ? page->editorTitle() : label;
    if (category.isEmpty())
    {
        item = new QTreeWidgetItem(_sidebar, QStringList{itemLabel});
    }
    else
    {
        QTreeWidgetItem* categoryItem = _categoryItems.value(category);
        if (!categoryItem)
        {
            categoryItem = new QTreeWidgetItem(_sidebar, QStringList{category});
            SidebarTreeWidget::markAsCategory(categoryItem);
            categoryItem->setExpanded(false);
            categoryItem->setToolTip(0, tr("Click to expand or collapse"));

            QFont categoryFont = categoryItem->font(0);
            categoryFont.setBold(true);
            categoryItem->setFont(0, categoryFont);

            _categoryItems.insert(category, categoryItem);
        }
        item = new QTreeWidgetItem(categoryItem, QStringList{itemLabel});
    }

    item->setData(0, Qt::UserRole, page->editorId());
    _treeItemsById.insert(page->editorId(), item);

    connect(page, &EditorPage::statusMessage, this, &MainWindow::onEditorStatusMessage);
    connect(page, &EditorPage::unsavedChangesChanged, this, &MainWindow::onUnsavedChangesChanged);
    connect(page, &EditorPage::navigationRequested, this, &MainWindow::onNavigationRequested);
    connect(page, &EditorPage::activeEntityEntryChanged, this, &MainWindow::onActiveEntityEntryChanged);
}

QTreeWidgetItem* MainWindow::treeItemForEditor(const QString& editorId) const
{
    return _treeItemsById.value(editorId);
}

bool MainWindow::ensureConnected()
{
    if (_connection.isConnected())
        return true;

    ConnectionDialog dialog(_settings, &_connection, this);
    if (dialog.exec() != QDialog::Accepted)
        return false;

    const DatabaseCredentials credentials = _connection.credentials();
    _statusLabel->setText(
        tr("Connected to %1@%2:%3 / %4")
            .arg(credentials.user, credentials.host)
            .arg(credentials.port)
            .arg(credentials.database));
    refreshConnectionPanel();
    return true;
}

void MainWindow::selectEditor(const QString& editorId, const QVariantMap& context)
{
    EditorPage* page = _editorsById.value(editorId);
    if (!page)
        return;

    if (QTreeWidgetItem* item = treeItemForEditor(editorId))
    {
        if (QTreeWidgetItem* parentItem = item->parent())
            parentItem->setExpanded(true);

        QSignalBlocker blocker(_sidebar);
        _sidebar->setCurrentItem(item);
    }

    _currentEditorId = editorId;
    _pages->setCurrentWidget(page);
    if (!context.isEmpty())
        page->applyNavigationContext(context);
    else
        applySharedEntityContext(page);
    _hasUnsavedChanges = page->hasUnsavedChanges();
    updateWindowTitle();
}

void MainWindow::onNavigationRequested(const QString& editorId, const QVariantMap& context)
{
    if (_hasUnsavedChanges)
    {
        const auto reply = QMessageBox::question(
            this,
            tr("Unsaved changes"),
            tr("The current editor has unsaved changes. Continue without saving?"),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (reply != QMessageBox::Yes)
            return;
    }

    if (!ensureConnected())
        return;

    selectEditor(editorId, context);
}

void MainWindow::updateWindowTitle()
{
    EditorPage* page = _editorsById.value(_currentEditorId);
    QString title = tr("SkyFire Database Editor");
    if (page)
        title += QStringLiteral(" - %1").arg(page->editorTitle());
    if (_hasUnsavedChanges)
        title += QStringLiteral(" *");
    setWindowTitle(title);
}

void MainWindow::onEditorSelected(QTreeWidgetItem* current, QTreeWidgetItem* previous)
{
    Q_UNUSED(previous);
    if (!current)
        return;

    const QString editorId = current->data(0, Qt::UserRole).toString();
    if (editorId == kCollapseAllAction)
    {
        collapseAllCategories();
        QSignalBlocker blocker(_sidebar);
        if (QTreeWidgetItem* restoreItem = treeItemForEditor(_currentEditorId))
            _sidebar->setCurrentItem(restoreItem);
        else if (QTreeWidgetItem* dashboardItem = treeItemForEditor(QStringLiteral("dashboard")))
            _sidebar->setCurrentItem(dashboardItem);
        return;
    }

    if (editorId.isEmpty())
        return;

    if (current->data(0, SidebarTreeWidget::CategoryItemRole).toBool())
        return;

    if (QTreeWidgetItem* parentItem = current->parent())
        parentItem->setExpanded(true);

    if (_hasUnsavedChanges)
    {
        const auto reply = QMessageBox::question(
            this,
            tr("Unsaved changes"),
            tr("The current editor has unsaved changes. Continue without saving?"),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (reply != QMessageBox::Yes)
        {
            QSignalBlocker blocker(_sidebar);
            if (QTreeWidgetItem* previousItem = treeItemForEditor(_currentEditorId))
                _sidebar->setCurrentItem(previousItem);
            return;
        }
    }

    if (!ensureConnected())
    {
        QSignalBlocker blocker(_sidebar);
        if (QTreeWidgetItem* previousItem = treeItemForEditor(_currentEditorId))
            _sidebar->setCurrentItem(previousItem);
        return;
    }

    EditorPage* page = _editorsById.value(editorId);
    if (!page)
        return;

    _currentEditorId = editorId;
    _pages->setCurrentWidget(page);
    applySharedEntityContext(page);
    _hasUnsavedChanges = page->hasUnsavedChanges();
    updateWindowTitle();
}

void MainWindow::onActiveEntityEntryChanged(EntityContextKind kind, const QString& entry)
{
    if (kind == EntityContextKind::None)
        return;

    const QString trimmed = entry.trimmed();
    if (trimmed.isEmpty() || trimmed == QStringLiteral("0"))
        return;

    _activeEntityEntries.insert(kind, trimmed);
}

void MainWindow::applySharedEntityContext(EditorPage* page)
{
    if (!page)
        return;

    const EntityContextKind kind = page->sharedEntityContextKind();
    if (kind == EntityContextKind::None)
        return;

    const QString activeEntry = _activeEntityEntries.value(kind);
    if (activeEntry.isEmpty())
        return;

    if (page->currentSharedEntityEntry() == activeEntry)
        return;

    QVariantMap context;
    context.insert(QStringLiteral("entry"), activeEntry);
    context.insert(QStringLiteral("load"), true);
    page->applyNavigationContext(context);
}

void MainWindow::onReconnectRequested()
{
    _connection.disconnect();
    _statusLabel->setText(tr("Not connected"));
    refreshConnectionPanel();
    ensureConnected();
}

void MainWindow::onEditorStatusMessage(const QString& message)
{
    _statusLabel->setText(message);
}

void MainWindow::onUnsavedChangesChanged(bool hasChanges)
{
    _hasUnsavedChanges = hasChanges;
    updateWindowTitle();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (_hasUnsavedChanges)
    {
        const auto reply = QMessageBox::question(
            this,
            tr("Unsaved changes"),
            tr("There are unsaved changes. Exit anyway?"),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (reply != QMessageBox::Yes)
        {
            event->ignore();
            return;
        }
    }

    QMainWindow::closeEvent(event);
}
