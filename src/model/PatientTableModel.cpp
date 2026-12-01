#include "model/PatientTableModel.h"

PatientTableModel::PatientTableModel(QObject *parent)
    : QSqlTableModel(parent)
{
    setTable(QStringLiteral("patient"));
    setEditStrategy(QSqlTableModel::OnManualSubmit);
    applyHeaders();
}

void PatientTableModel::applyHeaders()
{
    const char *headers[ColCount] = {
        "编号", "身份证号", "姓名", "性别", "出生日期", "身高", "体重", "手机号", "年龄", "建档时间"
    };
    for (int i = 0; i < ColCount; ++i) {
        setHeaderData(i, Qt::Horizontal, QString::fromUtf8(headers[i]));
    }
}
