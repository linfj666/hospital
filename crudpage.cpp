#include "crudpage.h"

#include "database.h"

#include <QAction>
#include <QHeaderView>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QSqlRecord>
#include <QStatusBar>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

CrudPage::CrudPage(const Config &config, QWidget *parent)
    : QWidget(parent)
    , m_config(config)
{
    if (m_config.keyColumn.isEmpty() && !m_config.columns.isEmpty())
        m_config.keyColumn = m_config.columns.first();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);

    auto *bar = new QToolBar(this);
    bar->setMovable(false);
    bar->setToolButtonStyle(Qt::ToolButtonTextOnly);

    QAction *backAction = bar->addAction(QStringLiteral("← 返回"));
    connect(backAction, &QAction::triggered, this, &CrudPage::backRequested);

    m_search = new QLineEdit(this);
    m_search->setObjectName(QStringLiteral("crudSearch"));
    m_search->setPlaceholderText(m_config.readOnly
                                     ? QStringLiteral("按用户或操作内容过滤")
                                     : QStringLiteral("输入关键字后回车"));
    m_search->setClearButtonEnabled(true);
    m_search->setMinimumWidth(200);
    connect(m_search, &QLineEdit::returnPressed, this, &CrudPage::onSearch);

    bar->addSeparator();
    bar->addWidget(m_search);
    QAction *searchAction = bar->addAction(QStringLiteral("查找"));
    connect(searchAction, &QAction::triggered, this, &CrudPage::onSearch);

    if (!m_config.readOnly) {
        bar->addSeparator();
        QAction *addAction = bar->addAction(QStringLiteral("添加"));
        connect(addAction, &QAction::triggered, this, &CrudPage::onAdd);
        QAction *deleteAction = bar->addAction(QStringLiteral("删除"));
        connect(deleteAction, &QAction::triggered, this, &CrudPage::onDelete);
        QAction *editAction = bar->addAction(QStringLiteral("修改"));
        connect(editAction, &QAction::triggered, this, &CrudPage::onEdit);
    }

    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("crudView"));
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setStretchLastSection(true);

    m_model = new QSqlQueryModel(this);
    m_view->setModel(m_model);

    layout->addWidget(bar);
    layout->addWidget(m_view);

    refresh();
}

void CrudPage::refresh()
{
    QString sql = m_config.customSelect.isEmpty()
                      ? QStringLiteral("SELECT %1 FROM %2")
                            .arg(m_config.columns.join(QStringLiteral(", ")), m_config.table)
                      : m_config.customSelect;

    const QString keyword = m_search ? m_search->text().trimmed() : QString();
    if (!keyword.isEmpty() && !m_config.searchColumns.isEmpty()) {
        QString safe = keyword;
        safe.replace(QLatin1Char('\''), QLatin1String("''"));   // 转义单引号

        QStringList likes;
        for (const QString &column : m_config.searchColumns)
            likes << QStringLiteral("%1 LIKE '%%2%'").arg(column, safe);
        sql += QStringLiteral(" WHERE ") + likes.join(QStringLiteral(" OR "));
    }

    if (!m_config.orderBy.isEmpty())
        sql += QStringLiteral(" ORDER BY ") + m_config.orderBy;

    m_model->setQuery(sql, Database::instance().db());
    if (m_model->lastError().isValid()) {
        QMessageBox::warning(this, QStringLiteral("查询失败"), m_model->lastError().text());
        return;
    }

    for (int i = 0; i < m_config.headers.size() && i < m_model->columnCount(); ++i)
        m_model->setHeaderData(i, Qt::Horizontal, m_config.headers.at(i));

    m_view->resizeColumnsToContents();

    if (auto *main = qobject_cast<QMainWindow *>(window()))
        main->statusBar()->showMessage(QStringLiteral("共 %1 条记录").arg(m_model->rowCount()), 3000);
}

QString CrudPage::currentKey() const
{
    const QModelIndex index = m_view->currentIndex();
    if (!index.isValid())
        return QString();
    return m_model->record(index.row()).value(m_config.keyColumn).toString();
}

void CrudPage::onSearch()
{
    refresh();
    if (m_model->rowCount() == 0)
        QMessageBox::information(this, QStringLiteral("查询"),
                                 QStringLiteral("没有符合条件的记录。"));
}

void CrudPage::onAdd()
{
    RecordDialog dialog(QStringLiteral("新增记录"), m_config.fields, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QVariantMap values = dialog.values();
    QStringList columns;
    QStringList placeholders;
    for (const FieldSpec &field : m_config.fields) {
        columns << field.column;
        placeholders << QStringLiteral("?");
    }

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("INSERT INTO %1(%2) VALUES(%3)")
                      .arg(m_config.table,
                           columns.join(QStringLiteral(", ")),
                           placeholders.join(QStringLiteral(", "))));
    for (const FieldSpec &field : m_config.fields)
        query.addBindValue(values.value(field.column));

    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("新增失败"), query.lastError().text());
        return;
    }

    refresh();
    emit changed(QStringLiteral("新增 %1：%2").arg(m_config.table,
                                                   values.value(m_config.keyColumn).toString()));
}

void CrudPage::onEdit()
{
    const QString key = currentKey();
    if (key.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格里选中一行。"));
        return;
    }

    QSqlQuery select(Database::instance().db());
    select.prepare(QStringLiteral("SELECT * FROM %1 WHERE %2=?")
                       .arg(m_config.table, m_config.keyColumn));
    select.addBindValue(key);
    if (!select.exec() || !select.next()) {
        QMessageBox::warning(this, QStringLiteral("读取失败"), select.lastError().text());
        return;
    }

    QVariantMap values;
    const QSqlRecord record = select.record();
    for (int i = 0; i < record.count(); ++i)
        values.insert(record.fieldName(i), record.value(i));

    // 修改时主键不允许改
    QList<FieldSpec> fields = m_config.fields;
    for (FieldSpec &field : fields) {
        if (field.column == m_config.keyColumn)
            field.readOnly = true;
    }

    RecordDialog dialog(QStringLiteral("修改记录"), fields, this);
    dialog.setValues(values);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QVariantMap newValues = dialog.values();
    QStringList assignments;
    for (const FieldSpec &field : m_config.fields) {
        if (field.column != m_config.keyColumn)
            assignments << QStringLiteral("%1=?").arg(field.column);
    }

    QSqlQuery update(Database::instance().db());
    update.prepare(QStringLiteral("UPDATE %1 SET %2 WHERE %3=?")
                       .arg(m_config.table,
                            assignments.join(QStringLiteral(", ")),
                            m_config.keyColumn));
    for (const FieldSpec &field : m_config.fields) {
        if (field.column != m_config.keyColumn)
            update.addBindValue(newValues.value(field.column));
    }
    update.addBindValue(key);

    if (!update.exec()) {
        QMessageBox::warning(this, QStringLiteral("修改失败"), update.lastError().text());
        return;
    }

    refresh();
    emit changed(QStringLiteral("修改 %1：%2").arg(m_config.table, key));
}

void CrudPage::onDelete()
{
    const QString key = currentKey();
    if (key.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格里选中一行。"));
        return;
    }

    const auto answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定删除 %1 中编号为“%2”的记录吗？").arg(m_config.table, key),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("DELETE FROM %1 WHERE %2=?").arg(m_config.table, m_config.keyColumn));
    query.addBindValue(key);
    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), query.lastError().text());
        return;
    }

    refresh();
    emit changed(QStringLiteral("删除 %1：%2").arg(m_config.table, key));
}
