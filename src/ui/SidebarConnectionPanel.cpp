#include "SidebarConnectionPanel.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>

SidebarConnectionPanel::SidebarConnectionPanel(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("sidebarConnectionPanel"));

    _logoLabel = new QLabel(this);
    _logoLabel->setPixmap(QPixmap(QStringLiteral(":/app_icon.png")).scaled(
        40,
        40,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation));
    _logoLabel->setFixedSize(44, 44);
    _logoLabel->setAlignment(Qt::AlignCenter);

    _userLabel = new QLabel(this);
    _hostLabel = new QLabel(this);
    _databaseLabel = new QLabel(this);
    _statusDot = new QLabel(this);
    _statusLabel = new QLabel(this);

    QFont userFont = _userLabel->font();
    userFont.setBold(true);
    _userLabel->setFont(userFont);

    QFont hostFont = _hostLabel->font();
    hostFont.setBold(true);
    hostFont.setPointSizeF(hostFont.pointSizeF() + 1.0);
    _hostLabel->setFont(hostFont);

    QFont databaseFont = _databaseLabel->font();
    databaseFont.setItalic(true);
    _databaseLabel->setFont(databaseFont);

    _statusDot->setFixedSize(8, 8);
    _statusDot->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    auto* statusRow = new QHBoxLayout;
    statusRow->setContentsMargins(0, 0, 0, 0);
    statusRow->setSpacing(6);
    statusRow->addWidget(_statusDot, 0, Qt::AlignVCenter);
    statusRow->addWidget(_statusLabel, 1, Qt::AlignVCenter);

    auto* textColumn = new QVBoxLayout;
    textColumn->setContentsMargins(0, 0, 0, 0);
    textColumn->setSpacing(2);
    textColumn->addWidget(_userLabel);
    textColumn->addWidget(_hostLabel);
    textColumn->addWidget(_databaseLabel);
    textColumn->addLayout(statusRow);

    auto* rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(10, 10, 10, 10);
    rootLayout->setSpacing(10);
    rootLayout->addWidget(_logoLabel, 0, Qt::AlignTop);
    rootLayout->addLayout(textColumn, 1);

    setStyleSheet(QStringLiteral(
        "#sidebarConnectionPanel {"
        "  border-bottom: 1px solid palette(mid);"
        "}"
        "#sidebarConnectionPanel QLabel {"
        "  background: transparent;"
        "}"));

    setDisconnected();
}

void SidebarConnectionPanel::setConnected(const DatabaseCredentials& credentials)
{
    _userLabel->setText(credentials.user);
    _hostLabel->setText(QStringLiteral("%1:%2").arg(credentials.host).arg(credentials.port));
    _databaseLabel->setText(credentials.database);
    _statusLabel->setText(tr("Connected"));
    applyStatusStyle(true);
}

void SidebarConnectionPanel::setDisconnected()
{
    _userLabel->setText(QStringLiteral("—"));
    _hostLabel->setText(tr("Not connected"));
    _databaseLabel->clear();
    _statusLabel->setText(tr("Disconnected"));
    applyStatusStyle(false);
}

void SidebarConnectionPanel::applyStatusStyle(bool connected)
{
    const QString color = connected ? QStringLiteral("#55dd55") : QStringLiteral("#888888");
    _statusDot->setStyleSheet(QStringLiteral("background: %1; border-radius: 4px;").arg(color));
}
