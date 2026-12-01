#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void numClicked();
    void opBinaryClicked();
    void opUnaryClicked();

    void on_btndian_clicked();
    void on_btndel_clicked();
    void on_btnc_clicked();
    void on_btnce_clicked();
    void on_btnyih_clicked();
    void on_btnde_clicked();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    Ui::MainWindow *ui;
    double leftNum;
    double rightNum;
    QString op;
    QString operand;
    bool afterEqual;
    bool waitNewNum;
    bool repeatOp;
    bool calc(QString op, double a, double b, double &res);
};
#endif // MAINWINDOW_H
