#ifndef EDITORSUBWIN_H
#define EDITORSUBWIN_H
#include <QWidget>
#include <QString>
#include <QTextCursor>
#include <QTextDocument>
#include "codeditor.h"

class EditorSubWin : public QWidget
{
    Q_OBJECT
public:
    explicit EditorSubWin(QWidget *parent = nullptr);
    bool openFile(const QString &filePath);
    bool saveFile();
    bool saveAsFile();

    void undo();
    void redo();
    void cut();
    void copy();
    void paste();
    void selectAll();

    void toggleWrap();
    void toggleLineNumber();

    void selectFont();
    void selectFontColor();
    void selectTextBgColor();
    void selectEditBgColor();

    bool findText(const QString &txt, bool caseSensitive, bool down);
    int getCurrentLine();
    int getCurrentCol();
    int getTextLength();

    QTextCursor textCursor() const;
    bool findTextRaw(const QString &txt, QTextDocument::FindFlags flag);
    QTextDocument* document() const;
    void setTextCursor(const QTextCursor &c);

    bool isModified() const;
    void setModified(bool b);
    bool maybeSave();

signals:
    void statusNeedUpdate();

private:
    CodeEditor* editor;
    QString m_filePath;
    bool m_showLineNumber;
    bool m_modified;
};

#endif // EDITORSUBWIN_H
