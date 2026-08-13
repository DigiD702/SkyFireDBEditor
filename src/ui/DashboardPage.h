#ifndef SKYFIRE_DB_EDITOR_DASHBOARD_PAGE_H
#define SKYFIRE_DB_EDITOR_DASHBOARD_PAGE_H

#include "ui/editors/EditorPage.h"

class DashboardPage : public EditorPage
{
    Q_OBJECT

public:
    explicit DashboardPage(DatabaseConnection* connection, SqlOutputWidget* sqlOutput, QWidget* parent = nullptr);

    [[nodiscard]] QString editorId() const override { return QStringLiteral("dashboard"); }
    [[nodiscard]] QString editorTitle() const override { return tr("Dashboard"); }
};

#endif
