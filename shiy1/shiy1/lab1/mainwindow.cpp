#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <math.h>
#include <QKeyEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->btnnume0, &QPushButton::clicked, this, &MainWindow::numClicked);
    connect(ui->btnnume1, &QPushButton::clicked, this, &MainWindow::numClicked);
    connect(ui->btnnume2, &QPushButton::clicked, this, &MainWindow::numClicked);
    connect(ui->btnnume3, &QPushButton::clicked, this, &MainWindow::numClicked);
    connect(ui->btnnume4, &QPushButton::clicked, this, &MainWindow::numClicked);
    connect(ui->btnnume5, &QPushButton::clicked, this, &MainWindow::numClicked);
    connect(ui->btnnume6, &QPushButton::clicked, this, &MainWindow::numClicked);
    connect(ui->btnnume7, &QPushButton::clicked, this, &MainWindow::numClicked);
    connect(ui->btnnume8, &QPushButton::clicked, this, &MainWindow::numClicked);
    connect(ui->btnnume9, &QPushButton::clicked, this, &MainWindow::numClicked);

    connect(ui->btnjia, &QPushButton::clicked, this, &MainWindow::opBinaryClicked);
    connect(ui->btnjian, &QPushButton::clicked, this, &MainWindow::opBinaryClicked);
    connect(ui->btncheng, &QPushButton::clicked, this, &MainWindow::opBinaryClicked);
    connect(ui->btnchu, &QPushButton::clicked, this, &MainWindow::opBinaryClicked);

    connect(ui->btnbf, &QPushButton::clicked, this, &MainWindow::opUnaryClicked);
    connect(ui->btnfan, &QPushButton::clicked, this, &MainWindow::opUnaryClicked);
    connect(ui->btnpf, &QPushButton::clicked, this, &MainWindow::opUnaryClicked);
    connect(ui->btngh, &QPushButton::clicked, this, &MainWindow::opUnaryClicked);

    leftNum = 0;
    rightNum = 0;
    op = "";
    operand = "";
    afterEqual = false;
    waitNewNum = false;
    repeatOp = false;
    ui->display->setText("0");
}

MainWindow::~MainWindow()
{
    delete ui;
}

bool MainWindow::calc(QString op, double a, double b, double &res)
{
    if(op == "+"){ res = a + b; return true; }
    else if(op == "−"){ res = a - b; return true; }
    else if(op == "×"){ res = a * b; return true; }
    else if(op == "÷")
    {
        if(fabs(b) < 1e-9) return false;
        res = a / b;
        return true;
    }
    return false;
}

void MainWindow::numClicked()
{
    if(ui->display->text() == "Error")
    {
        leftNum = 0;
        rightNum = 0;
        op = "";
        operand = "";
        afterEqual = false;
        waitNewNum = false;
        repeatOp = false;
    }
    if(afterEqual)
    {
        operand.clear();
        op.clear();
        leftNum = 0;
        rightNum = 0;
        afterEqual = false;
        repeatOp = false;
    }
    if(waitNewNum)
    {
        operand.clear();
        waitNewNum = false;
        repeatOp = false; // 输入新数字，退出连续重复模式
    }
    QString text = qobject_cast<QPushButton*>(sender())->text();
    if(operand == "0")
        operand.clear();
    operand += text;
    ui->display->setText(operand);
}

void MainWindow::on_btndian_clicked()
{
    if(ui->display->text() == "Error")
    {
        leftNum = 0;
        rightNum = 0;
        op = "";
        operand = "";
        afterEqual = false;
        waitNewNum = false;
        repeatOp = false;
        ui->display->setText("0");
    }
    if(afterEqual)
    {
        operand.clear();
        op.clear();
        leftNum = 0;
        rightNum = 0;
        afterEqual = false;
        repeatOp = false;
    }
    if(waitNewNum)
    {
        operand.clear();
        waitNewNum = false;
        repeatOp = false;
    }
    if(!operand.contains('.'))
    {
        if(operand.isEmpty()) operand = "0";
        operand += ".";
        ui->display->setText(operand);
    }
}

void MainWindow::on_btndel_clicked()
{
    if(ui->display->text() == "Error")
    {
        on_btnc_clicked();
        return;
    }
    if(operand.size() <= 1)
    {
        operand = "";
        ui->display->setText("0");
    }
    else
    {
        operand.chop(1);
        ui->display->setText(operand);
    }
}

void MainWindow::on_btnc_clicked()
{
    leftNum = 0;
    rightNum = 0;
    op = "";
    operand = "";
    afterEqual = false;
    waitNewNum = false;
    repeatOp = false;
    ui->display->setText("0");
}

void MainWindow::on_btnce_clicked()
{
    operand = "";
    ui->display->setText("0");
}

