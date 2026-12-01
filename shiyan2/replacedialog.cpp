#include "replacedialog.h"
#include "ui_replacedialog.h"

ReplaceDialog::ReplaceDialog(QWidget *parent)
    : QDialog(parent), ui(new Ui::ReplaceDialog)
{
    ui->setupUi(this);
    connect(ui->pushButton_replace, SIGNAL(clicked()), this, SLOT(slotBtnReplace()));
    connect(ui->pushButton_replaceAll, SIGNAL(clicked()), this, SLOT(slotBtnReplaceAll()));
    connect(ui->pushButton_close, SIGNAL(clicked()), this, SLOT(slotBtnClose()));
}

ReplaceDialog::~ReplaceDialog()
{
    delete ui;
}

void ReplaceDialog::slotBtnReplace()
{
    QString findText = ui->lineEdit_find->text();
    QString replaceText = ui->lineEdit_replace->text();
    bool caseSensitive = ui->checkBox_case->isChecked();
    bool down = ui->radio_down->isChecked();
    emit replace(findText, replaceText, caseSensitive, down);
}

void ReplaceDialog::slotBtnReplaceAll()
{
    QString findText = ui->lineEdit_find->text();
    QString replaceText = ui->lineEdit_replace->text();
    bool caseSensitive = ui->checkBox_case->isChecked();
    emit replaceAll(findText, replaceText, caseSensitive);
}

void ReplaceDialog::slotBtnClose()
{
    close();
}
