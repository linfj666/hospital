#ifndef CRUDPAGE_H
#define CRUDPAGE_H

#include <QWidget>

#include "recorddialog.h"

class QLineEdit;
class QSqlQueryModel;
class QTableView;

// 通用列表页：一个工具栏（返回/查找/添加/删除/修改）+ 一个表格。
// 科室、医生、操作记录三页都用它，靠 Config 区分。
class CrudPage : public QWidget
{
    Q_OBJECT

public:
    struct Config
    {
        QString table;              // 表名
        QStringList columns;        // 显示哪些列
        QStringList headers;        // 对应的中文表头
        QList<FieldSpec> fields;    // 新增/修改的表单字段（为空表示只读）
        QString keyColumn;          // 主键列，默认 columns.first()
        QString orderBy;            // 排序，如 "ID"
        QStringList searchColumns;  // 关键字模糊匹配这些列
        bool readOnly = false;      // 只读页（没有增删改按钮）
        QString customSelect;       // 需要 JOIN/别名时自定义 SELECT（要包含 columns 里的列名）
    };

    explicit CrudPage(const Config &config, QWidget *parent = nullptr);

    void refresh();                 // 重新查询并刷新表格

signals:
    void backRequested();           // 点“返回”
    void changed(const QString &event);   // 增删改成功后发出，用于写操作记录

private slots:
    void onAdd();
    void onEdit();
    void onDelete();
    void onSearch();

private:
    QString currentKey() const;

    Config m_config;
    QLineEdit *m_search = nullptr;
    QTableView *m_view = nullptr;
    QSqlQueryModel *m_model = nullptr;
};

#endif // CRUDPAGE_H
