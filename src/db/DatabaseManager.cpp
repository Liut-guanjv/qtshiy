#include "db/DatabaseManager.h"
#include "db/DbSettings.h"
#include "config.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager inst;
    return inst;
}

QString DatabaseManager::sqlitePath() const
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(cfg::SQLITE_FILE);
}

bool DatabaseManager::isMySql() const
{
    if (!isOpen()) return false;
    return QSqlDatabase::database(m_connName).driverName().compare(QStringLiteral("QMYSQL"),
                                                                  Qt::CaseInsensitive) == 0;
}

bool DatabaseManager::isOpen() const
{
    return QSqlDatabase::contains(m_connName) && QSqlDatabase::database(m_connName).isOpen();
}

bool DatabaseManager::open()
{
    m_lastError.clear();
    const DbSettings s = DbSettings::load();

    if (QSqlDatabase::contains(QStringLiteral("qt_sql_default_connection"))) {
        QSqlDatabase::removeDatabase(QStringLiteral("qt_sql_default_connection"));
    }

    QSqlDatabase db = QSqlDatabase::addDatabase(s.driver);
    m_connName = db.connectionName(); // 默认连接，QSqlTableModel 才能直接用
    if (!s.isSqlite()) {
        db.setHostName(s.host);
        db.setPort(s.port);
        db.setDatabaseName(s.database);
        db.setUserName(s.user);
        db.setPassword(s.password);
    } else {
        db.setDatabaseName(QDir(QCoreApplication::applicationDirPath()).filePath(s.sqliteFile));
    }

    if (!db.open()) {
        m_lastError = db.lastError().text();
        return false;
    }

    if (s.isSqlite()) {
        QSqlQuery q(db);
        q.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
    }

    return createTables() && seedData();
}

QString DatabaseManager::testConnect(const DbSettings &s)
{
    const QString name = QStringLiteral("hospital_test_conn");
    {
        if (QSqlDatabase::contains(name)) QSqlDatabase::removeDatabase(name);
        QSqlDatabase db = QSqlDatabase::addDatabase(s.driver, name);
        if (!s.isSqlite()) {
            db.setHostName(s.host);
            db.setPort(s.port);
            db.setDatabaseName(s.database);
            db.setUserName(s.user);
            db.setPassword(s.password);
        } else {
            db.setDatabaseName(QDir(QCoreApplication::applicationDirPath()).filePath(s.sqliteFile));
        }
        if (!db.open()) {
            const QString err = db.lastError().text();
            db.close();
            QSqlDatabase::removeDatabase(name);
            return err;
        }
        db.close();
    }
    QSqlDatabase::removeDatabase(name);
    return QString();
}

bool DatabaseManager::execBatch(const QStringList &statements)
{
    QSqlDatabase db = QSqlDatabase::database(m_connName);
    for (const QString &sql : statements) {
        QSqlQuery q(db);
        if (!q.exec(sql)) {
            m_lastError = QStringLiteral("建表失败：%1\n%2").arg(sql, q.lastError().text());
            return false;
        }
    }
    return true;
}

