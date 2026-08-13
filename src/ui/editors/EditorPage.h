#ifndef SKYFIRE_DB_EDITOR_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_EDITOR_PAGE_H

#include "core/EntityContextKind.h"

#include <QWidget>
#include <QVariantMap>

class DatabaseConnection;
class SqlOutputWidget;

class EditorPage : public QWidget
{
    Q_OBJECT

public:
    explicit EditorPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent = nullptr);

    [[nodiscard]] virtual QString editorId() const = 0;
    [[nodiscard]] virtual QString editorTitle() const = 0;
    [[nodiscard]] virtual bool hasUnsavedChanges() const { return false; }

    virtual void reload() {}
    virtual void applyNavigationContext(const QVariantMap& context) { Q_UNUSED(context); }

    [[nodiscard]] virtual EntityContextKind sharedEntityContextKind() const { return EntityContextKind::None; }
    [[nodiscard]] virtual QString currentSharedEntityEntry() const { return {}; }

signals:
    void statusMessage(const QString& message);
    void unsavedChangesChanged(bool hasChanges);
    void navigationRequested(const QString& editorId, const QVariantMap& context);
    void activeEntityEntryChanged(EntityContextKind kind, const QString& entry);

protected:
    DatabaseConnection* connection() const { return _connection; }
    SqlOutputWidget* sqlOutput() const { return _sqlOutput; }

private:
    DatabaseConnection* _connection;
    SqlOutputWidget* _sqlOutput;
};

#endif
