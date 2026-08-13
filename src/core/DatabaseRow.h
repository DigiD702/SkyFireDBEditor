#ifndef SKYFIRE_DB_EDITOR_DATABASE_ROW_H
#define SKYFIRE_DB_EDITOR_DATABASE_ROW_H

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariant>

class DatabaseRow
{
public:
    DatabaseRow() = default;

    void insert(const QString& key, const QVariant& value);
    void remove(const QString& key);
    [[nodiscard]] QVariant value(const QString& key) const;
    [[nodiscard]] bool contains(const QString& key) const;
    [[nodiscard]] bool isEmpty() const { return _values.isEmpty(); }
    [[nodiscard]] int size() const { return _values.size(); }

    [[nodiscard]] QStringList keys() const { return _columnOrder; }
    [[nodiscard]] const QStringList& columnOrder() const { return _columnOrder; }

    [[nodiscard]] auto constBegin() const { return _values.constBegin(); }
    [[nodiscard]] auto constEnd() const { return _values.constEnd(); }
    [[nodiscard]] auto begin() { return _values.begin(); }
    [[nodiscard]] auto end() { return _values.end(); }

private:
    QStringList _columnOrder;
    QHash<QString, QVariant> _values;
};

#endif

