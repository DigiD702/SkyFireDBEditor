#ifndef SKYFIRE_DB_EDITOR_UNUSED_GUID_SEARCH_PAGE_H
#define SKYFIRE_DB_EDITOR_UNUSED_GUID_SEARCH_PAGE_H

#include "core/UnusedGuidFinder.h"
#include "ui/editors/EditorPage.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QSpinBox;

class UnusedGuidSearchPage : public EditorPage
{
    Q_OBJECT

public:
    explicit UnusedGuidSearchPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent = nullptr);

    [[nodiscard]] QString editorId() const override { return QStringLiteral("guid_search"); }
    [[nodiscard]] QString editorTitle() const override { return tr("GUID Search"); }

public slots:
    void reload() override;
    void applyNavigationContext(const QVariantMap& context) override;

private slots:
    void onTableChanged(int index);
    void onSearchClicked();
    void onCopyResults();

private:
    void refreshStats();
    void setSpawnTable(SpawnGuidTable table);
    [[nodiscard]] SpawnGuidTable currentTable() const;
    void displayResults(const QVector<quint32>& guids);

    QComboBox* _tableInput;
    QSpinBox* _startGuidInput;
    QSpinBox* _countInput;
    QCheckBox* _fillGapsInput;
    QCheckBox* _strictCheckInput;
    QLabel* _statsLabel;
    QListWidget* _results;
    QLabel* _summaryLabel;
};

#endif
