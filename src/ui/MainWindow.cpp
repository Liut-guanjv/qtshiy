#include "ui/MainWindow.h"
#include "ui/CrudPage.h"
#include "ui/PatientFormPage.h"
#include "ui/RecordFormPage.h"
#include "db/DatabaseManager.h"
#include "config.h"

#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QEvent>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QSqlError>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QStackedWidget>
#include <QTableView>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
}

QString MainWindow::nowText() const
{
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}

void MainWindow::setupUi()
{
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setWindowTitle(cfg::APP_TITLE);
    resize(820, 520);

    setStyleSheet(QStringLiteral(R"(
        QWidget#Root { background: #efefef; }
        QWidget#Header { background: #efefef; border-bottom: 1px solid #dcdcdc; }
        QPushButton { background: #e9e9e9; border: 1px solid #b6b6b6; padding: 4px 12px; min-height: 24px; }
        QPushButton:hover { background: #e1e1e1; }
        QPushButton:pressed { background: #d4d4d4; }
        QPushButton:disabled { color: #a8a8a8; }
        QPushButton#Tile { font-size: 13pt; background: #ededed;
                           min-width: 150px; min-height: 150px;
                           max-width: 150px; max-height: 150px; }
        QPushButton#Tile:hover { background: #e3e3e3; }
        QPushButton#Flat { border: none; background: transparent; font-size: 15pt; color: #444; }
        QPushButton#Flat:hover { background: #e2e2e2; }
        QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox, QSpinBox {
            background: #fcfcfc; border: 1px solid #a9a9a9; padding: 2px 5px; min-height: 24px;
        }
        QTableView { background: #ffffff; border: 1px solid #b0b0b0;
                     selection-background-color: #cfe3fb; selection-color: #000000; }
        QHeaderView::section { background: #f1f1f1; border: 1px solid #d2d2d2; padding: 4px; font-weight: normal; }
    )"));

    auto *root = new QWidget(this);
    root->setObjectName(QStringLiteral("Root"));
    auto *lay = new QVBoxLayout(root);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    setupHeader();
    lay->addWidget(m_header);

    m_stack = new QStackedWidget(root);
    setupLoginPage();
    setupWelcomePage();
    setupDataPages();
    setupFormPage();
    lay->addWidget(m_stack, 1);

    setCentralWidget(root);
    showPage(PageLogin, QStringLiteral("登录"));
}

void MainWindow::setupHeader()
{
    m_header = new QWidget(this);
    m_header->setObjectName(QStringLiteral("Header"));
    m_header->setFixedHeight(40);
    m_header->installEventFilter(this);

    m_backBtn = new QPushButton(QStringLiteral("‹"), m_header);
    m_backBtn->setObjectName(QStringLiteral("Flat"));
    m_backBtn->setFixedSize(36, 32);
    m_backBtn->setCursor(Qt::PointingHandCursor);

    m_title = new QLabel(QStringLiteral("登录"), m_header);
    QFont f = m_title->font();
    f.setPointSize(11);
    m_title->setFont(f);
    m_title->setAlignment(Qt::AlignCenter);

    m_closeBtn = new QPushButton(QStringLiteral("❐"), m_header);
    m_closeBtn->setObjectName(QStringLiteral("Flat"));
    m_closeBtn->setFixedSize(36, 32);
    m_closeBtn->setCursor(Qt::PointingHandCursor);

    auto *h = new QHBoxLayout(m_header);
    h->setContentsMargins(8, 4, 8, 4);
    h->addWidget(m_backBtn);
    h->addStretch();
    h->addWidget(m_title);
    h->addStretch();
    h->addWidget(m_closeBtn);

    connect(m_backBtn, &QPushButton::clicked, this, [this]() {
        const int cur = m_stack->currentIndex();
        if (cur == PagePatient) { m_patientPage->refresh(); return; }
        if (cur == PageDoctor) { m_doctorPage->refresh(); return; }
        if (cur == PageDept) { m_deptPage->refresh(); return; }
        goBack();
    });
    connect(m_closeBtn, &QPushButton::clicked, this, &QWidget::close);
}

void MainWindow::setupLoginPage()
{
    m_loginPage = new QWidget(this);

    auto *title = new QLabel(QStringLiteral("欢迎使用诊疗测试系统"), m_loginPage);
    QFont tf = title->font();
    tf.setPointSize(15);
    title->setFont(tf);
    title->setAlignment(Qt::AlignCenter);

    auto *userLabel = new QLabel(QStringLiteral("用户名："), m_loginPage);
    userLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_userEdit = new QLineEdit(m_loginPage);
    m_userEdit->setFixedSize(200, 28);
    m_userEdit->setText(cfg::DEMO_USER);

    auto *passLabel = new QLabel(QStringLiteral("密码："), m_loginPage);
    passLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_passEdit = new QLineEdit(m_loginPage);
    m_passEdit->setFixedSize(200, 28);
    m_passEdit->setEchoMode(QLineEdit::Password);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(16);
    grid->addWidget(userLabel, 0, 0);
    grid->addWidget(m_userEdit, 0, 1);
    grid->addWidget(passLabel, 1, 0);
    grid->addWidget(m_passEdit, 1, 1);

    auto *gridRow = new QHBoxLayout;
    gridRow->addStretch();
    gridRow->addLayout(grid);
    gridRow->addStretch();

    auto *btnReg = new QPushButton(QStringLiteral("注册"), m_loginPage);
    btnReg->setFixedSize(110, 30);
    auto *btnLogin = new QPushButton(QStringLiteral("登录"), m_loginPage);
    btnLogin->setFixedSize(110, 30);
    btnLogin->setDefault(true);

    auto *btnRow = new QHBoxLayout;
    btnRow->addStretch();
    btnRow->addWidget(btnReg);
    btnRow->addSpacing(10);
    btnRow->addWidget(btnLogin);
    btnRow->addStretch();

    m_loginError = new QLabel(m_loginPage);
    m_loginError->setStyleSheet(QStringLiteral("color:#c0392b;"));
    m_loginError->setAlignment(Qt::AlignCenter);
    m_loginError->setFixedHeight(20);

    auto *who = new QLabel(QStringLiteral("学号：%1    姓名：%2")
                               .arg(cfg::STUDENT_NO, cfg::STUDENT_NAME), m_loginPage);
    who->setAlignment(Qt::AlignCenter);
    who->setStyleSheet(QStringLiteral("color:#9a9a9a;"));

    auto *v = new QVBoxLayout(m_loginPage);
    v->setContentsMargins(0, 0, 0, 12);
    v->addStretch(3);
    v->addWidget(title);
    v->addSpacing(44);
    v->addLayout(gridRow);
    v->addSpacing(26);
    v->addLayout(btnRow);
    v->addWidget(m_loginError);
    v->addStretch(4);
    v->addWidget(who);

    connect(btnLogin, &QPushButton::clicked, this, &MainWindow::doLogin);
    connect(m_passEdit, &QLineEdit::returnPressed, this, &MainWindow::doLogin);
    connect(btnReg, &QPushButton::clicked, this, &MainWindow::doRegister);

    m_stack->addWidget(m_loginPage);
}

void MainWindow::setupWelcomePage()
{
    auto *page = new QWidget(this);

    auto *tileDept = new QPushButton(QStringLiteral("科室管理"), page);
    auto *tileDoctor = new QPushButton(QStringLiteral("医生管理"), page);
    auto *tilePatient = new QPushButton(QStringLiteral("患者管理"), page);
    for (QPushButton *b : {tileDept, tileDoctor, tilePatient}) {
        b->setObjectName(QStringLiteral("Tile"));
        b->setCursor(Qt::PointingHandCursor);
    }

    auto *row = new QHBoxLayout;
    row->setSpacing(56);
    row->addStretch();
    row->addWidget(tileDept);
    row->addWidget(tileDoctor);
    row->addWidget(tilePatient);
    row->addStretch();

    auto *v = new QVBoxLayout(page);
    v->addStretch();
    v->addLayout(row);
    v->addStretch();

    connect(tileDept, &QPushButton::clicked, this,
            [this]() { showPage(PageDept, QStringLiteral("科室管理")); });
    connect(tileDoctor, &QPushButton::clicked, this,
            [this]() { showPage(PageDoctor, QStringLiteral("医生管理")); });
    connect(tilePatient, &QPushButton::clicked, this,
            [this]() { showPage(PagePatient, QStringLiteral("患者管理")); });

    m_stack->addWidget(page);
}

void MainWindow::setupDataPages()
{
    m_patientPage = new CrudPage(QStringLiteral("patient"),
                                 {QStringLiteral("ID"), QStringLiteral("ID_CARD"),
                                  QStringLiteral("NAME"), QStringLiteral("SEX"),
                                  QStringLiteral("DOB"), QStringLiteral("HEIGHT"),
                                  QStringLiteral("WEIGHT"), QStringLiteral("MOBILEPHONE"),
                                  QStringLiteral("AGE"), QStringLiteral("CREATEDTIMESTAMP")});
    m_doctorPage = new CrudPage(QStringLiteral("doctor"),
                                {QStringLiteral("ID"), QStringLiteral("EMPLOYEENO"),
                                 QStringLiteral("NAME"), QStringLiteral("DEPARTMENT_ID")},
                                true, 3);
    m_deptPage = new CrudPage(QStringLiteral("department"),
                              {QStringLiteral("ID"), QStringLiteral("NAME")});

    connect(m_patientPage, &CrudPage::addRequested, this, &MainWindow::patientAdd);
    connect(m_patientPage, &CrudPage::editRequested, this, &MainWindow::patientEdit);
    connect(m_patientPage, &CrudPage::deleteRequested, this, &MainWindow::patientDelete);
    connect(m_patientPage, &CrudPage::findRequested, this, [this](const QString &t) {
        m_patientPage->proxy()->setFilterFixedString(t.trimmed());
    });
    connect(m_patientPage, &CrudPage::backRequested, this,
            [this]() { showPage(PageWelcome, QStringLiteral("欢迎")); });

    // 身份证、手机号列给宽一点，免得被省略号截断
    m_patientPage->view()->setColumnWidth(0, 60);
    m_patientPage->view()->setColumnWidth(1, 190);
    m_patientPage->view()->setColumnWidth(2, 100);
    m_patientPage->view()->setColumnWidth(7, 130);
    m_patientPage->view()->setColumnWidth(9, 160);

    auto wireGeneric = [this](CrudPage *page) {
        connect(page, &CrudPage::deleteRequested, this, [this, page]() { genericDelete(page); });
        connect(page, &CrudPage::findRequested, this, [page](const QString &t) {
            page->proxy()->setFilterFixedString(t.trimmed());
        });
        connect(page, &CrudPage::backRequested, this,
                [this]() { showPage(PageWelcome, QStringLiteral("欢迎")); });
    };
    wireGeneric(m_doctorPage);
    wireGeneric(m_deptPage);

    connect(m_doctorPage, &CrudPage::addRequested, this, &MainWindow::doctorAdd);
    connect(m_doctorPage, &CrudPage::editRequested, this, &MainWindow::doctorEdit);
    connect(m_deptPage, &CrudPage::addRequested, this, &MainWindow::deptAdd);
    connect(m_deptPage, &CrudPage::editRequested, this, &MainWindow::deptEdit);

    // 医生、科室的表格只看不改，编辑统一走整页表单（和患者管理一致）
    m_doctorPage->view()->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_deptPage->view()->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_stack->addWidget(m_patientPage);
    m_stack->addWidget(m_doctorPage);
    m_stack->addWidget(m_deptPage);
}

void MainWindow::setupFormPage()
{
    m_formPage = new PatientFormPage(this);
    connect(m_formPage, &PatientFormPage::saveRequested, this, &MainWindow::patientSave);
    connect(m_formPage, &PatientFormPage::cancelRequested, this, [this]() {
        showPage(m_formReturn, m_formReturn == PagePatient ? QStringLiteral("患者管理")
                                                           : QStringLiteral("欢迎"));
    });
    m_stack->addWidget(m_formPage);

    // 医生：工号、姓名、科室（下拉）
    m_doctorForm = new RecordFormPage(
        {{QStringLiteral("EMPLOYEENO"), QStringLiteral("工号："), FormField::Text, false},
         {QStringLiteral("NAME"), QStringLiteral("姓名："), FormField::Text, true},
         {QStringLiteral("DEPARTMENT_ID"), QStringLiteral("科室："), FormField::DeptCombo, true}},
        this);
    connect(m_doctorForm, &RecordFormPage::saveRequested, this, &MainWindow::doctorSave);
    connect(m_doctorForm, &RecordFormPage::cancelRequested, this, [this]() {
        showPage(PageDoctor, QStringLiteral("医生管理"));
    });
    m_stack->addWidget(m_doctorForm);

    // 科室：只要一个名称
    m_deptForm = new RecordFormPage(
        {{QStringLiteral("NAME"), QStringLiteral("科室名称："), FormField::Text, true}}, this);
    connect(m_deptForm, &RecordFormPage::saveRequested, this, &MainWindow::deptSave);
    connect(m_deptForm, &RecordFormPage::cancelRequested, this, [this]() {
        showPage(PageDept, QStringLiteral("科室管理"));
    });
    m_stack->addWidget(m_deptForm);
}

void MainWindow::showPage(Page page, const QString &title)
{
    m_stack->setCurrentIndex(page);
    m_title->setText(title);

    const bool dataPage = (page == PagePatient || page == PageDoctor || page == PageDept);
    if (page == PageLogin) {
        m_backBtn->setVisible(false);
    } else {
        m_backBtn->setVisible(true);
        m_backBtn->setText(dataPage ? QStringLiteral("↻") : QStringLiteral("‹"));
        m_backBtn->setToolTip(dataPage ? QStringLiteral("刷新") : QStringLiteral("返回"));
    }

    if (page == PagePatient) m_patientPage->refresh();
    if (page == PageDoctor) m_doctorPage->refresh();
    if (page == PageDept) m_deptPage->refresh();
}

void MainWindow::demoNavigate(int pageIndex)
{
    switch (pageIndex) {
    case PageLogin:   showPage(PageLogin, QStringLiteral("登录")); break;
    case PageWelcome: showPage(PageWelcome, QStringLiteral("欢迎")); break;
    case PagePatient: showPage(PagePatient, QStringLiteral("患者管理")); break;
    case PageDoctor:  showPage(PageDoctor, QStringLiteral("医生管理")); break;
    case PageDept:    showPage(PageDept, QStringLiteral("科室管理")); break;
    case PageForm:
        m_formIsNew = true;
        m_formPage->clearForm();
        showPage(PageForm, QStringLiteral("编辑患者信息"));
        break;
    case PageDoctorForm:
        m_doctorFormIsNew = true;
        m_doctorForm->clearForm();
        showPage(PageDoctorForm, QStringLiteral("新增医生信息"));
        break;
    case PageDeptForm:
        m_deptFormIsNew = true;
        m_deptForm->clearForm();
        showPage(PageDeptForm, QStringLiteral("新增科室"));
        break;
    default: break;
    }
}

void MainWindow::goBack()
{
    const int current = m_stack->currentIndex();
    switch (current) {
    case PagePatient:
    case PageDoctor:
    case PageDept:
        showPage(PageWelcome, QStringLiteral("欢迎"));
        break;
    case PageWelcome:
        doLogout();
        break;
    case PageForm:
        showPage(m_formReturn, QStringLiteral("患者管理"));
        break;
    case PageDoctorForm:
        showPage(PageDoctor, QStringLiteral("医生管理"));
        break;
    case PageDeptForm:
        showPage(PageDept, QStringLiteral("科室管理"));
        break;
    default:
        break;
    }
}

void MainWindow::doLogin()
{
    const QString user = m_userEdit->text().trimmed();
    const QString pass = m_passEdit->text();

    if (user.isEmpty() || pass.isEmpty()) {
        m_loginError->setText(QStringLiteral("用户名和密码不能为空"));
        return;
    }

    QString fullName;
    int userId = -1;
    if (DatabaseManager::instance().checkLogin(user, pass, &fullName, &userId)) {
        m_userId = userId;
        m_userName = fullName;
        m_loginError->clear();
        m_passEdit->clear();
        DatabaseManager::instance().logEvent(userId,
            QStringLiteral("登录：%1（%2）").arg(user, fullName));
        showPage(PageWelcome, QStringLiteral("欢迎"));
    } else {
        m_loginError->setText(QStringLiteral("用户名或密码错误"));
        m_passEdit->clear();
        m_passEdit->setFocus();
    }
}

void MainWindow::doRegister()
{
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("注册新用户"));
    dlg.setMinimumWidth(320);

    auto *nameEdit = new QLineEdit(&dlg);
    auto *userEdit = new QLineEdit(&dlg);
    auto *passEdit = new QLineEdit(&dlg);
    passEdit->setEchoMode(QLineEdit::Password);

    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("姓名："), nameEdit);
    form->addRow(QStringLiteral("用户名："), userEdit);
    form->addRow(QStringLiteral("密码："), passEdit);

    auto *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    box->button(QDialogButtonBox::Ok)->setText(QStringLiteral("注册"));
    box->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));

    auto *v = new QVBoxLayout(&dlg);
    v->addLayout(form);
    v->addWidget(box);

    connect(box, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted) return;

    QString err;
    if (!DatabaseManager::instance().registerUser(nameEdit->text(), userEdit->text(),
                                                 passEdit->text(), &err)) {
        QMessageBox::warning(this, QStringLiteral("注册失败"), err);
        return;
    }
    QMessageBox::information(this, QStringLiteral("注册成功"),
                             QStringLiteral("已创建账号，请直接登录。"));
    m_userEdit->setText(userEdit->text().trimmed());
    m_passEdit->setFocus();
}

void MainWindow::doLogout()
{
    m_userId = -1;
    m_userName.clear();
    m_passEdit->clear();
    m_loginError->clear();
    showPage(PageLogin, QStringLiteral("登录"));
}

// ---------------- 患者页 ----------------

void MainWindow::patientAdd()
{
    m_formIsNew = true;
    m_formSourceRow = -1;
    m_formReturn = PagePatient;
    m_formPage->clearForm();
    showPage(PageForm, QStringLiteral("新增患者信息"));
}

void MainWindow::patientEdit()
{
    const int src = m_patientPage->selectedSourceRow();
    if (src < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先在列表里选中一位患者"));
        return;
    }
    m_formIsNew = false;
    m_formSourceRow = src;
    m_formReturn = PagePatient;
    m_formPage->setRecord(m_patientPage->model()->record(src));
    showPage(PageForm, QStringLiteral("编辑患者信息"));
}

void MainWindow::patientSave()
{
    QString err;
    if (!m_formPage->validate(&err)) {
        QMessageBox::warning(this, QStringLiteral("请检查输入"), err);
        return;
    }

    QSqlTableModel *model = m_patientPage->model();
    QSqlRecord rec = m_formPage->buildRecord(model->record());

    if (m_formIsNew) {
        rec.setValue(QStringLiteral("CREATEDTIMESTAMP"), nowText());
        if (!model->insertRecord(model->rowCount(), rec) || !model->submitAll()) {
            model->revertAll();
            QMessageBox::warning(this, QStringLiteral("保存失败"), model->lastError().text());
            return;
        }
        DatabaseManager::instance().logEvent(
            m_userId, QStringLiteral("新增患者：%1").arg(rec.value(QStringLiteral("NAME")).toString()));
    } else {
        if (!model->setRecord(m_formSourceRow, rec) || !model->submitAll()) {
            model->revertAll();
            QMessageBox::warning(this, QStringLiteral("保存失败"), model->lastError().text());
            return;
        }
        DatabaseManager::instance().logEvent(
            m_userId, QStringLiteral("修改患者：%1").arg(rec.value(QStringLiteral("NAME")).toString()));
    }

    m_patientPage->refresh();
    showPage(PagePatient, QStringLiteral("患者管理"));
}

void MainWindow::patientDelete()
{
    const int src = m_patientPage->selectedSourceRow();
    if (src < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先在列表里选中一位患者"));
        return;
    }
    QSqlTableModel *model = m_patientPage->model();
    const QString name = model->record(src).value(QStringLiteral("NAME")).toString();

    if (QMessageBox::question(this, QStringLiteral("删除确认"),
                              QStringLiteral("确定删除患者「%1」吗？").arg(name),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }

    model->removeRow(src);
    if (!model->submitAll()) {
        model->revertAll();
        QMessageBox::warning(this, QStringLiteral("删除失败"), model->lastError().text());
        return;
    }
    m_patientPage->refresh();
    DatabaseManager::instance().logEvent(m_userId, QStringLiteral("删除患者：%1").arg(name));
}

// ---------------- 医生 / 科室页 ----------------

bool MainWindow::saveFormTo(CrudPage *page, RecordFormPage *form, bool isNew, int sourceRow)
{
    QString err;
    if (!form->validate(&err)) {
        QMessageBox::warning(this, QStringLiteral("请检查输入"), err);
        return false;
    }

    QSqlTableModel *model = page->model();
    QSqlRecord rec = form->buildRecord(model->record());

    const bool ok = isNew
        ? (model->insertRecord(model->rowCount(), rec) && model->submitAll())
        : (model->setRecord(sourceRow, rec) && model->submitAll());

    if (!ok) {
        model->revertAll();
        QMessageBox::warning(this, QStringLiteral("保存失败"), model->lastError().text());
        return false;
    }
    page->refresh();
    return true;
}

void MainWindow::doctorAdd()
{
    m_doctorFormIsNew = true;
    m_doctorFormRow = -1;
    m_doctorForm->clearForm();
    showPage(PageDoctorForm, QStringLiteral("新增医生信息"));
}

void MainWindow::doctorEdit()
{
    const int src = m_doctorPage->selectedSourceRow();
    if (src < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先在列表里选中一位医生"));
        return;
    }
    m_doctorFormIsNew = false;
    m_doctorFormRow = src;
    m_doctorForm->setRecord(m_doctorPage->model()->record(src));
    showPage(PageDoctorForm, QStringLiteral("编辑医生信息"));
}

void MainWindow::doctorSave()
{
    if (!saveFormTo(m_doctorPage, m_doctorForm, m_doctorFormIsNew, m_doctorFormRow)) return;
    DatabaseManager::instance().logEvent(
        m_userId, QStringLiteral("%1医生信息").arg(m_doctorFormIsNew ? QStringLiteral("新增")
                                                                     : QStringLiteral("修改")));
    showPage(PageDoctor, QStringLiteral("医生管理"));
}

void MainWindow::deptAdd()
{
    m_deptFormIsNew = true;
    m_deptFormRow = -1;
    m_deptForm->clearForm();
    showPage(PageDeptForm, QStringLiteral("新增科室"));
}

void MainWindow::deptEdit()
{
    const int src = m_deptPage->selectedSourceRow();
    if (src < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先在列表里选中一个科室"));
        return;
    }
    m_deptFormIsNew = false;
    m_deptFormRow = src;
    m_deptForm->setRecord(m_deptPage->model()->record(src));
    showPage(PageDeptForm, QStringLiteral("编辑科室信息"));
}

void MainWindow::deptSave()
{
    if (!saveFormTo(m_deptPage, m_deptForm, m_deptFormIsNew, m_deptFormRow)) return;
    DatabaseManager::instance().logEvent(
        m_userId, QStringLiteral("%1科室信息").arg(m_deptFormIsNew ? QStringLiteral("新增")
                                                                   : QStringLiteral("修改")));
    showPage(PageDept, QStringLiteral("科室管理"));
}

void MainWindow::genericDelete(CrudPage *page)
{
    const int src = page->selectedSourceRow();
    if (src < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选中一行"));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("删除确认"),
                              QStringLiteral("确定删除这一行吗？"),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }
    QSqlTableModel *model = page->model();
    model->removeRow(src);
    if (!model->submitAll()) {
        model->revertAll();
        QMessageBox::warning(this, QStringLiteral("删除失败"), model->lastError().text());
        return;
    }
    page->refresh();
    DatabaseManager::instance().logEvent(m_userId,
        QStringLiteral("删除%1记录").arg(page->tableName()));
}

// ---------------- 无边框窗口拖动 ----------------

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_header) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                m_dragging = true;
                m_dragOffset = me->globalPosition().toPoint() - frameGeometry().topLeft();
                return true;
            }
        } else if (event->type() == QEvent::MouseMove) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (m_dragging && (me->buttons() & Qt::LeftButton)) {
                move(me->globalPosition().toPoint() - m_dragOffset);
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            m_dragging = false;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}
