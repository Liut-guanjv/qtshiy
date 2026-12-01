#pragma once

#include <QSqlTableModel>

/**
 * 患者表模型：手动提交（OnManualSubmit），保存/回滚由主窗口控制。
 * 列顺序与报告 ER 图一致：ID / ID_CARD / NAME / SEX / DOB / HEIGHT / WEIGHT /
 * MOBILEPHONE / AGE / CREATEDTIMESTAMP
 */
class PatientTableModel : public QSqlTableModel
{
    Q_OBJECT
public:
    explicit PatientTableModel(QObject *parent = nullptr);

    enum Column {
        ColId = 0,
        ColIdCard,
        ColName,
        ColSex,
        ColDob,
        ColHeight,
        ColWeight,
        ColMobile,
        ColAge,
        ColCreated,
        ColCount
    };

    void applyHeaders();
};
