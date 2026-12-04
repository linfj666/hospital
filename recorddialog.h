#ifndef RECORDDIALOG_H
#define RECORDDIALOG_H

#include <QDialog>
#include <QList>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class QFormLayout;
class QDialogButtonBox;

// 一个字段的描述：用它在对话框里自动生成对应控件
struct FieldSpec
{
    enum Kind { Text, Integer, Real, Combo };

    QString column;          // 数据库列名
    QString label;           // 界面上显示的名字
    Kind kind = Text;        // 控件类型
    bool required = false;   // 是否必填
    bool readOnly = false;   // 是否只读（如修改时的主键）
    QStringList comboTexts;  // Combo：下拉里显示的文字
    QVariantList comboValues;// Combo：文字对应的实际值
};

// 通用录入对话框：根据 FieldSpec 列表自动生成表单，科室/医生共用。
class RecordDialog : public QDialog
{
    Q_OBJECT

public:
    RecordDialog(const QString &title, const QList<FieldSpec> &fields,
                 QWidget *parent = nullptr);

    void setValues(const QVariantMap &values);   // 修改时回填
    QVariantMap values() const;                  // 取用户填写的结果

protected:
    void accept() override;                      // 关窗前做必填校验

private:
    QList<FieldSpec> m_fields;
    QVector<QWidget *> m_editors;
    QFormLayout *m_form = nullptr;
    QDialogButtonBox *m_buttons = nullptr;
};

#endif // RECORDDIALOG_H
