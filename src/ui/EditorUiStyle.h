#pragma once

#include <QColor>
#include <QLabel>
#include <QPalette>

namespace EditorUiStyle
{
inline void applySecondaryCaptionStyle(QLabel* label)
{
    QPalette palette = label->palette();
    palette.setColor(QPalette::WindowText, QColor(0xB8, 0xD8, 0xFF));
    label->setPalette(palette);
}
} // namespace EditorUiStyle
