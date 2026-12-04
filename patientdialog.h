#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>

QT_BEGIN_NAMESPACE
namespace Ui {
class PatientDialog;
}
QT_END_NAMESPACE

// 患者信息表单：新增与修改共用。修改时用 load(id) 把数据库里的值回填进来。
class PatientDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PatientDialog(QWidget *parent = nullptr);
    ~PatientDialog() override;

    void load(const QString &id);          // 从数据库读取一条记录并回填
    void setIdEditable(bool editable);     // 修改时病历号不允许改

    QString id() const;
    QString name() const;
    QString idCard() const;
    QString mobile() const;
    QString dob() const;                   // yyyy-MM-dd
    int sex() const;
    double height() const;
    double weight() const;
    int age() const;

protected:
    void accept() override;                // 关窗前做必填校验

private:
    Ui::PatientDialog *ui;
};

#endif // PATIENTDIALOG_H
