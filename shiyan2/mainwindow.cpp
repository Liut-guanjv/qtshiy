#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "editorsubwin.h"
#include "finddialog.h"
#include "replacedialog.h"
#include "aboutdialog.h"

#include <QFileDialog>
#include <QMdiSubWindow>
#include <QTextCursor>
#include <QTextDocument>
#include <QMessageBox>
#include <QDebug>
#include <QCloseEvent>
#include <QEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    label_pos = new QLabel("行:1 列:1");
    label_size = new QLabel("字符:0");
    statusBar()->addPermanentWidget(label_pos);
    statusBar()->addPermanentWidget(label_size);

    ui->toolBar->setVisible(true);
    statusBar()->setVisible(true);

    //防抖定时器：80毫秒，多次信号只执行一次刷新
    m_statusTimer = new QTimer(this);
    m_statusTimer->setSingleShot(true);
    m_statusTimer->setInterval(80);
    connect(m_statusTimer,&QTimer::timeout,this,&MainWindow::updateStatus);

    connect(ui->mdiArea,&QMdiArea::subWindowActivated,this,&MainWindow::triggerUpdateStatus);
    connect(ui->actionToolbar,&QAction::toggled,this,&MainWindow::slotToolBarToggled);
    connect(ui->actionStatusBar,&QAction::toggled,this,&MainWindow::slotStatusBarToggled);
}

MainWindow::~MainWindow()
{
    delete ui;
}

EditorSubWin* MainWindow::getActiveEditor()
{
    QMdiSubWindow* subWin = ui->mdiArea->activeSubWindow();
    if (!subWin) return nullptr;
    return qobject_cast<EditorSubWin*>(subWin->widget());
}

//收到statusNeedUpdate，只重启定时器，不直接刷新UI
void MainWindow::triggerUpdateStatus()
{
    m_statusTimer->start();
}

void MainWindow::slotToolBarToggled(bool checked)
{
    ui->toolBar->setVisible(checked);
}

void MainWindow::slotStatusBarToggled(bool checked)
{
    statusBar()->setVisible(checked);
}

//真正刷新状态栏（定时器超时才进来）
void MainWindow::updateStatus()
{
    EditorSubWin* sub = getActiveEditor();
    if (!sub)
    {
        label_pos->setText("行:- 列:-");
        label_size->setText("字符:0");
        return;
    }
    int line = sub->getCurrentLine();
    int col  = sub->getCurrentCol();
    int len  = sub->getTextLength();
    label_pos->setText(QString("行:%1 列:%2").arg(line).arg(col));
    label_size->setText(QString("字符:%1").arg(len));
}

void MainWindow::doFind(const QString &str, bool caseSensitive, bool down)
{
    EditorSubWin* currEd = getActiveEditor();
    if(!currEd)
    {
        QMessageBox::information(this,"提示","请先打开或者新建编辑窗口！");
        return;
    }
    if(str.isEmpty()) return;
    QTextDocument::FindFlags flag;
    if(caseSensitive) flag |= QTextDocument::FindCaseSensitively;
    if(!down) flag |= QTextDocument::FindBackward;
    bool ret = currEd->findTextRaw(str, flag);
    if(!ret)
    {
        QTextCursor cur = currEd->textCursor();
        if(down)
            cur.movePosition(QTextCursor::Start);
        else
            cur.movePosition(QTextCursor::End);
        currEd->setTextCursor(cur);
        ret = currEd->findTextRaw(str, flag);
        if(!ret)
            QMessageBox::information(this,"查找","未找到目标文本");
    }
}

void MainWindow::doReplace(const QString &findStr, const QString &replaceStr, bool caseSensitive, bool down)
{
    EditorSubWin* currEd = getActiveEditor();
    if(!currEd)
    {
        QMessageBox::information(this,"提示","请先打开或者新建编辑窗口！");
        return;
    }
    if(findStr.isEmpty()) return;
    QTextDocument::FindFlags flag;
    if(caseSensitive) flag |= QTextDocument::FindCaseSensitively;
    if(!down) flag |= QTextDocument::FindBackward;
    bool ok = currEd->findTextRaw(findStr,flag);
    if(ok)
    {
        QTextCursor cur = currEd->textCursor();
        cur.insertText(replaceStr);
        currEd->setTextCursor(cur);
    }
    else
    {
        QMessageBox::information(this,"替换","未找到");
    }
}

