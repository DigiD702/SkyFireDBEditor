#include "SmartScriptComment.h"

#include "SmartAiOptions.h"

namespace
{
QString optionLabel(const QString& group, int value)
{
    const QVector<FieldOption> matches = SmartAiOptions::labelForValue(group, value);
    if (!matches.isEmpty())
        return matches.first().label.section(QStringLiteral(" - "), 1).trimmed();
    return QString::number(value);
}
} // namespace

QString SmartScriptComment::generate(const DatabaseRow& row)
{
    const int eventType = row.value(QStringLiteral("event_type")).toInt();
    const int actionType = row.value(QStringLiteral("action_type")).toInt();
    const int targetType = row.value(QStringLiteral("target_type")).toInt();

    QString comment = QStringLiteral("On %1 - Action: %2 - Target: %3")
        .arg(optionLabel(QStringLiteral("smart_event"), eventType),
            optionLabel(QStringLiteral("smart_action"), actionType),
            optionLabel(QStringLiteral("smart_target"), targetType));

    const int actionParam1 = row.value(QStringLiteral("action_param1")).toInt();
    if (actionType == 11 && actionParam1 > 0)
        comment += QStringLiteral(" (Spell %1)").arg(actionParam1);
    else if (actionType == 12 && actionParam1 > 0)
        comment += QStringLiteral(" (Creature %1)").arg(actionParam1);

    return comment;
}
