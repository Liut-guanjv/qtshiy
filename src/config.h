#pragma once

#include <QString>

/**
 * 全局配置：数据库连接、学生信息、演示账号。
 * 换 MySQL 只需要把 DB_DRIVER 改成 "QMYSQL"，并填好下面的连接参数。
 */
namespace cfg {

inline const QString APP_TITLE = QStringLiteral("医院诊疗系统 · 用户信息管理");

// ---- 必须改成你自己的信息（实验要求在界面上显示学号姓名）----
inline const QString STUDENT_NO   = QStringLiteral("2023000000");
inline const QString STUDENT_NAME = QStringLiteral("你的姓名");

// ---- 数据库：默认连本机 MySQL（填好密码即可）；想免安装演示就改成 QSQLITE ----
// 程序启动连不上时会弹出「数据库连接」对话框，填完密码点保存会写进 exe 同目录的 db.ini，
// 之后每次启动都直接按 db.ini 连接，不再询问。
inline const QString DB_DRIVER = QStringLiteral("QMYSQL");

// SQLite：数据库文件放在 exe 同目录，首次运行自动建表并写入演示数据
inline const QString SQLITE_FILE = QStringLiteral("hospital.db");

// MySQL
inline const QString MYSQL_HOST = QStringLiteral("127.0.0.1");
inline const int     MYSQL_PORT = 3306;
inline const QString MYSQL_DB   = QStringLiteral("hospital");
inline const QString MYSQL_USER = QStringLiteral("root");
inline const QString MYSQL_PASS = QString();

// 演示账号（首次建库时写入 users 表）
inline const QString DEMO_USER = QStringLiteral("admin");
inline const QString DEMO_PASS = QStringLiteral("123456");

// 满减之类的业务常量留空即可
} // namespace cfg
