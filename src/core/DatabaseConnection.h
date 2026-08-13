#ifndef SKYFIRE_DB_EDITOR_DATABASE_CONNECTION_H
#define SKYFIRE_DB_EDITOR_DATABASE_CONNECTION_H

#include "DatabaseRow.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>
#include <memory>

struct DatabaseCredentials
{
    QString host = QStringLiteral("127.0.0.1");
    quint16 port = 3306;
    QString user = QStringLiteral("root");
    QString password;
    QString database = QStringLiteral("world");
};

using DatabaseResult = QVector<DatabaseRow>;

class DatabaseConnection : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseConnection(QObject* parent = nullptr);
    ~DatabaseConnection() override;

    bool connect(const DatabaseCredentials& credentials, QString* errorMessage = nullptr);
    void disconnect();
    [[nodiscard]] bool isConnected() const;

    [[nodiscard]] DatabaseResult query(
        const QString& sql,
        QString* errorMessage = nullptr,
        QStringList* columnOrder = nullptr) const;
    bool execute(const QString& sql, QString* errorMessage = nullptr) const;

    [[nodiscard]] QString escapeString(const QString& value) const;
    [[nodiscard]] DatabaseCredentials credentials() const { return _credentials; }

private:
    struct MySqlHandle;
    std::unique_ptr<MySqlHandle> _mysql;
    DatabaseCredentials _credentials;
};

#endif
