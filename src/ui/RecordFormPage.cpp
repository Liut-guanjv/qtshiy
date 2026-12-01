#include "ui/RecordFormPage.h"
#include "db/DatabaseManager.h"

#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSqlQuery>
#include <QVBoxLayout>
#include <QVariant>

RecordFormPage::RecordFormPage(const QList<FormField> &fields, QWidget *parent)
    : QWidget(parent), m_fields(fields)
{
    m_id = new QLineEdit(this);
    m_id->setReadOnly(true);
    m_id->setPlaceholderText(QStringLiteral("保存后自动生成"));

    auto *save = new QPushButton(QStringLiteral("保存"), this);
    save->setFixedSize(90, 28);
    auto *cancel = new QPushButton(QStringLiteral("取消"), this);
    cancel->setFixedSize(90, 28);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(12);

    int r = 0;
    auto *idLabel = new QLabel(QStringLiteral("ID："), this);
    idLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    idLabel->setFixedWidth(90);
    grid->addWidget(idLabel, r, 0);
    grid->addWidget(m_id, r++, 1);

    for (const FormField &f : m_fields) {
        auto *label = new QLabel(f.label, this);
        label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        label->setFixedWidth(90);

        QWidget *editor = nullptr;
        if (f.kind == FormField::DeptCombo) {
            auto *box = new QComboBox(this);
            box->setFixedWidth(230);
            m_deptCombos.append(box);
            editor = box;
        } else if (f.kind == FormField::Int) {
            auto *spin = new QSpinBox(this);
            spin->setRange(0, 9999);
            spin->setFixedWidth(230);
            editor = spin;
        } else {
            auto *edit = new QLineEdit(this);
            edit->setFixedWidth(230);
            editor = edit;
        }

        m_editors.append(editor);
        grid->addWidget(label, r, 0);
        grid->addWidget(editor, r++, 1);
    }

    // 保存 / 取消：和患者表单一样贴在右下方两行
    if (m_fields.size() >= 2) {
        grid->addWidget(save, r - 2, 2);
        grid->addWidget(cancel, r - 1, 2);
    } else {
        auto *row = new QHBoxLayout;
        row->addStretch();
        row->addWidget(save);
        row->addWidget(cancel);
        grid->addLayout(row, r, 0, 1, 3);
    }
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

    loadDepartments();

    connect(save, &QPushButton::clicked, this, &RecordFormPage::saveRequested);
    connect(cancel, &QPushButton::clicked, this, &RecordFormPage::cancelRequested);
}

void RecordFormPage::loadDepartments()
{
    if (m_deptCombos.isEmpty()) return;

    QSqlQuery q(QSqlDatabase::database(DatabaseManager::instance().connectionName()));
    if (q.exec(QStringLiteral("SELECT ID, NAME FROM department ORDER BY ID"))) {
        while (q.next()) {
            for (QComboBox *box : m_deptCombos) {
                box->addItem(q.value(1).toString(), q.value(0).toInt());
            }
        }
    }
}

void RecordFormPage::clearForm()
{
    m_id->clear();
    for (int i = 0; i < m_editors.size(); ++i) {
        const FormField &f = m_fields.at(i);
        if (f.kind == FormField::DeptCombo) {
            auto *box = qobject_cast<QComboBox *>(m_editors.at(i));
            if (box && box->count() > 0) box->setCurrentIndex(0);
        } else if (f.kind == FormField::Int) {
            qobject_cast<QSpinBox *>(m_editors.at(i))->setValue(0);
        } else {
            qobject_cast<QLineEdit *>(m_editors.at(i))->clear();
        }
    }
    if (!m_editors.isEmpty()) m_editors.first()->setFocus();
}

void RecordFormPage::setRecord(const QSqlRecord &rec)
{
    m_id->setText(rec.value(QStringLiteral("ID")).toString());

    for (int i = 0; i < m_editors.size(); ++i) {
        const FormField &f = m_fields.at(i);
        const QVariant v = rec.value(f.column);
        if (f.kind == FormField::DeptCombo) {
            auto *box = qobject_cast<QComboBox *>(m_editors.at(i));
            const int idx = box->findData(v.toInt());
            box->setCurrentIndex(idx >= 0 ? idx : 0);
        } else if (f.kind == FormField::Int) {
            qobject_cast<QSpinBox *>(m_editors.at(i))->setValue(v.toInt());
        } else {
            qobject_cast<QLineEdit *>(m_editors.at(i))->setText(v.toString());
        }
    }
}

int RecordFormPage::recordId() const
{
    return m_id->text().trimmed().isEmpty() ? -1 : m_id->text().trimmed().toInt();
}

bool RecordFormPage::validate(QString *err) const
{
    for (int i = 0; i < m_editors.size(); ++i) {
        const FormField &f = m_fields.at(i);
        if (!f.required) continue;

        QString value;
        if (f.kind == FormField::Text) {
            value = qobject_cast<QLineEdit *>(m_editors.at(i))->text().trimmed();
        } else if (f.kind == FormField::DeptCombo) {
            auto *box = qobject_cast<QComboBox *>(m_editors.at(i));
            value = box->count() ? box->currentText() : QString();
        }
        if (value.isEmpty()) {
            if (err) *err = QStringLiteral("%1不能为空").arg(f.label.left(f.label.size() - 1));
            return false;
        }
    }
    return true;
}

QSqlRecord RecordFormPage::buildRecord(const QSqlRecord &base) const
{
    QSqlRecord rec = base;
    for (int i = 0; i < m_editors.size(); ++i) {
        const FormField &f = m_fields.at(i);
        if (f.kind == FormField::DeptCombo) {
            rec.setValue(f.column, qobject_cast<QComboBox *>(m_editors.at(i))->currentData().toInt());
        } else if (f.kind == FormField::Int) {
            rec.setValue(f.column, qobject_cast<QSpinBox *>(m_editors.at(i))->value());
        } else {
            rec.setValue(f.column, qobject_cast<QLineEdit *>(m_editors.at(i))->text().trimmed());
        }
    }
    return rec;
}
