#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class QSqlTableModel;
class QLineEdit;
class CrudPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    // 登录
    void onLogin();
    void onRegister();
    void onBackToLogin();
    void onBackToWelcome();

    // 患者管理
    void onSearch();
    void onAddPatient();
    void onEditPatient();
    void onDeletePatient();
    void loadPatientTable();

    // 通用查询
    void onRunSql();

    // 选做：科室 / 医生 / 操作记录
    void onShowDepartments();
    void onShowDoctors();
    void onShowHistory();
    void appendHistory(const QString &event);

private:
    void setupExtras();       // 字体、表格、状态栏等
    void setupToolBar();      // 用代码往患者页顶部加工具栏控件
    void setupExtraPages();   // 科室 / 医生 / 操作记录三个通用列表页

    Ui::MainWindow *ui;
    QSqlTableModel *m_patientModel = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QString m_currentUser;
    CrudPage *m_deptPage = nullptr;
    CrudPage *m_doctorPage = nullptr;
    CrudPage *m_historyPage = nullptr;
};

#endif // MAINWINDOW_H
