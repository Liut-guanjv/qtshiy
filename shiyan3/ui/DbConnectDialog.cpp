#include "ui/DbConnectDialog.h"
#include "db/DbSettings.h"
#include "db/DatabaseManager.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>

DbConnectDialog::DbConnectDialog(const QString &lastError, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("数据库连接"));
    setMinimumWidth(460);

    auto *tip = new QLabel(QStringLiteral("连接你的 MySQL 数据库（MySQL Workbench 里那个 hospital 库）"), this);
    tip->setWordWrap(true);

    m_errorTip = new QLabel(this);
    m_errorTip->setWordWrap(true);
    m_errorTip->setStyleSheet(QStringLiteral("color:#c0392b;"));
    if (!lastError.trimmed().isEmpty()) {
        m_errorTip->setText(QStringLiteral("上次连接失败：") + lastError.trimmed());
    }

    m_mysqlRadio = new QRadioButton(QStringLiteral("连接 MySQL"), this);
    m_sqliteRadio = new QRadioButton(QStringLiteral("使用本地 SQLite 演示库（免安装）"), this);

    m_mysqlBox = new QGroupBox(QStringLiteral("MySQL 参数"), this);
    m_host = new QLineEdit(m_mysqlBox);
    m_port = new QSpinBox(m_mysqlBox);
    m_port->setRange(1, 65535);
    m_database = new QLineEdit(m_mysqlBox);
    m_user = new QLineEdit(m_mysqlBox);
    m_password = new QLineEdit(m_mysqlBox);
    m_password->setEchoMode(QLineEdit::Password);
    m_password->setPlaceholderText(QStringLiteral("root 的密码"));

    auto *form = new QFormLayout(m_mysqlBox);
    form->addRow(QStringLiteral("主机："), m_host);
    form->addRow(QStringLiteral("端口："), m_port);
    form->addRow(QStringLiteral("数据库："), m_database);
    form->addRow(QStringLiteral("用户名："), m_user);
    form->addRow(QStringLiteral("密码："), m_password);

    auto *testBtn = new QPushButton(QStringLiteral("测试连接"), this);
    m_status = new QLabel(this);
    m_status->setWordWrap(true);

    auto *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    box->button(QDialogButtonBox::Ok)->setText(QStringLiteral("保存并使用"));
    box->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("退出"));

    auto *v = new QVBoxLayout(this);
    v->addWidget(tip);
    v->addWidget(m_errorTip);
    v->addWidget(m_mysqlRadio);
    v->addWidget(m_mysqlBox);
    v->addWidget(m_sqliteRadio);
    auto *testRow = new QHBoxLayout;
    testRow->addWidget(testBtn);
    testRow->addWidget(m_status, 1);
    v->addLayout(testRow);
    v->addWidget(box);

    loadIntoFields();

    connect(m_mysqlRadio, &QRadioButton::toggled, this, &DbConnectDialog::onModeChanged);
    connect(testBtn, &QPushButton::clicked, this, &DbConnectDialog::onTest);
    connect(box, &QDialogButtonBox::accepted, this, &DbConnectDialog::onAccept);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);

    onModeChanged();
}

void DbConnectDialog::loadIntoFields()
{
    const DbSettings s = DbSettings::load();
    m_host->setText(s.host);
    m_port->setValue(s.port);
    m_database->setText(s.database);
    m_user->setText(s.user);
    m_password->setText(s.password);
    m_sqliteRadio->setChecked(s.isSqlite());
    m_mysqlRadio->setChecked(!s.isSqlite());

    // 上次就是连数据库失败才弹的这个框，默认回到 MySQL 这一档
    if (!m_errorTip->text().isEmpty()) {
        m_mysqlRadio->setChecked(true);
        m_sqliteRadio->setChecked(false);
    }
}

void DbConnectDialog::onModeChanged()
{
    m_mysqlBox->setEnabled(m_mysqlRadio->isChecked());
}

void DbConnectDialog::onTest()
{
    DbSettings s;
    if (m_sqliteRadio->isChecked()) {
        s.driver = QStringLiteral("QSQLITE");
    } else {
        s.driver = QStringLiteral("QMYSQL");
        s.host = m_host->text().trimmed();
        s.port = m_port->value();
        s.database = m_database->text().trimmed();
        s.user = m_user->text().trimmed();
        s.password = m_password->text();
    }

    const QString err = DatabaseManager::testConnect(s);
    if (err.isEmpty()) {
        m_status->setStyleSheet(QStringLiteral("color:#1e7d32;"));
        m_status->setText(QStringLiteral("连接成功"));
    } else {
        m_status->setStyleSheet(QStringLiteral("color:#c0392b;"));
        m_status->setText(err);
    }
}

void DbConnectDialog::onAccept()
{
    DbSettings s;
    if (m_sqliteRadio->isChecked()) {
        s.driver = QStringLiteral("QSQLITE");
    } else {
        if (m_database->text().trimmed().isEmpty() || m_user->text().trimmed().isEmpty()) {
            m_status->setStyleSheet(QStringLiteral("color:#c0392b;"));
            m_status->setText(QStringLiteral("数据库名和用户名不能为空"));
            return;
        }
        s.driver = QStringLiteral("QMYSQL");
        s.host = m_host->text().trimmed();
        s.port = m_port->value();
        s.database = m_database->text().trimmed();
        s.user = m_user->text().trimmed();
        s.password = m_password->text();
    }

    const QString err = DatabaseManager::testConnect(s);
    if (!err.isEmpty()) {
        m_status->setStyleSheet(QStringLiteral("color:#c0392b;"));
        m_status->setText(QStringLiteral("连接失败：") + err);
        return;
    }

    s.save();
    accept();
}
