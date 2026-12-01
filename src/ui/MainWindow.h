#pragma once

#include <QMainWindow>
#include <QPoint>

class QLabel;
class QPushButton;
class QLineEdit;
class QStackedWidget;
class CrudPage;
class PatientFormPage;
class RecordFormPage;

/**
 * 主窗口：无边框 + 自绘标题栏（返回 / 标题 / 关闭），中间 QStackedWidget 切页。
 * 页面顺序与实验报告截图一致：登录 → 欢迎（三个方块） → 患者/医生/科室管理 → 编辑患者信息。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

    /** 仅用于自动截图 / 演示：直接切到指定页面（0 登录 1 欢迎 2 患者 3 医生 4 科室） */
    void demoNavigate(int pageIndex);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    enum Page {
        PageLogin = 0,
        PageWelcome,
        PagePatient,
        PageDoctor,
        PageDept,
        PageForm,
        PageDoctorForm,
        PageDeptForm
    };

    void setupUi();
    void setupHeader();
    void setupLoginPage();
    void setupWelcomePage();
    void setupDataPages();
    void setupFormPage();

    void showPage(Page page, const QString &title);
    void goBack();

    void doLogin();
    void doRegister();
    void doLogout();

    // 患者页
    void patientAdd();
    void patientEdit();
    void patientDelete();
    void patientSave();
    // 医生 / 科室页：新增与修改同样走整页表单
    void doctorAdd();
    void doctorEdit();
    void doctorSave();
    void deptAdd();
    void deptEdit();
    void deptSave();
    // 医生 / 科室页的删除（表格内）
    void genericDelete(CrudPage *page);
    /** 把表单内容写回表模型，成功返回 true */
    bool saveFormTo(CrudPage *page, RecordFormPage *form, bool isNew, int sourceRow);

    QString nowText() const;

    // 顶栏
    QWidget *m_header = nullptr;
    QPushButton *m_backBtn = nullptr;
    QLabel *m_title = nullptr;
    QPushButton *m_closeBtn = nullptr;
    bool m_dragging = false;
    QPoint m_dragOffset;

    QStackedWidget *m_stack = nullptr;

    // 登录页
    QWidget *m_loginPage = nullptr;
    QLineEdit *m_userEdit = nullptr;
    QLineEdit *m_passEdit = nullptr;
    QLabel *m_loginError = nullptr;

    // 数据页
    CrudPage *m_patientPage = nullptr;
    CrudPage *m_doctorPage = nullptr;
    CrudPage *m_deptPage = nullptr;
    PatientFormPage *m_formPage = nullptr;
    RecordFormPage *m_doctorForm = nullptr;
    RecordFormPage *m_deptForm = nullptr;

    // 当前登录用户
    int m_userId = -1;
    QString m_userName;

    // 表单页状态
    bool m_formIsNew = true;
    int m_formSourceRow = -1;
    Page m_formReturn = PagePatient;

    bool m_doctorFormIsNew = true;
    int m_doctorFormRow = -1;
    bool m_deptFormIsNew = true;
    int m_deptFormRow = -1;
};
