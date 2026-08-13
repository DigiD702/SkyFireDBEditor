#pragma once

#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QFocusEvent>
#include <QLineEdit>
#include <QObject>
#include <QTimer>
#include <QWidget>
#include <QWheelEvent>

namespace WheelInputGuardDetail
{
inline int& wheelFocusSuppressCount()
{
    static int count = 0;
    return count;
}

inline bool isComboLineEdit(const QLineEdit* lineEdit)
{
    if (!lineEdit)
        return false;

    for (const QWidget* parent = lineEdit->parentWidget(); parent; parent = parent->parentWidget())
    {
        if (qobject_cast<const QComboBox*>(parent))
            return true;
    }

    return false;
}

inline bool isGuardedInput(QWidget* widget)
{
    if (!widget)
        return false;

    if (qobject_cast<QAbstractSpinBox*>(widget) || qobject_cast<QComboBox*>(widget))
        return true;

    if (auto* lineEdit = qobject_cast<QLineEdit*>(widget))
        return isComboLineEdit(lineEdit);

    return false;
}

inline QAbstractScrollArea* findScrollAreaAncestor(QWidget* widget)
{
    for (QWidget* parent = widget ? widget->parentWidget() : nullptr; parent; parent = parent->parentWidget())
    {
        if (auto* scrollArea = qobject_cast<QAbstractScrollArea*>(parent))
            return scrollArea;
    }

    return nullptr;
}

inline void forwardWheelEvent(QWidget* widget, QWheelEvent* wheelEvent)
{
    if (QAbstractScrollArea* scrollArea = findScrollAreaAncestor(widget))
    {
        QWheelEvent redirected(
            wheelEvent->position(),
            wheelEvent->globalPosition(),
            wheelEvent->pixelDelta(),
            wheelEvent->angleDelta(),
            wheelEvent->buttons(),
            wheelEvent->modifiers(),
            wheelEvent->phase(),
            wheelEvent->inverted(),
            wheelEvent->source());
        QCoreApplication::sendEvent(scrollArea->viewport(), &redirected);
        return;
    }

    if (QWidget* parent = widget ? widget->parentWidget() : nullptr)
        QCoreApplication::sendEvent(parent, wheelEvent);
}
} // namespace WheelInputGuardDetail

class WheelInputGuard final : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        auto* widget = qobject_cast<QWidget*>(watched);
        if (!widget || !WheelInputGuardDetail::isGuardedInput(widget))
            return QObject::eventFilter(watched, event);

        if (event->type() == QEvent::Wheel)
        {
            ++WheelInputGuardDetail::wheelFocusSuppressCount();
            WheelInputGuardDetail::forwardWheelEvent(widget, static_cast<QWheelEvent*>(event));
            QTimer::singleShot(0, qApp, []()
            {
                if (WheelInputGuardDetail::wheelFocusSuppressCount() > 0)
                    --WheelInputGuardDetail::wheelFocusSuppressCount();
            });
            return true;
        }

        if (event->type() == QEvent::FocusIn && WheelInputGuardDetail::wheelFocusSuppressCount() > 0)
        {
            const auto* focusEvent = static_cast<QFocusEvent*>(event);
            if (focusEvent->reason() == Qt::MouseFocusReason)
                return true;
        }

        return QObject::eventFilter(watched, event);
    }
};

inline void installWheelInputGuard(QWidget* widget)
{
    if (!widget)
        return;

    widget->setFocusPolicy(Qt::ClickFocus);
    widget->setAttribute(Qt::WA_Hover, false);
    widget->installEventFilter(new WheelInputGuard(widget));

    if (auto* combo = qobject_cast<QComboBox*>(widget))
    {
        if (QLineEdit* lineEdit = combo->lineEdit())
        {
            lineEdit->setFocusPolicy(Qt::ClickFocus);
            lineEdit->setAttribute(Qt::WA_Hover, false);
            lineEdit->installEventFilter(new WheelInputGuard(lineEdit));
        }
    }
}

inline void installWheelInputGuardDeep(QWidget* root)
{
    if (!root)
        return;

    const auto guardedWidgets = root->findChildren<QWidget*>();
    for (QWidget* widget : guardedWidgets)
    {
        if (WheelInputGuardDetail::isGuardedInput(widget))
            installWheelInputGuard(widget);
    }
}
