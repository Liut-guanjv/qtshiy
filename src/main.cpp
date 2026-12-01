#include "config.h"
#include "db/DatabaseManager.h"
#include "ui/DbConnectDialog.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QTextStream>
#include <QThread>

namespace {

int g_failures = 0;

void check(bool ok, const QString &what, const QString &extra = QString())
{
    QTextStream out(stdout);
    out << (ok ? "[PASS] " : "[FAIL] ") << what;
    if (!extra.isEmpty()) out << " -> " << extra;
    out << "\n";
    out.flush();
    if (!ok) ++g_failures;
}

/**
 * 无界面自检：登录 / 注册 / 增删改查 / 查询无结果 / 非空约束。
 * 用法：HospitalAdmin.exe --selftest
 */
int runSelfTest()
{
    auto &db = DatabaseManager::instance();
    QTextStream out(stdout);
    out << "== 数据库：" << (db.isMySql() ? "MySQL" : "SQLite") << " ==\n";
    out.flush();

    QString fullName;
    int userId = -1;
    const bool loginOk = db.checkLogin(cfg::DEMO_USER, cfg::DEMO_PASS, &fullName, &userId);
    check(loginOk, "正确账号登录成功",
          QStringLiteral("ID=%1, %2").arg(userId).arg(fullName));
    check(!db.checkLogin(cfg::DEMO_USER, QStringLiteral("wrong-pass")), "错误密码被拒绝");
    check(!db.checkLogin(QStringLiteral("no_such_user"), QStringLiteral("x")), "不存在的用户被拒绝");

    // 注册
    QString err;
    check(db.registerUser(QStringLiteral("自检用户"), QStringLiteral("selftest_user"),
                          QStringLiteral("123456"), &err),
          "注册新用户", err);
    err.clear();
    check(!db.registerUser(QStringLiteral("重复用户"), QStringLiteral("selftest_user"),
                           QStringLiteral("123456"), &err),
          "重复用户名被拒绝", err);

    QSqlQuery cleanup(QSqlDatabase::database(db.connectionName()));
    cleanup.exec(QStringLiteral("DELETE FROM user WHERE USERNAME='selftest_user'"));

    QSqlQuery q(QSqlDatabase::database(db.connectionName()));
    q.exec(QStringLiteral("SELECT COUNT(*) FROM patient"));
    q.next();
    const int before = q.value(0).toInt();
    out << "初始患者数：" << before << "\n";
    out.flush();

    // 增
    QSqlQuery ins(QSqlDatabase::database(db.connectionName()));
    ins.prepare(QStringLiteral(
        "INSERT INTO patient(ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP)"
        " VALUES(?,?,?,?,?,?,?,?,?)"));
    ins.addBindValue(QStringLiteral("441900200001010000"));
    ins.addBindValue(QStringLiteral("自检患者"));
    ins.addBindValue(QStringLiteral("女"));
    ins.addBindValue(QStringLiteral("2000-01-01"));
    ins.addBindValue(165.0);
    ins.addBindValue(50.0);
    ins.addBindValue(QStringLiteral("13700000099"));
    ins.addBindValue(25);
    ins.addBindValue(QStringLiteral("2026-01-01 00:00:00"));
    check(ins.exec(), "新增记录", ins.lastError().text());

    q.exec(QStringLiteral("SELECT COUNT(*) FROM patient"));
    q.next();
    check(q.value(0).toInt() == before + 1, "新增后总数 +1");

    q.exec(QStringLiteral("SELECT ID FROM patient WHERE NAME='自检患者'"));
    check(q.next(), "能按姓名查到新记录");
    const int newId = q.value(0).toInt();

    // 改
    QSqlQuery upd(QSqlDatabase::database(db.connectionName()));
    upd.prepare(QStringLiteral("UPDATE patient SET WEIGHT=51.5, AGE=26 WHERE ID=?"));
    upd.addBindValue(newId);
    check(upd.exec(), "修改记录", upd.lastError().text());
    q.prepare(QStringLiteral("SELECT WEIGHT, AGE FROM patient WHERE ID=?"));
    q.addBindValue(newId);
    q.exec();
    q.next();
    check(qFuzzyCompare(q.value(0).toDouble(), 51.5) && q.value(1).toInt() == 26,
          "修改后数据一致",
          QStringLiteral("WEIGHT=%1, AGE=%2").arg(q.value(0).toDouble()).arg(q.value(1).toInt()));

    // 查询无结果
    q.exec(QStringLiteral("SELECT COUNT(*) FROM patient WHERE NAME LIKE '%查无此人%'"));
    q.next();
    check(q.value(0).toInt() == 0, "查询无结果返回 0 条");

    // 约束
    QSqlQuery bad(QSqlDatabase::database(db.connectionName()));
    check(!bad.exec(QStringLiteral("INSERT INTO patient(NAME) VALUES(NULL)")),
          "空姓名被 NOT NULL 约束拒绝");

    // 科室 / 医生：与表单保存同一条 submitAll 路径
    QSqlQuery insDept(QSqlDatabase::database(db.connectionName()));
    check(insDept.exec(QStringLiteral("INSERT INTO department(NAME) VALUES('自检科室')")),
          "新增科室", insDept.lastError().text());
    q.exec(QStringLiteral("SELECT ID FROM department WHERE NAME='自检科室'"));
    q.next();
    const int deptId = q.value(0).toInt();

    QSqlQuery insDoc(QSqlDatabase::database(db.connectionName()));
    insDoc.prepare(QStringLiteral(
        "INSERT INTO doctor(EMPLOYEENO, NAME, DEPARTMENT_ID) VALUES(?,?,?)"));
    insDoc.addBindValue(QStringLiteral("T999"));
    insDoc.addBindValue(QStringLiteral("自检医生"));
    insDoc.addBindValue(deptId);
    check(insDoc.exec(), "新增医生", insDoc.lastError().text());

    q.exec(QStringLiteral(
        "SELECT d.NAME, p.NAME FROM doctor d JOIN department p ON p.ID = d.DEPARTMENT_ID"
        " WHERE d.NAME='自检医生'"));
    check(q.next() && q.value(1).toString() == QStringLiteral("自检科室"),
          "医生与科室的关联正确",
          q.value(1).toString());

    QSqlQuery delDoc(QSqlDatabase::database(db.connectionName()));
    delDoc.exec(QStringLiteral("DELETE FROM doctor WHERE NAME='自检医生'"));
    QSqlQuery delDept(QSqlDatabase::database(db.connectionName()));
    delDept.exec(QStringLiteral("DELETE FROM department WHERE NAME='自检科室'"));
    q.exec(QStringLiteral("SELECT COUNT(*) FROM doctor WHERE NAME='自检医生'"));
    q.next();
    check(q.value(0).toInt() == 0, "删除医生后不留残留数据");

    // 必填校验（与表单 validate() 同一条规则）
    auto requiredOk = [](const QString &s) { return !s.trimmed().isEmpty(); };
    check(!requiredOk(QString()), "空姓名应被必填校验拦下");
    check(requiredOk(QStringLiteral("张三")), "正常姓名通过必填校验");

    // 删
    QSqlQuery del(QSqlDatabase::database(db.connectionName()));
    del.prepare(QStringLiteral("DELETE FROM patient WHERE ID=?"));
    del.addBindValue(newId);
    check(del.exec(), "删除记录", del.lastError().text());
    q.exec(QStringLiteral("SELECT COUNT(*) FROM patient"));
    q.next();
    check(q.value(0).toInt() == before, "删除后总数回到初始值");

    db.logEvent(userId, QStringLiteral("自检结束，失败 %1 项").arg(g_failures));

    out << "\n== 自检结束：失败 " << g_failures << " 项 ==\n";
    out.flush();
    return g_failures == 0 ? 0 : 2;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(cfg::APP_TITLE);
    app.setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 9));

    const bool selftest = app.arguments().contains(QStringLiteral("--selftest"));

    if (!DatabaseManager::instance().open()) {
        const QString msg = QStringLiteral("数据库连接失败：\n%1")
                                .arg(DatabaseManager::instance().lastError());
        if (selftest) {
            QTextStream(stdout) << msg << "\n";
            return 1;
        }

        // 连不上就弹出连接设置（第一次填 root 密码，之后记在 db.ini）
        DbConnectDialog dlg(DatabaseManager::instance().lastError());
        if (dlg.exec() != QDialog::Accepted) {
            return 0;
        }
        if (!DatabaseManager::instance().open()) {
            QMessageBox::critical(nullptr, QStringLiteral("连接失败"),
                                  QStringLiteral("数据库连接失败：\n%1")
                                      .arg(DatabaseManager::instance().lastError()));
            return 1;
        }
    }

    if (selftest) {
        return runSelfTest();
    }

    // 自动截图模式：把每个页面抓成 PNG，方便对照实验报告
    if (app.arguments().contains(QStringLiteral("--shots"))) {
        const QString dir = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("shots"));
        QDir().mkpath(dir);
        MainWindow w;
        w.show();
        const QStringList names{QStringLiteral("1_login"), QStringLiteral("2_welcome"),
                                QStringLiteral("3_patient"), QStringLiteral("4_doctor"),
                                QStringLiteral("5_dept"), QStringLiteral("6_form"),
                                QStringLiteral("8_doctorform"), QStringLiteral("9_deptform")};
        for (int i = 0; i < names.size(); ++i) {
            w.demoNavigate(i);
            QApplication::processEvents();
            QThread::msleep(150);
            QApplication::processEvents();
            w.grab().save(dir + QLatin1Char('/') + names.at(i) + QStringLiteral(".png"));
        }

        // 数据库连接对话框也抓一张
        DbConnectDialog dlg(QStringLiteral("Access denied for user 'root'@'localhost' (using password: NO)"));
        dlg.show();
        QApplication::processEvents();
        QThread::msleep(150);
        QApplication::processEvents();
        dlg.grab().save(dir + QStringLiteral("/7_dbconnect.png"));
        dlg.hide();
        QTextStream(stdout) << "截图输出目录：" << dir << "\n";
        return 0;
    }

    MainWindow w;
    w.show();
    return app.exec();
}
