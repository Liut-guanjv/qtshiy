#include "ui/CrudPage.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QSqlRelationalDelegate>
#include <QSqlRelationalTableModel>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

CrudPage::CrudPage(const QString &table, const QStringList &headers,
                   bool relational, int fkColumn, QWidget *parent)
    : QWidget(parent), m_table(table)
{
    buildUi(headers, relational, fkColumn);
}

void CrudPage::buildUi(const QStringList &headers, bool relational, int fkColumn)
{
    // ---- 顶部：搜索框 + 四个按钮（与报告截图一致，左对齐、等宽） ----
    m_search = new QLineEdit(this);
    m_search->setFixedSize(300, 28);

    auto makeBtn = [this](const QString &text) {
        auto *b = new QPushButton(text, this);
        b->setFixedSize(100, 28);
        return b;
    };
    auto *btnFind = makeBtn(QStringLiteral("查找"));
    auto *btnAdd = makeBtn(QStringLiteral("添加"));
    auto *btnDel = makeBtn(QStringLiteral("删除"));
    auto *btnEdit = makeBtn(QStringLiteral("修改"));
    auto *btnBack = makeBtn(QStringLiteral("返回"));

    auto *top = new QHBoxLayout;
    top->setContentsMargins(0, 0, 0, 0);
    top->setSpacing(10);
    top->addWidget(m_search);
    top->addWidget(btnFind);
    top->addWidget(btnAdd);
    top->addWidget(btnDel);
    top->addWidget(btnEdit);
    top->addStretch();
    top->addWidget(btnBack);

    // ---- 表格 ----
    if (relational && fkColumn >= 0) {
        auto *rel = new QSqlRelationalTableModel(this);
        rel->setTable(m_table);
        rel->setEditStrategy(QSqlTableModel::OnManualSubmit);
        rel->setRelation(fkColumn, QSqlRelation(QStringLiteral("department"),
                                                QStringLiteral("ID"), QStringLiteral("NAME")));
        m_model = rel;
    } else {
        auto *plain = new QSqlTableModel(this);
        plain->setTable(m_table);
        plain->setEditStrategy(QSqlTableModel::OnManualSubmit);
        m_model = plain;
    }

    for (int i = 0; i < headers.size() && i < m_model->columnCount(); ++i) {
        m_model->setHeaderData(i, Qt::Horizontal, headers.at(i));
    }
    m_model->select();

    m_proxy = new QSortFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterKeyColumn(-1); // 全列模糊匹配

    m_view = new QTableView(this);
    m_view->setModel(m_proxy);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_view->setSortingEnabled(true);
    m_view->horizontalHeader()->setSortIndicator(0, Qt::AscendingOrder);
    if (relational)
        m_view->setItemDelegate(new QSqlRelationalDelegate(m_view));

    m_hint = new QLabel(QStringLiteral("没有找到匹配的记录"), this);
    m_hint->setAlignment(Qt::AlignCenter);
    m_hint->setStyleSheet(QStringLiteral("color:#8a8a8a;"));
    m_hint->setFixedHeight(20);
    m_hint->setVisible(false);

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(10, 10, 10, 10);
    lay->setSpacing(8);
    lay->addLayout(top);
    lay->addWidget(m_view, 1);
    lay->addWidget(m_hint);

    connect(btnFind, &QPushButton::clicked, this, [this]() {
        emit findRequested(m_search->text());
    });
    connect(m_search, &QLineEdit::returnPressed, this, [this]() {
        emit findRequested(m_search->text());
    });
    connect(m_search, &QLineEdit::textChanged, this, [this](const QString &t) {
        m_proxy->setFilterFixedString(t.trimmed());
        m_hint->setVisible(!t.trimmed().isEmpty() && m_proxy->rowCount() == 0);
    });
    connect(btnAdd, &QPushButton::clicked, this, &CrudPage::addRequested);
    connect(btnDel, &QPushButton::clicked, this, &CrudPage::deleteRequested);
    connect(btnEdit, &QPushButton::clicked, this, &CrudPage::editRequested);
    connect(btnBack, &QPushButton::clicked, this, &CrudPage::backRequested);
}

int CrudPage::selectedSourceRow() const
{
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) return -1;
    return m_proxy->mapToSource(idx).row();
}

void CrudPage::refresh()
{
    m_model->select();
    m_proxy->invalidate();
    m_hint->setVisible(!m_proxy->filterRegularExpression().pattern().isEmpty()
                       && m_proxy->rowCount() == 0);
}
