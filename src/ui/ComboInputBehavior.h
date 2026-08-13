#pragma once

#include <QComboBox>
#include <QEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QObject>

class ComboClickOpenGuard final : public QObject
{
public:
    explicit ComboClickOpenGuard(QComboBox* combo)
        : QObject(combo)
        , _combo(combo)
    {
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() != QEvent::MouseButtonPress || !_combo)
            return QObject::eventFilter(watched, event);

        const auto* mouseEvent = static_cast<QMouseEvent*>(event);
        if (mouseEvent->button() != Qt::LeftButton)
            return QObject::eventFilter(watched, event);

        if (watched == _combo)
        {
            _combo->setFocus(Qt::MouseFocusReason);
            _combo->showPopup();
            return true;
        }

        if (auto* lineEdit = qobject_cast<QLineEdit*>(watched))
        {
            for (QWidget* parent = lineEdit->parentWidget(); parent; parent = parent->parentWidget())
            {
                if (parent == _combo)
                {
                    _combo->setFocus(Qt::MouseFocusReason);
                    _combo->showPopup();
                    return true;
                }
            }
        }

        return QObject::eventFilter(watched, event);
    }

private:
    QComboBox* _combo = nullptr;
};

inline void installComboClickToOpen(QComboBox* combo)
{
    if (!combo || combo->property("_comboClickToOpenInstalled").toBool())
        return;

    combo->setProperty("_comboClickToOpenInstalled", true);
    auto* guard = new ComboClickOpenGuard(combo);
    combo->installEventFilter(guard);

    if (QLineEdit* lineEdit = combo->lineEdit())
        lineEdit->installEventFilter(guard);
}
