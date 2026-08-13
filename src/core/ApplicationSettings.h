#ifndef SKYFIRE_DB_EDITOR_APPLICATION_SETTINGS_H
#define SKYFIRE_DB_EDITOR_APPLICATION_SETTINGS_H

#include "DatabaseConnection.h"

#include <QObject>
#include <QStringList>

class ApplicationSettings : public QObject
{
    Q_OBJECT

public:
    explicit ApplicationSettings(QObject* parent = nullptr);

    void saveProfile(const QString& profileName, const DatabaseCredentials& credentials);
    [[nodiscard]] DatabaseCredentials loadProfile(const QString& profileName) const;
    [[nodiscard]] QStringList profileNames() const;
    void removeProfile(const QString& profileName);
    [[nodiscard]] QString lastProfile() const;
    void setLastProfile(const QString& profileName);

private:
    static QString profileKey(const QString& profileName, const QString& field);
};

#endif
