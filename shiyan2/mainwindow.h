#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class EditorSubWin;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    EditorSubWin* getActiveEditor();

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void triggerUpdateStatus();   //防抖触发槽
    void updateStatus();

    void on_actionNew_triggered();
    void on_actionOpen_triggered();
    void on_actionSave_triggered();
    void on_actionSaveAs_triggered();
    void on_actionExit_triggered();

    void on_actionUndo_triggered();
    void on_actionRedo_triggered();
    void on_actionCut_triggered();
    void on_actionCopy_triggered();
    void on_actionPaste_triggered();
    void on_actionSelectAll_triggered();

    void on_actionFind_triggered();
    void on_actionReplace_triggered();

    void on_actionFont_triggered();
    void on_actionFontColor_triggered();
    void on_actionBkColor_triggered();
    void on_actionEditBk_triggered();

    void on_actionWrap_triggered();
    void on_actionLineNum_triggered();
    void on_actionAbout_triggered();

    void slotToolBarToggled(bool checked);
    void slotStatusBarToggled(bool checked);

    void doFind(const QString &str,bool caseSensitive,bool down);
    void doReplace(const QString &findStr,const QString &replaceStr,bool caseSensitive,bool down);
    void doReplaceAll(const QString &findStr,const QString &replaceStr,bool caseSensitive);

private:
    Ui::MainWindow *ui;
    QLabel* label_pos;
    QLabel* label_size;
    QTimer* m_statusTimer; //防抖定时器
};

#endif // MAINWINDOW_H
