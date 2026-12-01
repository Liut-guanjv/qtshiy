#pragma once

#include <QString>

/**
 * 数据库连接参数：优先读 exe 同目录的 db.ini，没有就用 config.h 里的默认值。
 * 第一次连接 MySQL 失败时，程序会弹「数据库连接」对话框，填好点保存就写回 db.ini。
 */
struct DbSettings
{
    QString driver = QStringLiteral("QMYSQL");     // QMYSQL 或 QSQLITE
    QString host = QStringLiteral("127.0.0.1");
    int port = 3306;
    QString database = QStringLiteral("hospital");
    QString user = QStringLiteral("root");
    QString password;
    QString sqliteFile = QStringLiteral("hospital.db");

    bool isSqlite() const { return driver.compare(QStringLiteral("QSQLITE"), Qt::CaseInsensitive) == 0; }

    /** 读 exe 同目录 db.ini；不存在则返回默认值（MySQL） */
    static DbSettings load();
    bool save() const;

    static QString iniPath();
};
