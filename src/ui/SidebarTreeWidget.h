#ifndef SKYFIRE_DB_EDITOR_SIDEBAR_TREE_WIDGET_H
#define SKYFIRE_DB_EDITOR_SIDEBAR_TREE_WIDGET_H

#include <QTreeWidget>

class SidebarTreeWidget : public QTreeWidget
{
    Q_OBJECT

public:
    static constexpr int CategoryItemRole = Qt::UserRole + 1;

    explicit SidebarTreeWidget(QWidget* parent = nullptr);

    static void markAsCategory(QTreeWidgetItem* item);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    [[nodiscard]] bool isCategoryItem(QTreeWidgetItem* item) const;
    void toggleCategoryItem(QTreeWidgetItem* item);
};

#endif
