#ifndef SKYFIRE_DB_EDITOR_SIDEBAR_CONNECTION_PANEL_H
#define SKYFIRE_DB_EDITOR_SIDEBAR_CONNECTION_PANEL_H

#include "core/DatabaseConnection.h"

#include <QWidget>

class QLabel;

class SidebarConnectionPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SidebarConnectionPanel(QWidget* parent = nullptr);

    void setConnected(const DatabaseCredentials& credentials);
    void setDisconnected();

private:
    void applyStatusStyle(bool connected);

    QLabel* _logoLabel = nullptr;
    QLabel* _userLabel = nullptr;
    QLabel* _hostLabel = nullptr;
    QLabel* _databaseLabel = nullptr;
    QLabel* _statusDot = nullptr;
    QLabel* _statusLabel = nullptr;
};

#endif
