#include "ApplicationSettings.h"

#include <QSettings>

ApplicationSettings::ApplicationSettings(QObject* parent)
    : QObject(parent)
{
}

void ApplicationSettings::saveProfile(const QString& profileName, const DatabaseCredentials& credentials)
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("profiles/%1").arg(profileName));
    settings.setValue(QStringLiteral("host"), credentials.host);
    settings.setValue(QStringLiteral("port"), credentials.port);
    settings.setValue(QStringLiteral("user"), credentials.user);
    settings.setValue(QStringLiteral("database"), credentials.database);
    settings.endGroup();
    setLastProfile(profileName);
}

DatabaseCredentials ApplicationSettings::loadProfile(const QString& profileName) const
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("profiles/%1").arg(profileName));
    DatabaseCredentials credentials;
    credentials.host = settings.value(QStringLiteral("host"), credentials.host).toString();
    credentials.port = static_cast<quint16>(settings.value(QStringLiteral("port"), credentials.port).toUInt());
    credentials.user = settings.value(QStringLiteral("user"), credentials.user).toString();
    credentials.database = settings.value(QStringLiteral("database"), credentials.database).toString();
    settings.endGroup();
    return credentials;
}

QStringList ApplicationSettings::profileNames() const
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("profiles"));
    QStringList names = settings.childGroups();
    settings.endGroup();
    names.sort(Qt::CaseInsensitive);
    return names;
}

void ApplicationSettings::removeProfile(const QString& profileName)
{
    QSettings settings;
    settings.remove(QStringLiteral("profiles/%1").arg(profileName));
}

QString ApplicationSettings::lastProfile() const
{
    QSettings settings;
    return settings.value(QStringLiteral("lastProfile")).toString();
}

void ApplicationSettings::setLastProfile(const QString& profileName)
{
    QSettings settings;
    settings.setValue(QStringLiteral("lastProfile"), profileName);
}

QString ApplicationSettings::profileKey(const QString& profileName, const QString& field)
{
    return QStringLiteral("profiles/%1/%2").arg(profileName, field);
}
