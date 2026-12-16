#include "DatabaseConnection.h"

#include <mysql.h>

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>

struct DatabaseConnection::MySqlHandle
{
    MYSQL* connection = nullptr;
};

DatabaseConnection::DatabaseConnection(QObject* parent)
    : QObject(parent)
    , _mysql(std::make_unique<MySqlHandle>())
{
}

DatabaseConnection::~DatabaseConnection()
{
    disconnect();
}

bool DatabaseConnection::connect(const DatabaseCredentials& credentials, QString* errorMessage)
{
    disconnect();

    _mysql->connection = mysql_init(nullptr);
    if (!_mysql->connection)
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Failed to initialize MySQL client.");
        return false;
    }

    unsigned int timeout = 10;
    mysql_options(_mysql->connection, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);

    // MySQL 9+ client libraries ship mysql_native_password (and other auth methods)
    // as loadable plugins. Point libmysql at the plugin folder we deploy next to the
    // executable so accounts using those auth methods can still log in.
    const QByteArray pluginDir = QDir::toNativeSeparators(
        QCoreApplication::applicationDirPath() + QStringLiteral("/plugin")).toLocal8Bit();
    mysql_options(_mysql->connection, MYSQL_PLUGIN_DIR, pluginDir.constData());

    if (!mysql_real_connect(
            _mysql->connection,
            credentials.host.toUtf8().constData(),
            credentials.user.toUtf8().constData(),
            credentials.password.toUtf8().constData(),
            credentials.database.toUtf8().constData(),
            credentials.port,
            nullptr,
            0))
    {
        if (errorMessage)
            *errorMessage = QString::fromUtf8(mysql_error(_mysql->connection));
        mysql_close(_mysql->connection);
        _mysql->connection = nullptr;
        return false;
    }

    mysql_set_character_set(_mysql->connection, "utf8mb4");
    _credentials = credentials;
    return true;
}

void DatabaseConnection::disconnect()
{
    if (_mysql->connection)
    {
        mysql_close(_mysql->connection);
        _mysql->connection = nullptr;
    }
}

bool DatabaseConnection::isConnected() const
{
    return _mysql->connection != nullptr;
}

DatabaseResult DatabaseConnection::query(const QString& sql, QString* errorMessage, QStringList* columnOrder) const
{
    DatabaseResult result;
    if (!isConnected())
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Not connected to a database.");
        return result;
    }

    if (mysql_query(_mysql->connection, sql.toUtf8().constData()) != 0)
    {
        if (errorMessage)
            *errorMessage = QString::fromUtf8(mysql_error(_mysql->connection));
        return result;
    }

    MYSQL_RES* mysqlResult = mysql_store_result(_mysql->connection);
    if (!mysqlResult)
        return result;

    const int fieldCount = mysql_num_fields(mysqlResult);
    MYSQL_FIELD* fields = mysql_fetch_fields(mysqlResult);

    if (columnOrder)
    {
        columnOrder->clear();
        columnOrder->reserve(fieldCount);
        for (int i = 0; i < fieldCount; ++i)
            columnOrder->append(QString::fromUtf8(fields[i].name));
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(mysqlResult)))
    {
        unsigned long* lengths = mysql_fetch_lengths(mysqlResult);
        DatabaseRow mappedRow;

        for (int i = 0; i < fieldCount; ++i)
        {
            const QString fieldName = QString::fromUtf8(fields[i].name);
            if (!row[i])
            {
                mappedRow.insert(fieldName, QVariant());
                continue;
            }

            const QString value = QString::fromUtf8(row[i], static_cast<int>(lengths[i]));
            if (fields[i].type == MYSQL_TYPE_FLOAT || fields[i].type == MYSQL_TYPE_DOUBLE)
                mappedRow.insert(fieldName, value.toDouble());
            else if (fields[i].type == MYSQL_TYPE_DECIMAL || fields[i].type == MYSQL_TYPE_NEWDECIMAL)
                mappedRow.insert(fieldName, value);
            else if (fields[i].type == MYSQL_TYPE_TINY || fields[i].type == MYSQL_TYPE_SHORT
                || fields[i].type == MYSQL_TYPE_LONG || fields[i].type == MYSQL_TYPE_LONGLONG
                || fields[i].type == MYSQL_TYPE_INT24)
                mappedRow.insert(fieldName, value.toLongLong());
            else
                mappedRow.insert(fieldName, value);
        }

        result.push_back(mappedRow);
    }

    mysql_free_result(mysqlResult);
    return result;
}

bool DatabaseConnection::execute(const QString& sql, QString* errorMessage) const
{
    if (!isConnected())
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Not connected to a database.");
        return false;
    }

    if (mysql_query(_mysql->connection, sql.toUtf8().constData()) != 0)
    {
        if (errorMessage)
            *errorMessage = QString::fromUtf8(mysql_error(_mysql->connection));
        return false;
    }

    return true;
}

QString DatabaseConnection::escapeString(const QString& value) const
{
    if (!isConnected() || value.isEmpty())
        return value;

    QByteArray buffer;
    buffer.resize(value.toUtf8().size() * 2 + 1);
    const unsigned long length = mysql_real_escape_string(
        _mysql->connection,
        buffer.data(),
        value.toUtf8().constData(),
        static_cast<unsigned long>(value.toUtf8().size()));
    buffer.resize(static_cast<int>(length));
    return QString::fromUtf8(buffer);
}
