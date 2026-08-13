#include "DashboardPage.h"

#include "core/DatabaseConnection.h"

#include <QApplication>
#include <QFont>
#include <QLabel>
#include <QVBoxLayout>

DashboardPage::DashboardPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent)
    : EditorPage(connection, sqlOutput, parent)
{
    auto* title = new QLabel(
        tr("SkyFire Database Editor %1").arg(QApplication::applicationVersion()),
        this);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 6);
    titleFont.setBold(true);
    title->setFont(titleFont);

    auto* intro = new QLabel(
        tr("SkyFireDBEditor is a native C++ desktop tool inspired by Keira3. "
           "Select an editor from the sidebar to browse or modify SkyFire 5.4.8 world database content. "
           "Changes generate diff and full SQL that you can copy, execute, or export to pending update files."),
        this);
    intro->setWordWrap(true);

    auto* features = new QLabel(
        tr("<b>Available now</b>"
           "<p><b>Core</b></p><ul>"
           "<li>Keira3-style sidebar with connection info panel</li>"
           "<li>Entity browse/search dialogs (empty search lists the first 50 rows)</li>"
           "<li>Grouped template fields, tooltips, flag selectors, and enum dropdowns</li>"
           "<li>Entity ID previews with Wowhead links (creature, item, quest, spell, gameobject)</li>"
           "<li>Related-editor cross-links between template and sub-editors</li>"
           "<li>Diff/full SQL generation and export to <code>sql/pending_updates/world/</code></li>"
           "<li>Manual SQL editor and unused GUID search tool</li>"
           "</ul>"
           "<p><b>Creatures</b></p><ul>"
           "<li>Template with embedded SmartAI tab</li>"
           "<li>Template addon, movement, resistances, spells, quest items, model info</li>"
           "<li>Onkill reputation, equip, text, formations</li>"
           "<li>Loot, quest loot, pickpocket, skinning</li>"
           "<li>Vendor, trainer, spawn, spawn addon (links to waypoint_data via path_id)</li>"
           "</ul>"
           "<p><b>Items</b></p><ul>"
           "<li>Template, enchantment template</li>"
           "<li>Loot, disenchant, prospecting, milling</li>"
           "</ul>"
           "<p><b>Gameobjects</b></p><ul>"
           "<li>Template with embedded SmartAI tab, quest items, loot, spawn</li>"
           "</ul>"
           "<p><b>Quests</b></p><ul>"
           "<li>Template, template locale, offer reward, request items</li>"
           "<li>Creature and gameobject queststarter / questender</li>"
           "</ul>"
           "<p><b>Loot, gossip, text, and utilities</b></p><ul>"
           "<li>Other loots: reference, spell, fishing, mail</li>"
           "<li>Gossip menu and gossip menu option</li>"
           "<li>Other texts: SkyFire strings, NPC text, page text</li>"
           "<li>Conditions editor, spell DBC overrides, game teleports</li>"
           "<li>Standalone SmartAI script editor (Open waypoints for WP_START paths)</li>"
           "</ul>"
           "<p><b>Waypoints</b></p><ul>"
           "<li><code>waypoint_data</code> paths linked from creature addon <code>path_id</code></li>"
           "<li><code>waypoints</code> SmartAI paths used by WP_START</li>"
           "<li><code>waypoint_scripts</code> commands referenced by waypoint_data.action</li>"
           "</ul>"
           "<b>Planned</b><ul>"
           "<li>Quest POI editors (<code>quest_poi</code> / <code>quest_poi_points</code>)</li>"
           "<li>Locale editors for NPC text, page text, and gossip options</li>"
           "<li>Additional spell tables (proc, scripts, area, ranks, linked spells)</li>"
           "<li>Spell effect DBC overrides (<code>spelleffect_dbc</code>)</li>"
           "<li>Standalone conditions browsing beyond creature entry filter</li>"
           "<li>Auth / characters database support (optional second connection)</li>"
           "</ul>"
           "<p><i>Not applicable on SkyFire 5.4.8:</i> broadcast text, quest/gameobject template addon tables.</p>"),
        this);
    features->setWordWrap(true);
    features->setTextFormat(Qt::RichText);
    features->setOpenExternalLinks(false);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addWidget(intro);
    layout->addWidget(features);
    layout->addStretch();
}