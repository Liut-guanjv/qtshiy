#include "editorsubwin.h"
#include <QVBoxLayout>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QFontDialog>
#include <QColorDialog>
#include <QTextCharFormat>
#include <QTextCursor>

EditorSubWin::EditorSubWin(QWidget *parent)
    : QWidget(parent), m_showLineNumber(true), m_modified(false)
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0,0,0,0);
    editor = new CodeEditor(this);
    layout->addWidget(editor);
    editor->setLineWrapMode(QPlainTextEdit::NoWrap);

    connect(editor,&CodeEditor::cursorPositionChanged,this,&EditorSubWin::statusNeedUpdate);
    connect(editor,&CodeEditor::textChanged,this,&EditorSubWin::statusNeedUpdate);
    connect(editor,&CodeEditor::textChanged,this,[=](){
        setModified(true);
    });
}

bool EditorSubWin::openFile(const QString &filePath)
{
    QFile f(filePath);
    if(!f.open(QIODevice::ReadOnly|QIODevice::Text)) return false;
    editor->setPlainText(f.readAll());
    f.close();
    m_filePath = filePath;
    setModified(false);
    return true;
}

bool EditorSubWin::saveFile()
{
    if(m_filePath.isEmpty()) return saveAsFile();
    QFile f(m_filePath);
    if(!f.open(QIODevice::WriteOnly|QIODevice::Text)){
        QMessageBox::warning(this,"保存失败","无法写入");
        return false;
    }
    f.write(editor->toPlainText().toUtf8());
    f.close();
    setModified(false);
    return true;
}

bool EditorSubWin::saveAsFile()
{
    QString path = QFileDialog::getSaveFileName(this,"另存为","","txt(*.txt);;所有文件(*.*)");
    if(path.isEmpty()) return false;
    m_filePath = path;
    bool ok = saveFile();
    if(ok){
        setModified(false);
    }
    return ok;
}

void EditorSubWin::undo(){editor->undo();}
void EditorSubWin::redo(){editor->redo();}
void EditorSubWin::cut(){editor->cut();}
void EditorSubWin::copy(){editor->copy();}
void EditorSubWin::paste(){editor->paste();}
void EditorSubWin::selectAll(){editor->selectAll();}

void EditorSubWin::toggleWrap()
{
    if(editor->lineWrapMode() == QPlainTextEdit::WidgetWidth)
        editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    else
        editor->setLineWrapMode(QPlainTextEdit::WidgetWidth);
}

void EditorSubWin::toggleLineNumber()
{
    m_showLineNumber = !m_showLineNumber;
    editor->setLineNumberVisible(m_showLineNumber);
}

void EditorSubWin::selectFont()
{
    bool ok;
    QFont font = QFontDialog::getFont(&ok, editor->font(), this, "选择字体");
    if(ok) editor->setFont(font);
}

void EditorSubWin::selectFontColor()
{
    QColor c = QColorDialog::getColor(Qt::black, this, "字体颜色");
    if(!c.isValid()) return;
    QTextCursor cur = editor->textCursor();
    QTextCharFormat fmt = cur.charFormat();
    fmt.setForeground(QBrush(c));
    cur.setCharFormat(fmt);
    editor->setTextCursor(cur);
}

void EditorSubWin::selectTextBgColor()
{
    QColor c = QColorDialog::getColor(Qt::white, this, "文字背景色");
    if(!c.isValid()) return;
    QTextCursor cur = editor->textCursor();
    QTextCharFormat fmt = cur.charFormat();
    fmt.setBackground(QBrush(c));
    cur.setCharFormat(fmt);
    editor->setTextCursor(cur);
}

void EditorSubWin::selectEditBgColor()
{
    QColor c = QColorDialog::getColor(editor->palette().base().color(), this, "编辑区背景");
    if(!c.isValid()) return;
    QPalette pal = editor->palette();
    pal.setColor(QPalette::Base, c);
    editor->setPalette(pal);
}

bool EditorSubWin::findText(const QString &txt, bool caseSensitive, bool down)
{
    if(txt.isEmpty()) return false;
    QTextDocument::FindFlags flag;
    if(caseSensitive) flag |= QTextDocument::FindCaseSensitively;
    if(!down) flag |= QTextDocument::FindBackward;
    return editor->find(txt, flag);
}

int EditorSubWin::getCurrentLine()
{
    QTextCursor cur = editor->textCursor();
    return cur.blockNumber() + 1;
}

int EditorSubWin::getCurrentCol()
{
    QTextCursor cur = editor->textCursor();
    return cur.positionInBlock() + 1;
}

int EditorSubWin::getTextLength()
{
    return editor->toPlainText().size();
}

QTextCursor EditorSubWin::textCursor() const
{
    return editor->textCursor();
}

bool EditorSubWin::findTextRaw(const QString &txt, QTextDocument::FindFlags flag)
{
    return editor->find(txt, flag);
}

QTextDocument* EditorSubWin::document() const
{
    return editor->document();
}

void EditorSubWin::setTextCursor(const QTextCursor &c)
{
    editor->setTextCursor(c);
}

bool EditorSubWin::isModified() const
{
    return m_modified;
}

void EditorSubWin::setModified(bool b)
{
    m_modified = b;
}

bool EditorSubWin::maybeSave()
{
    if(!isModified()){
        return true;
    }
    QString title = m_filePath.isEmpty() ? "新建文本文件" : m_filePath;
    QMessageBox::StandardButton ret = QMessageBox::question(
        this,
        "文件未保存",
        QString("文档「%1」已经修改，是否保存更改？").arg(title),
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel
        );
    if(ret == QMessageBox::Yes){
        if(saveFile()){
            return true;
        }else{
            return false;
        }
    }else if(ret == QMessageBox::No){
        return true;
    }else{
        return false;
    }
}