void MainWindow::doReplaceAll(const QString &findStr, const QString &replaceStr, bool caseSensitive)
{
    EditorSubWin* currEd = getActiveEditor();
    if(!currEd)
    {
        QMessageBox::information(this,"提示","请先打开或者新建编辑窗口！");
        return;
    }
    if(findStr.isEmpty()) return;
    QTextDocument::FindFlags flag;
    if(caseSensitive) flag |= QTextDocument::FindCaseSensitively;
    QTextDocument* doc = currEd->document();
    QTextCursor cur(doc);
    cur.beginEditBlock();
    int cnt =0;
    while(!cur.isNull())
    {
        cur = doc->find(findStr,cur,flag);
        if(!cur.isNull())
        {
            cur.insertText(replaceStr);
            cnt++;
        }
    }
    cur.endEditBlock();
    QMessageBox::information(this,"全部替换",QString("共替换 %1 处").arg(cnt));
}

void MainWindow::on_actionNew_triggered()
{
    EditorSubWin* editor = new EditorSubWin;
    QMdiSubWindow* sub = ui->mdiArea->addSubWindow(editor);
    sub->setWindowTitle("新建文本文件");
    sub->installEventFilter(this);
    sub->show();
    connect(editor,&EditorSubWin::statusNeedUpdate,this,&MainWindow::triggerUpdateStatus);
    triggerUpdateStatus();
}

void MainWindow::on_actionOpen_triggered()
{
    QString path = QFileDialog::getOpenFileName(this, "打开文件", "",
                                                "文本文件(*.txt);;所有文件(*.*)");
    if (path.isEmpty()) return;
    EditorSubWin* editor = new EditorSubWin;
    bool ok = editor->openFile(path);
    if(!ok) return;
    QMdiSubWindow* sub = ui->mdiArea->addSubWindow(editor);
    sub->setWindowTitle(path);
    sub->installEventFilter(this);
    sub->show();
    connect(editor,&EditorSubWin::statusNeedUpdate,this,&MainWindow::triggerUpdateStatus);
    triggerUpdateStatus();
}

void MainWindow::on_actionSave_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (!ed) return;
    ed->saveFile();
    triggerUpdateStatus();
}

void MainWindow::on_actionSaveAs_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (!ed) return;
    ed->saveAsFile();
    triggerUpdateStatus();
}

void MainWindow::on_actionExit_triggered()
{
    close();
}

void MainWindow::on_actionUndo_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (ed) ed->undo();
}

void MainWindow::on_actionRedo_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (ed) ed->redo();
}

void MainWindow::on_actionCut_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (ed) ed->cut();
}

void MainWindow::on_actionCopy_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (ed) ed->copy();
}

void MainWindow::on_actionPaste_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (ed) ed->paste();
}

void MainWindow::on_actionSelectAll_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (ed) ed->selectAll();
}

void MainWindow::on_actionFind_triggered()
{
    qDebug() << "====点击了查找菜单====";
    FindDialog dlg(this);
    connect(&dlg, SIGNAL(findNext(QString,bool,bool)),
            this, SLOT(doFind(QString,bool,bool)));
    dlg.exec();
}

void MainWindow::on_actionReplace_triggered()
{
    qDebug() << "====点击了替换菜单====";
    ReplaceDialog dlg(this);
    connect(&dlg, SIGNAL(replace(QString,QString,bool,bool)),
            this, SLOT(doReplace(QString,QString,bool,bool)));
    connect(&dlg, SIGNAL(replaceAll(QString,QString,bool)),
            this, SLOT(doReplaceAll(QString,QString,bool)));
    dlg.exec();
}

void MainWindow::on_actionFont_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (!ed) return;
    ed->selectFont();
}

void MainWindow::on_actionFontColor_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (!ed) return;
    ed->selectFontColor();
}

void MainWindow::on_actionBkColor_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (!ed) return;
    ed->selectTextBgColor();
}

void MainWindow::on_actionEditBk_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (!ed) return;
    ed->selectEditBgColor();
}

void MainWindow::on_actionWrap_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (ed)
    {
        ed->toggleWrap();
    }
}

void MainWindow::on_actionLineNum_triggered()
{
    EditorSubWin* ed = getActiveEditor();
    if (ed)
    {
        ed->toggleLineNumber();
    }
}

void MainWindow::on_actionAbout_triggered()
{
    AboutDialog dlg(this);
    dlg.exec();
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if(event->type() == QEvent::Close){
        QMdiSubWindow* subWin = qobject_cast<QMdiSubWindow*>(obj);
        if(subWin){
            EditorSubWin* ed = qobject_cast<EditorSubWin*>(subWin->widget());
            if(ed){
                bool canClose = ed->maybeSave();
                if(!canClose){
                    event->ignore();
                    return true;
                }
            }
        }
    }
    return QMainWindow::eventFilter(obj,event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    for(auto subWin : ui->mdiArea->subWindowList()){
        EditorSubWin* ed = qobject_cast<EditorSubWin*>(subWin->widget());
        if(!ed) continue;
        bool canClose = ed->maybeSave();
        if(!canClose){
            event->ignore();
            return;
        }
    }
    event->accept();
}