bool DatabaseManager::createTables()
{
    const bool my = isMySql();
    const QString pk = my ? QStringLiteral("INT AUTO_INCREMENT PRIMARY KEY")
                          : QStringLiteral("INTEGER PRIMARY KEY AUTOINCREMENT");
    const QString dt = my ? QStringLiteral("DATETIME") : QStringLiteral("TEXT");

    QStringList ddl;

    // 用户（登录 / 注册）
    ddl << QStringLiteral(
               "CREATE TABLE IF NOT EXISTS user ("
               " ID %1, FULLNAME VARCHAR(32), USERNAME VARCHAR(32) NOT NULL UNIQUE,"
               " PASSWORD VARCHAR(64) NOT NULL)")
              .arg(pk);

    // 科室
    ddl << QStringLiteral(
               "CREATE TABLE IF NOT EXISTS department ("
               " ID %1, NAME VARCHAR(32) NOT NULL UNIQUE)")
              .arg(pk);

    // 医生
    ddl << QStringLiteral(
               "CREATE TABLE IF NOT EXISTS doctor ("
               " ID %1, EMPLOYEENO VARCHAR(20), NAME VARCHAR(32) NOT NULL,"
               " DEPARTMENT_ID INTEGER)")
              .arg(pk);

    // 患者：字段与报告 ER 图一一对应
    ddl << QStringLiteral(
               "CREATE TABLE IF NOT EXISTS patient ("
               " ID %1, ID_CARD VARCHAR(20), NAME VARCHAR(32) NOT NULL,"
               " SEX VARCHAR(4) DEFAULT '男', DOB VARCHAR(16), HEIGHT REAL DEFAULT 0,"
               " WEIGHT REAL DEFAULT 0, MOBILEPHONE VARCHAR(20), AGE INTEGER DEFAULT 0,"
               " CREATEDTIMESTAMP %2)")
              .arg(pk, dt);

    // 操作历史
    ddl << QStringLiteral(
               "CREATE TABLE IF NOT EXISTS history ("
               " ID %1, USER_ID INTEGER, EVENT VARCHAR(255), `TIMESTAMP` %2)")
              .arg(pk, dt);

    return execBatch(ddl);
}

bool DatabaseManager::seedData()
{
    QSqlDatabase db = QSqlDatabase::database(m_connName);
    QSqlQuery q(db);

    // ---- 用户 ----
    q.exec(QStringLiteral("SELECT COUNT(*) FROM user"));
    if (q.next() && q.value(0).toInt() == 0) {
        QSqlQuery ins(db);
        ins.prepare(QStringLiteral(
            "INSERT INTO user(FULLNAME, USERNAME, PASSWORD) VALUES(?,?,?)"));
        ins.addBindValue(QStringLiteral("系统管理员"));
        ins.addBindValue(cfg::DEMO_USER);
        ins.addBindValue(cfg::DEMO_PASS);
        if (!ins.exec()) {
            m_lastError = QStringLiteral("写入演示账号失败：%1").arg(ins.lastError().text());
            return false;
        }
    }

    // ---- 科室 ----
    q.exec(QStringLiteral("SELECT COUNT(*) FROM department"));
    if (q.next() && q.value(0).toInt() == 0) {
        QSqlQuery ins(db);
        ins.prepare(QStringLiteral("INSERT INTO department(NAME) VALUES(?)"));
        const QStringList names{QStringLiteral("内科"), QStringLiteral("外科"),
                                QStringLiteral("儿科"), QStringLiteral("口腔科")};
        for (const QString &n : names) {
            ins.addBindValue(n);
            if (!ins.exec()) {
                m_lastError = QStringLiteral("写入科室失败：%1").arg(ins.lastError().text());
                return false;
            }
        }
    }

    // ---- 医生 ----
    q.exec(QStringLiteral("SELECT COUNT(*) FROM doctor"));
    if (q.next() && q.value(0).toInt() == 0) {
        auto addDoctor = [&](const QString &no, const QString &name, int dept) {
            QSqlQuery ins(db);
            ins.prepare(QStringLiteral(
                "INSERT INTO doctor(EMPLOYEENO, NAME, DEPARTMENT_ID) VALUES(?,?,?)"));
            ins.addBindValue(no);
            ins.addBindValue(name);
            ins.addBindValue(dept);
            if (!ins.exec()) {
                m_lastError = QStringLiteral("写入医生失败：%1").arg(ins.lastError().text());
                return false;
            }
            return true;
        };
        if (!addDoctor(QStringLiteral("D001"), QStringLiteral("张建国"), 1)
            || !addDoctor(QStringLiteral("D002"), QStringLiteral("李慧"), 2)
            || !addDoctor(QStringLiteral("D003"), QStringLiteral("王小明"), 3)) {
            return false;
        }
    }

    // ---- 患者 ----
    q.exec(QStringLiteral("SELECT COUNT(*) FROM patient"));
    if (q.next() && q.value(0).toInt() == 0) {
        const QString now = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        auto addPatient = [&](const QString &idCard, const QString &name, const QString &sex,
                              const QString &dob, double height, double weight,
                              const QString &phone, int age) {
            QSqlQuery ins(db);
            ins.prepare(QStringLiteral(
                "INSERT INTO patient(ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE,"
                " CREATEDTIMESTAMP) VALUES(?,?,?,?,?,?,?,?,?)"));
            ins.addBindValue(idCard);
            ins.addBindValue(name);
            ins.addBindValue(sex);
            ins.addBindValue(dob);
            ins.addBindValue(height);
            ins.addBindValue(weight);
            ins.addBindValue(phone);
            ins.addBindValue(age);
            ins.addBindValue(now);
            if (!ins.exec()) {
                m_lastError = QStringLiteral("写入患者失败：%1").arg(ins.lastError().text());
                return false;
            }
            return true;
        };
        if (!addPatient(QStringLiteral("441900198001011234"), QStringLiteral("陈志强"),
                        QStringLiteral("男"), QStringLiteral("1980-01-01"), 175, 72,
                        QStringLiteral("13911110001"), 45)
            || !addPatient(QStringLiteral("441900199303155678"), QStringLiteral("刘晓梅"),
                           QStringLiteral("女"), QStringLiteral("1993-03-15"), 162, 52,
                           QStringLiteral("13911110002"), 32)
            || !addPatient(QStringLiteral("441900199806201122"), QStringLiteral("赵海"),
                           QStringLiteral("男"), QStringLiteral("1998-06-20"), 178, 68,
                           QStringLiteral("13911110003"), 27)
            || !addPatient(QStringLiteral("441900197407073344"), QStringLiteral("孙倩"),
                           QStringLiteral("女"), QStringLiteral("1974-07-07"), 160, 58,
                           QStringLiteral("13911110004"), 51)) {
            return false;
        }
    }

    return true;
}

