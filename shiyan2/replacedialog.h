#ifndef REPLACEDIALOG_H
#define REPLACEDIALOG_H
#include <QDialog>
QT_BEGIN_NAMESPACE
namespace Ui { class ReplaceDialog; }
QT_END_NAMESPACE

class ReplaceDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ReplaceDialog(QWidget *parent = nullptr);
    ~ReplaceDialog();

signals:
    void replace(const QString &findStr, const QString &replaceStr, bool caseSensitive, bool down);
    void replaceAll(const QString &findStr, const QString &replaceStr, bool caseSensitive);

private slots:
    void slotBtnReplace();
    void slotBtnReplaceAll();
    void slotBtnClose();

private:
    Ui::ReplaceDialog *ui;
};

#endif // REPLACEDIALOG_H
