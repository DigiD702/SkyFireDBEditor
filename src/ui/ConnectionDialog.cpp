#include "ConnectionDialog.h"

#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

ConnectionDialog::ConnectionDialog(ApplicationSettings* settings, DatabaseConnection* connection, QWidget* parent)
    : QDialog(parent)
    , _settings(settings)
    , _connection(connection)
    , _profiles(new QComboBox(this))
    , _host(new QLineEdit(this))
    , _port(new QSpinBox(this))
    , _user(new QLineEdit(this))
    , _password(new QLineEdit(this))
    , _database(new QLineEdit(this))
    , _profileName(new QLineEdit(this))
    , _testButton(new QPushButton(tr("Test connection"), this))
{
    setWindowTitle(tr("Connect to SkyFire Database"));
    setModal(true);
    resize(520, 360);

    _port->setRange(1, 65535);
    _port->setValue(3306);
    _password->setEchoMode(QLineEdit::Password);

    auto* profileRow = new QHBoxLayout;
    profileRow->addWidget(_profiles, 1);
    auto* saveProfileButton = new QPushButton(tr("Save profile"), this);
    auto* deleteProfileButton = new QPushButton(tr("Delete profile"), this);
    profileRow->addWidget(saveProfileButton);
    profileRow->addWidget(deleteProfileButton);

    auto* profileGroup = new QGroupBox(tr("Saved profiles"), this);
    auto* profileLayout = new QVBoxLayout(profileGroup);
    profileLayout->addLayout(profileRow);
    profileLayout->addWidget(new QLabel(tr("Profile name"), this));
    profileLayout->addWidget(_profileName);

    auto* form = new QFormLayout;
    form->addRow(tr("Host"), _host);
    form->addRow(tr("Port"), _port);
    form->addRow(tr("User"), _user);
    form->addRow(tr("Password"), _password);
    form->addRow(tr("Database"), _database);

    auto* connectionGroup = new QGroupBox(tr("Connection"), this);
    connectionGroup->setLayout(form);

    auto* buttonBox = new QHBoxLayout;
    buttonBox->addWidget(_testButton);
    buttonBox->addStretch();
    auto* connectButton = new QPushButton(tr("Connect"), this);
    auto* cancelButton = new QPushButton(tr("Cancel"), this);
    buttonBox->addWidget(connectButton);
    buttonBox->addWidget(cancelButton);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(profileGroup);
    layout->addWidget(connectionGroup);
    layout->addLayout(buttonBox);

    connect(_profiles, qOverload<int>(&QComboBox::currentIndexChanged), this, &ConnectionDialog::onProfileChanged);
    connect(saveProfileButton, &QPushButton::clicked, this, &ConnectionDialog::onSaveProfileClicked);
    connect(deleteProfileButton, &QPushButton::clicked, this, &ConnectionDialog::onDeleteProfileClicked);
    connect(_testButton, &QPushButton::clicked, this, &ConnectionDialog::onTestConnectionClicked);
    connect(connectButton, &QPushButton::clicked, this, &ConnectionDialog::onAcceptConnection);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

    loadProfiles();
}

DatabaseCredentials ConnectionDialog::credentials() const
{
    DatabaseCredentials credentials;
    credentials.host = _host->text().trimmed();
    credentials.port = static_cast<quint16>(_port->value());
    credentials.user = _user->text();
    credentials.password = _password->text();
    credentials.database = _database->text().trimmed();
    return credentials;
}

void ConnectionDialog::loadProfiles()
{
    _profiles->clear();
    _profiles->addItem(tr("(manual connection)"), QString());

    for (const QString& profileName : _settings->profileNames())
        _profiles->addItem(profileName, profileName);

    const QString lastProfile = _settings->lastProfile();
    const int index = _profiles->findData(lastProfile);
    if (index >= 0)
        _profiles->setCurrentIndex(index);
    else
        populateFromCredentials(DatabaseCredentials());
}

void ConnectionDialog::populateFromCredentials(const DatabaseCredentials& credentials)
{
    _host->setText(credentials.host);
    _port->setValue(credentials.port);
    _user->setText(credentials.user);
    _password->clear();
    _database->setText(credentials.database);
}

void ConnectionDialog::setStatusMessage(const QString& message, bool isError)
{
    if (isError)
        QMessageBox::critical(this, tr("Connection"), message);
    else
        QMessageBox::information(this, tr("Connection"), message);
}

void ConnectionDialog::onProfileChanged(int index)
{
    const QString profileName = _profiles->itemData(index).toString();
    _profileName->setText(profileName);
    if (profileName.isEmpty())
        return;

    populateFromCredentials(_settings->loadProfile(profileName));
}

void ConnectionDialog::onSaveProfileClicked()
{
    const QString profileName = _profileName->text().trimmed();
    if (profileName.isEmpty())
    {
        QMessageBox::warning(this, tr("Save profile"), tr("Enter a profile name first."));
        return;
    }

    _settings->saveProfile(profileName, credentials());
    loadProfiles();
    const int index = _profiles->findData(profileName);
    if (index >= 0)
        _profiles->setCurrentIndex(index);
}

void ConnectionDialog::onDeleteProfileClicked()
{
    const QString profileName = _profileName->text().trimmed();
    if (profileName.isEmpty())
        return;

    _settings->removeProfile(profileName);
    loadProfiles();
}

void ConnectionDialog::onTestConnectionClicked()
{
    DatabaseConnection testConnection;
    QString errorMessage;
    if (!testConnection.connect(credentials(), &errorMessage))
    {
        setStatusMessage(errorMessage, true);
        return;
    }

    const DatabaseResult result = testConnection.query(QStringLiteral("SELECT 1"), &errorMessage);
    if (result.isEmpty())
    {
        setStatusMessage(errorMessage.isEmpty() ? tr("Connection test failed.") : errorMessage, true);
        return;
    }

    setStatusMessage(tr("Connection successful."));
}

void ConnectionDialog::onAcceptConnection()
{
    QString errorMessage;
    if (!_connection->connect(credentials(), &errorMessage))
    {
        setStatusMessage(errorMessage, true);
        return;
    }

    const QString profileName = _profileName->text().trimmed();
    if (!profileName.isEmpty())
        _settings->saveProfile(profileName, credentials());

    accept();
}
