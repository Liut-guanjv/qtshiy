#include "ui/PatientFormPage.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

namespace {
QLabel *makeLabel(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    l->setFixedWidth(90);
    return l;
}
} // namespace

PatientFormPage::PatientFormPage(QWidget *parent)
    : QWidget(parent)
{
    m_id = new QLineEdit(this);
    m_id->setReadOnly(true);
    m_id->setPlaceholderText(QStringLiteral("保存后自动生成"));

    m_name = new QLineEdit(this);
    m_idCard = new QLineEdit(this);

    m_sex = new QComboBox(this);
    m_sex->addItems({QStringLiteral("男"), QStringLiteral("女")});

    m_dob = new QDateEdit(this);
    m_dob->setDisplayFormat(QStringLiteral("yyyy/M/d"));
    m_dob->setDate(QDate(2000, 1, 1));
    m_dob->setCalendarPopup(true);

    m_height = new QDoubleSpinBox(this);
    m_height->setRange(0, 300);
    m_height->setDecimals(1);
    m_height->setSuffix(QStringLiteral(" cm"));
    m_height->setValue(0);

    m_weight = new QDoubleSpinBox(this);
    m_weight->setRange(0, 500);
    m_weight->setDecimals(1);
    m_weight->setSuffix(QStringLiteral(" kg"));
    m_weight->setValue(0);

    m_mobile = new QLineEdit(this);

    auto *save = new QPushButton(QStringLiteral("保存"), this);
    save->setFixedSize(90, 28);
    auto *cancel = new QPushButton(QStringLiteral("取消"), this);
    cancel->setFixedSize(90, 28);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(12);

    int r = 0;
    grid->addWidget(makeLabel(QStringLiteral("ID："), this), r, 0);
    grid->addWidget(m_id, r++, 1);
    grid->addWidget(makeLabel(QStringLiteral("姓名："), this), r, 0);
    grid->addWidget(m_name, r++, 1);
    grid->addWidget(makeLabel(QStringLiteral("身份证："), this), r, 0);
    grid->addWidget(m_idCard, r++, 1);
    grid->addWidget(makeLabel(QStringLiteral("性别："), this), r, 0);
    grid->addWidget(m_sex, r++, 1);
    grid->addWidget(makeLabel(QStringLiteral("出生日期："), this), r, 0);
    grid->addWidget(m_dob, r++, 1);
    grid->addWidget(makeLabel(QStringLiteral("身高："), this), r, 0);
    grid->addWidget(m_height, r++, 1);
    grid->addWidget(makeLabel(QStringLiteral("体重："), this), r, 0);
    grid->addWidget(m_weight, r, 1);
    grid->addWidget(save, r++, 2);
    grid->addWidget(makeLabel(QStringLiteral("手机号："), this), r, 0);
    grid->addWidget(m_mobile, r, 1);
    grid->addWidget(cancel, r++, 2);

    grid->setColumnStretch(1, 0);
    grid->setColumnStretch(3, 1);

    auto *center = new QHBoxLayout;
    center->addStretch();
    center->addLayout(grid);
    center->addStretch();

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(20, 30, 20, 20);
    lay->addStretch();
    lay->addLayout(center);
    lay->addStretch();

    for (QLineEdit *e : {m_id, m_name, m_idCard, m_mobile}) e->setFixedWidth(230);
    m_sex->setFixedWidth(230);
    m_dob->setFixedWidth(230);
    m_height->setFixedWidth(230);
    m_weight->setFixedWidth(230);

    connect(save, &QPushButton::clicked, this, &PatientFormPage::saveRequested);
    connect(cancel, &QPushButton::clicked, this, &PatientFormPage::cancelRequested);
}

void PatientFormPage::clearForm()
{
    m_id->clear();
    m_name->clear();
    m_idCard->clear();
    m_sex->setCurrentIndex(0);
    m_dob->setDate(QDate(2000, 1, 1));
    m_height->setValue(0);
    m_weight->setValue(0);
    m_mobile->clear();
    m_name->setFocus();
}

void PatientFormPage::setRecord(const QSqlRecord &rec)
{
    m_id->setText(rec.value(QStringLiteral("ID")).toString());
    m_name->setText(rec.value(QStringLiteral("NAME")).toString());
    m_idCard->setText(rec.value(QStringLiteral("ID_CARD")).toString());

    const QString sex = rec.value(QStringLiteral("SEX")).toString();
    m_sex->setCurrentIndex(sex == QStringLiteral("女") ? 1 : 0);

    const QDate dob = QDate::fromString(rec.value(QStringLiteral("DOB")).toString(),
                                        QStringLiteral("yyyy-MM-dd"));
    m_dob->setDate(dob.isValid() ? dob : QDate(2000, 1, 1));

    m_height->setValue(rec.value(QStringLiteral("HEIGHT")).toDouble());
    m_weight->setValue(rec.value(QStringLiteral("WEIGHT")).toDouble());
    m_mobile->setText(rec.value(QStringLiteral("MOBILEPHONE")).toString());
}

int PatientFormPage::recordId() const
{
    return m_id->text().trimmed().isEmpty() ? -1 : m_id->text().trimmed().toInt();
}

bool PatientFormPage::validate(QString *err) const
{
    if (m_name->text().trimmed().isEmpty()) {
        if (err) *err = QStringLiteral("姓名不能为空");
        return false;
    }
    const QString idCard = m_idCard->text().trimmed();
    if (!idCard.isEmpty()) {
        static const QRegularExpression re(QStringLiteral("^(\\d{15}|\\d{17}[\\dXx])$"));
        if (!re.match(idCard).hasMatch()) {
            if (err) *err = QStringLiteral("身份证应为 15 位或 18 位");
            return false;
        }
    }
    const QString mobile = m_mobile->text().trimmed();
    if (!mobile.isEmpty()) {
        static const QRegularExpression re(QStringLiteral("^\\d{11}$"));
        if (!re.match(mobile).hasMatch()) {
            if (err) *err = QStringLiteral("手机号应为 11 位数字");
            return false;
        }
    }
    return true;
}

QSqlRecord PatientFormPage::buildRecord(const QSqlRecord &base) const
{
    QSqlRecord rec = base;
    rec.setValue(QStringLiteral("NAME"), m_name->text().trimmed());
    rec.setValue(QStringLiteral("ID_CARD"), m_idCard->text().trimmed());
    rec.setValue(QStringLiteral("SEX"), m_sex->currentText());
    rec.setValue(QStringLiteral("DOB"), m_dob->date().toString(QStringLiteral("yyyy-MM-dd")));
    rec.setValue(QStringLiteral("HEIGHT"), m_height->value());
    rec.setValue(QStringLiteral("WEIGHT"), m_weight->value());
    rec.setValue(QStringLiteral("MOBILEPHONE"), m_mobile->text().trimmed());

    // 年龄按出生日期算
    const QDate dob = m_dob->date();
    int age = 0;
    if (dob.isValid()) {
        age = QDate::currentDate().year() - dob.year();
        if (QDate::currentDate() < dob.addYears(age)) --age;
        if (age < 0) age = 0;
    }
    rec.setValue(QStringLiteral("AGE"), age);
    return rec;
}