bool DatabaseManager::checkLogin(const QString &username, const QString &password,
                                 QString *outFullName, int *outUserId)
{
    QSqlDatabase db = QSqlDatabase::database(m_connName);
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT ID, FULLNAME FROM user WHERE USERNAME = ? AND PASSWORD = ?"));
    q.addBindValue(username);
    q.addBindValue(password);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    if (q.next()) {
        if (outUserId) *outUserId = q.value(0).toInt();
        if (outFullName) *outFullName = q.value(1).toString();
        return true;
    }
    return false;
}

bool DatabaseManager::registerUser(const QString &fullName, const QString &username,
                                   const QString &password, QString *errMsg)
{
    if (username.trimmed().isEmpty() || password.isEmpty()) {
        if (errMsg) *errMsg = QStringLiteral("用户名和密码不能为空");
        return false;
    }
    if (password.size() < 6) {
        if (errMsg) *errMsg = QStringLiteral("密码至少 6 位");
        return false;
    }

    QSqlQuery exists(QSqlDatabase::database(m_connName));
    exists.prepare(QStringLiteral("SELECT COUNT(*) FROM user WHERE USERNAME = ?"));
    exists.addBindValue(username.trimmed());
    if (exists.exec() && exists.next() && exists.value(0).toInt() > 0) {
        if (errMsg) *errMsg = QStringLiteral("用户名已存在，请换一个");
        return false;
    }

    QSqlQuery ins(QSqlDatabase::database(m_connName));
    ins.prepare(QStringLiteral("INSERT INTO user(FULLNAME, USERNAME, PASSWORD) VALUES(?,?,?)"));
    ins.addBindValue(fullName.trimmed());
    ins.addBindValue(username.trimmed());
    ins.addBindValue(password);
    if (!ins.exec()) {
        if (errMsg) *errMsg = QStringLiteral("注册失败：") + ins.lastError().text();
        return false;
    }
    return true;
}

void DatabaseManager::logEvent(int userId, const QString &event)
{
    if (!isOpen()) return;
    QSqlQuery q(QSqlDatabase::database(m_connName));
    q.prepare(QStringLiteral("INSERT INTO history(USER_ID, EVENT, TIMESTAMP) VALUES(?,?,?)"));
    q.addBindValue(userId);
    q.addBindValue(event);
    q.addBindValue(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    if (!q.exec()) {
        qWarning() << "写操作历史失败:" << q.lastError().text();
    }
}
