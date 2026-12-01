#pragma once

#include <QSqlRecord>
#include <QWidget>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLineEdit;

/**
 * 「编辑患者信息」页：整页表单，字段与报告截图一致
 * （ID / 姓名 / 身份证 / 性别 / 出生日期 / 身高 / 体重 / 手机号），
 * 右下角是「保存」「取消」两个按钮。
 */
class PatientFormPage : public QWidget
{
    Q_OBJECT
public:
    explicit PatientFormPage(QWidget *parent = nullptr);

    /** 新增时清空表单；编辑时把记录灌进来 */
    void clearForm();
    void setRecord(const QSqlRecord &rec);

    /** 用当前表单一组值填充 record（保留其余字段），年龄由出生日期算 */
    QSqlRecord buildRecord(const QSqlRecord &base) const;

    bool validate(QString *err) const;

    int recordId() const;

signals:
    void saveRequested();
    void cancelRequested();

private:
    QLineEdit *m_id = nullptr;
    QLineEdit *m_name = nullptr;
    QLineEdit *m_idCard = nullptr;
    QComboBox *m_sex = nullptr;
    QDateEdit *m_dob = nullptr;
    QDoubleSpinBox *m_height = nullptr;
    QDoubleSpinBox *m_weight = nullptr;
    QLineEdit *m_mobile = nullptr;
};
