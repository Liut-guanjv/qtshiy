#include "finddialog.h"
#include "ui_finddialog.h"
#include <QMessageBox>

FindDialog::FindDialog(QWidget *parent)
    : QDialog(parent), ui(new Ui::FindDialog)
{
    ui->setupUi(this);
    connect(ui->pushButton_find, SIGNAL(clicked()), this, SLOT(slotBtnFind()));
    connect(ui->pushButton_close, SIGNAL(clicked()), this, SLOT(slotBtnClose()));
}

FindDialog::~FindDialog()
{
    delete ui;
}

void FindDialog::slotBtnFind()
{
    QMessageBox::information(this, "测试", "按钮被点击了！");
    QString key = ui->lineEdit_find->text();
    bool caseSensitive = ui->checkBox_case->isChecked();
    bool down = ui->radio_down->isChecked();
    emit findNext(key, caseSensitive, down);
}

void FindDialog::slotBtnClose()
{
    close();
}
