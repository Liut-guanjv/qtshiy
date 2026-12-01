#include "delegate/GenderDelegate.h"

#include <QComboBox>

GenderDelegate::GenderDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *GenderDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                     const QModelIndex &) const
{
    auto *box = new QComboBox(parent);
    box->addItem(QStringLiteral("男"));
    box->addItem(QStringLiteral("女"));
    return box;
}

void GenderDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *box = qobject_cast<QComboBox *>(editor);
    if (!box) return;
    const QString value = index.data(Qt::EditRole).toString();
    const int pos = box->findText(value);
    box->setCurrentIndex(pos >= 0 ? pos : 0);
}

void GenderDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                  const QModelIndex &index) const
{
    auto *box = qobject_cast<QComboBox *>(editor);
    if (!box) return;
    model->setData(index, box->currentText(), Qt::EditRole);
}
