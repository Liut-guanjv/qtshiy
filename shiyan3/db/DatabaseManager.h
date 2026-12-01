#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QStringList>

struct DbSettings;

/**
 * 数据库单例：连接、建表、演示数据、登录 / 注册、操作历史。
 * 表结构按实验报告里的 ER 图：Patient / Doctor / Department / User / History。
 */
class DatabaseManager
{
public:
    static DatabaseManager &instance();

    bool open();
    bool isOpen() const;
    QString lastError() const { return m_lastError; }
    bool isMySql() const;

    /** 测试一组连接参数：成功返回空字符串，失败返回驱动报错 */
    static QString testConnect(const DbSettings &s);

    /** 登录：成功返回 true，并通过 outFullName / outUserId 带回用户信息 */
    bool checkLogin(const QString &username, const QString &password,
                    QString *outFullName = nullptr, int *outUserId = nullptr);

    /** 注册：用户名重复返回 false，errMsg 里给出原因 */
    bool registerUser(const QString &fullName, const QString &username,
                      const QString &password, QString *errMsg = nullptr);

    /** 写一条操作历史（History 表） */
    void logEvent(int userId, const QString &event);

    QString connectionName() const { return m_connName; }

private:
    DatabaseManager() = default;
    Q_DISABLE_COPY(DatabaseManager)

    bool createTables();
    bool seedData();
    bool execBatch(const QStringList &statements);
    QString sqlitePath() const;

    QString m_connName = QStringLiteral("hospital_conn");
    QString m_lastError;
};