void MainWindow::on_btnyih_clicked()
{
    if(ui->display->text() == "Error") return;
    if(operand.isEmpty()) return;
    double val = operand.toDouble();
    val = -val;
    operand = QString::number(val);
    ui->display->setText(operand);
}

void MainWindow::opBinaryClicked()
{
    if(ui->display->text() == "Error") return;
    afterEqual = false;
    QString newOp = qobject_cast<QPushButton*>(sender())->text();
    double res;

    if(op.isEmpty())
    {
        leftNum = operand.toDouble();
        op = newOp;
        waitNewNum = true;
        repeatOp = false;
    }
    else
    {
        if(!waitNewNum)
        {
            // 输入了新数字，正常运算，保存右数
            rightNum = operand.toDouble();
            if(!calc(op, leftNum, rightNum, res))
            {
                ui->display->setText("Error");
                return;
            }
            leftNum = res;
            ui->display->setText(QString::number(res));
            // 运算完成，开启可重复模式
            repeatOp = true;
        }
        else
        {
            // waitNewNum 状态下按运算符
            if(newOp == op)
            {
                // ✅ 和上一个符号相同：复用rightNum连续计算
                if(repeatOp)
                {
                    if(!calc(op, leftNum, rightNum, res))
                    {
                        ui->display->setText("Error");
                        return;
                    }
                    leftNum = res;
                    ui->display->setText(QString::number(res));
                }
            }
            else
            {
                // ✅ 换别的符号：只切换运算符，关闭repeat，等待输入新数字
                op = newOp;
                waitNewNum = true;
                repeatOp = false;
                return;
            }
        }
        op = newOp;
        waitNewNum = true;
    }
}

void MainWindow::opUnaryClicked()
{
    if(ui->display->text() == "Error") return;
    double cur = operand.isEmpty() ? ui->display->text().toDouble() : operand.toDouble();
    QString uop = qobject_cast<QPushButton*>(sender())->text();
    bool err = false;
    if(uop == "%") cur = cur / 100.0;
    else if(uop == "1/x")
    {
        if(fabs(cur) < 1e-9) err = true;
        else cur = 1.0 / cur;
    }
    else if(uop == "x²") cur = cur * cur;
    else if(uop == "√x")
    {
        if(cur < 0) err = true;
        else cur = sqrt(cur);
    }
    if(err)
    {
        ui->display->setText("Error");
        return;
    }
    operand = QString::number(cur);
    ui->display->setText(operand);
}

void MainWindow::on_btnde_clicked()
{
    if(ui->display->text() == "Error") return;
    if(op.isEmpty() || waitNewNum) return;

    double res;
    rightNum = operand.toDouble();
    if(!calc(op, leftNum, rightNum, res))
    {
        ui->display->setText("Error");
        return;
    }
    leftNum = res;
    operand = QString::number(res);
    ui->display->setText(operand);
    afterEqual = true;
    repeatOp = true; // 按完等于也支持重复按op连续算
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    int key = event->key();
    if (key >= Qt::Key_0 && key <= Qt::Key_9)
    {
        if(ui->display->text() == "Error")
        {
            leftNum = 0;
            rightNum = 0;
            op = "";
            operand = "";
            afterEqual = false;
            waitNewNum = false;
            repeatOp = false;
        }
        if(afterEqual)
        {
            operand.clear();
            op.clear();
            leftNum = 0;
            rightNum = 0;
            afterEqual = false;
            repeatOp = false;
        }
        if(waitNewNum)
        {
            operand.clear();
            waitNewNum = false;
            repeatOp = false;
        }
        QString d = QString::number(key - Qt::Key_0);
        if(operand == "0") operand.clear();
        operand += d;
        ui->display->setText(operand);
        event->accept();
        return;
    }
    if (key == Qt::Key_Period)
    {
        on_btndian_clicked();
        event->accept();
        return;
    }
    if(key == Qt::Key_Plus)
    {
        ui->btnjia->click();
        event->accept();
        return;
    }
    if(key == Qt::Key_Minus)
    {
        ui->btnjian->click();
        event->accept();
        return;
    }
    if(key == Qt::Key_Asterisk)
    {
        ui->btncheng->click();
        event->accept();
        return;
    }
    if(key == Qt::Key_Slash)
    {
        ui->btnchu->click();
        event->accept();
        return;
    }
    if(key == Qt::Key_Enter || key == Qt::Key_Return)
    {
        ui->btnde->click();
        event->accept();
        return;
    }
    if(key == Qt::Key_Backspace)
    {
        ui->btndel->click();
        event->accept();
        return;
    }
    if(key == Qt::Key_Escape)
    {
        ui->btnc->click();
        event->accept();
        return;
    }
    QMainWindow::keyPressEvent(event);
}
