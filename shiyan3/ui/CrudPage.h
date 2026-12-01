#pragma once

#include <QWidget>

class QLineEdit;
class QPushButton;
class QTableView;
class QLabel;
class QSqlTableModel;
class QSortFilterProxyModel;

/**
 * 通用的「查询 / 添加 / 删除 / 修改 + 表格」页面，患者、医生、科室三个页面共用。
 * 版式与实验报告截图一致：顶部一行搜索框和四个按钮，下面整块表格。
 */
class CrudPage : public QWidget
{
    Q_OBJECT
public:
    /**
     * @param table       表名
     * @param headers     中文表头
     * @param relational  是否需要把外键列显示成科室名称（医生页用）
     * @param fkColumn    外键列号
     */
    explicit CrudPage(const QString &table, const QStringList &headers,
                      bool relational = false, int fkColumn = -1,
                      QWidget *parent = nullptr);

    QSqlTableModel *model() const { return m_model; }
    QSortFilterProxyModel *proxy() const { return m_proxy; }
    QTableView *view() const { return m_view; }

    /** 当前选中行在源模型里的行号，没有选中返回 -1 */
    int selectedSourceRow() const;

    /** 重新查询并刷新视图 */
    void refresh();

    /** 该页面当前的表名 */
    QString tableName() const { return m_table; }

signals:
    void findRequested(const QString &text);
    void addRequested();
    void editRequested();
    void deleteRequested();
    void backRequested();

private:
    void buildUi(const QStringList &headers, bool relational, int fkColumn);

    QString m_table;
    QLineEdit *m_search = nullptr;
    QTableView *m_view = nullptr;
    QLabel *m_hint = nullptr;
    QSqlTableModel *m_model = nullptr;
    QSortFilterProxyModel *m_proxy = nullptr;
};
