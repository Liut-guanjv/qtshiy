#pragma once

#include <QStyledItemDelegate>

/**
 * 性别列的自定义代理：编辑时弹出「男 / 女」下拉框，
 * 显示时直接画文字，避免手输出现「男/女/男性」这种脏数据。
 */
class GenderDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit GenderDelegate(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
};
