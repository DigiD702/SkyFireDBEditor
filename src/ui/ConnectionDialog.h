#ifndef SKYFIRE_DB_EDITOR_CONNECTION_DIALOG_H
#define SKYFIRE_DB_EDITOR_CONNECTION_DIALOG_H

#include "core/ApplicationSettings.h"
#include "core/DatabaseConnection.h"

#include <QDialog>

class QComboBox;
class QLineEdit;
class QPushButton;
class QSpinBox;

class ConnectionDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ConnectionDialog(ApplicationSettings* settings, DatabaseConnection* connection, QWidget* parent = nullptr);

    [[nodiscard]] DatabaseCredentials credentials() const;

private slots:
    void onProfileChanged(int index);
    void onSaveProfileClicked();
    void onDeleteProfileClicked();
    void onTestConnectionClicked();
    void onAcceptConnection();

private:
    void loadProfiles();
    void populateFromCredentials(const DatabaseCredentials& credentials);
    void setStatusMessage(const QString& message, bool isError = false);

    ApplicationSettings* _settings;
    DatabaseConnection* _connection;
    QComboBox* _profiles;
    QLineEdit* _host;
    QSpinBox* _port;
    QLineEdit* _user;
    QLineEdit* _password;
    QLineEdit* _database;
    QLineEdit* _profileName;
    QPushButton* _testButton;
};

#endif
