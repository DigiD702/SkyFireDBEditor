#include "DatabaseRow.h"

void DatabaseRow::insert(const QString& key, const QVariant& value)
{
    if (!_values.contains(key))
        _columnOrder.append(key);
    _values.insert(key, value);
}

void DatabaseRow::remove(const QString& key)
{
    if (!_values.remove(key))
        return;

    for (int index = 0; index < _columnOrder.size(); ++index)
    {
        if (_columnOrder.at(index) == key)
        {
            _columnOrder.removeAt(index);
            break;
        }
    }
}

QVariant DatabaseRow::value(const QString& key) const
{
    return _values.value(key);
}

bool DatabaseRow::contains(const QString& key) const
{
    return _values.contains(key);
}

