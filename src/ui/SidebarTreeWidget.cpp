#include "SidebarTreeWidget.h"

#include <QMouseEvent>
#include <QTreeWidgetItem>

SidebarTreeWidget::SidebarTreeWidget(QWidget* parent)
    : QTreeWidget(parent)
{
    setAnimated(false);
}

void SidebarTreeWidget::markAsCategory(QTreeWidgetItem* item)
{
    if (!item)
        return;

    item->setData(0, CategoryItemRole, true);
    item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
}

bool SidebarTreeWidget::isCategoryItem(QTreeWidgetItem* item) const
{
    return item && item->data(0, CategoryItemRole).toBool();
}

void SidebarTreeWidget::toggleCategoryItem(QTreeWidgetItem* item)
{
    if (!isCategoryItem(item))
        return;

    item->setExpanded(!item->isExpanded());
}

void SidebarTreeWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        const QPoint viewportPos = viewport()->mapFromGlobal(event->globalPosition().toPoint());
        if (QTreeWidgetItem* item = itemAt(viewportPos))
        {
            if (isCategoryItem(item))
            {
                toggleCategoryItem(item);
                setCurrentItem(item);
                event->accept();
                return;
            }
        }
    }

    QTreeWidget::mousePressEvent(event);
}

void SidebarTreeWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    const QPoint viewportPos = viewport()->mapFromGlobal(event->globalPosition().toPoint());
    if (QTreeWidgetItem* item = itemAt(viewportPos))
    {
        if (isCategoryItem(item))
        {
            event->accept();
            return;
        }
    }

    QTreeWidget::mouseDoubleClickEvent(event);
}
