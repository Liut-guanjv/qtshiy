#pragma once

#include <QList>
#include <QSqlRecord>
#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QSpinBox;

/** 表单里的一列：字段名、显示标签、控件类型、是否必填 */
struct FormField
{
    enum Kind { Text, DeptCombo, Int };
    QString column;
    QString label;
    Kind kind = Text;
    bool required = false;
};

/**
 * 通用整页表单：医生、科室的新增/修改都用它，样子和「编辑患者信息」一致
 * （左侧右对齐标签，右侧输入框，右下角保存/取消）。
 */
class RecordFormPage : public QWidget
{
    Q_OBJECT
public:
    explicit RecordFormPage(const QList<FormField> &fields, QWidget *parent = nullptr);

    void clearForm();
    void setRecord(const QSqlRecord &rec);
    QSqlRecord buildRecord(const QSqlRecord &base) const;
    bool validate(QString *err) const;

    int recordId() const;

signals:
    void saveRequested();
    void cancelRequested();

private:
    void loadDepartments();

    QList<FormField> m_fields;
    QList<QWidget *> m_editors;
    QList<QComboBox *> m_deptCombos;
    QLineEdit *m_id = nullptr;
};
