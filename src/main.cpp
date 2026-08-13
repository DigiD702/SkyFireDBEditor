#include "ui/MainWindow.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("SkyFireDBEditor"));
    QApplication::setOrganizationName(QStringLiteral("ProjectSkyFire"));
    QApplication::setApplicationVersion(QStringLiteral("0.2.5"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/app_icon.png")));

    ApplicationSettings settings;
    MainWindow window(&settings);
    window.setWindowIcon(QIcon(QStringLiteral(":/app_icon.png")));
    window.show();

    return QApplication::exec();
}
