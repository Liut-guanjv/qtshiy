#pragma once

#include <QDialog>

class QLineEdit;
class QSpinBox;
class QRadioButton;
class QLabel;
class QPushButton;
class QGroupBox;

/**
 * 数据库连接对话框：MySQL 连不上（密码没填 / 服务没开）时自动弹出，
 * 填好参数点「测试连接」，通了再「保存并使用」，参数写进 exe 同目录的 db.ini。
 * 也可以选「本地 SQLite 演示库」，一键回到免安装模式。
 */
class DbConnectDialog : public QDialog
{
    Q_OBJECT
public:
    explicit DbConnectDialog(const QString &lastError, QWidget *parent = nullptr);

private slots:
    void onModeChanged();
    void onTest();
    void onAccept();

private:
    void loadIntoFields();

    QRadioButton *m_mysqlRadio = nullptr;
    QRadioButton *m_sqliteRadio = nullptr;
    QGroupBox *m_mysqlBox = nullptr;

    QLineEdit *m_host = nullptr;
    QSpinBox *m_port = nullptr;
    QLineEdit *m_database = nullptr;
    QLineEdit *m_user = nullptr;
    QLineEdit *m_password = nullptr;

    QLabel *m_status = nullptr;
    QLabel *m_errorTip = nullptr;
};
