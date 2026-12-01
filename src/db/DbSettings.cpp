#include "db/DbSettings.h"
#include "config.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>

QString DbSettings::iniPath()
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("db.ini"));
}

DbSettings DbSettings::load()
{
    DbSettings s;
    s.driver = cfg::DB_DRIVER;
    s.host = cfg::MYSQL_HOST;
    s.port = cfg::MYSQL_PORT;
    s.database = cfg::MYSQL_DB;
    s.user = cfg::MYSQL_USER;
    s.password = cfg::MYSQL_PASS;
    s.sqliteFile = cfg::SQLITE_FILE;

    const QString path = iniPath();
    if (!QFile::exists(path)) {
        return s;
    }

    QSettings ini(path, QSettings::IniFormat);
    s.driver = ini.value(QStringLiteral("db/driver"), s.driver).toString();
    s.host = ini.value(QStringLiteral("db/host"), s.host).toString();
    s.port = ini.value(QStringLiteral("db/port"), s.port).toInt();
    s.database = ini.value(QStringLiteral("db/database"), s.database).toString();
    s.user = ini.value(QStringLiteral("db/user"), s.user).toString();
    s.password = ini.value(QStringLiteral("db/password"), s.password).toString();
    s.sqliteFile = ini.value(QStringLiteral("db/sqliteFile"), s.sqliteFile).toString();
    return s;
}

bool DbSettings::save() const
{
    QSettings ini(iniPath(), QSettings::IniFormat);
    ini.setValue(QStringLiteral("db/driver"), driver);
    ini.setValue(QStringLiteral("db/host"), host);
    ini.setValue(QStringLiteral("db/port"), port);
    ini.setValue(QStringLiteral("db/database"), database);
    ini.setValue(QStringLiteral("db/user"), user);
    ini.setValue(QStringLiteral("db/password"), password);
    ini.setValue(QStringLiteral("db/sqliteFile"), sqliteFile);
    ini.sync();
    return ini.status() == QSettings::NoError;
}
