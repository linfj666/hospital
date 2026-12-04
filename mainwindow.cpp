#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "crudpage.h"
#include "database.h"
#include "patientdialog.h"
#include "sexdelegate.h"

#include <QAction>
#include <QDateTime>
#include <QFont>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QStringList>
#include <QToolBar>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setupExtras();
    setupToolBar();
    setupExtraPages();

    ui->stackedWidget->setCurrentWidget(ui->pageLogin);

    connect(ui->btnLogin, &QPushButton::clicked, this, &MainWindow::onLogin);
    connect(ui->editPwd, &QLineEdit::returnPressed, this, &MainWindow::onLogin);
    connect(ui->btnRegister, &QPushButton::clicked, this, &MainWindow::onRegister);

    connect(ui->btnPatient, &QPushButton::clicked, this, [this] {
        loadPatientTable();
        ui->stackedWidget->setCurrentWidget(ui->pagePatient);
    });
    connect(ui->btnDept, &QPushButton::clicked, this, &MainWindow::onShowDepartments);
    connect(ui->btnDoctor, &QPushButton::clicked, this, &MainWindow::onShowDoctors);
    connect(ui->btnHistory, &QPushButton::clicked, this, &MainWindow::onShowHistory);

    connect(ui->btnRunSql, &QPushButton::clicked, this, &MainWindow::onRunSql);
    connect(ui->editSql, &QLineEdit::returnPressed, this, &MainWindow::onRunSql);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupExtras()
{
    QFont title = ui->lblTitle->font();
    title.setPointSize(20);
    title.setBold(true);
    ui->lblTitle->setFont(title);

    QFont welcome = ui->lblWelcome->font();
    welcome.setPointSize(13);
    ui->lblWelcome->setFont(welcome);

    // 表格：整行选中、只读（改数据走对话框），最后一列自动拉伸
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->verticalHeader()->setVisible(false);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    // 性别是第 4 列（下标 3），用自定义代理显示/编辑
    ui->tableView->setItemDelegateForColumn(3, new SexDelegate(this));

    ui->viewResult->setAlternatingRowColors(true);
    ui->viewResult->horizontalHeader()->setStretchLastSection(true);

    // 文档要求：界面上显示学号与姓名
    auto *me = new QLabel(QStringLiteral("2024414300110  林福佳"), this);
    me->setToolTip(QStringLiteral("开发者信息"));
    statusBar()->addPermanentWidget(me);
    statusBar()->showMessage(QStringLiteral("请登录"), 2000);
}

// 工具栏用代码创建，并塞进“患者管理”页的顶部（满足“代码化添加控件”的要求）
void MainWindow::setupToolBar()
{
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("姓名 / 身份证 / 病历号"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMinimumWidth(220);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &MainWindow::onSearch);

    auto *bar = new QToolBar(this);
    bar->setMovable(false);
    bar->setToolButtonStyle(Qt::ToolButtonTextOnly);

    auto addAction = [this, bar](const QString &text, void (MainWindow::*slot)()) {
        QAction *act = bar->addAction(text);
        connect(act, &QAction::triggered, this, slot);
    };

    addAction(QStringLiteral("← 返回"), &MainWindow::onBackToWelcome);
    bar->addSeparator();
    bar->addWidget(m_searchEdit);
    addAction(QStringLiteral("查找"), &MainWindow::onSearch);
    bar->addSeparator();
    addAction(QStringLiteral("添加"), &MainWindow::onAddPatient);
    addAction(QStringLiteral("删除"), &MainWindow::onDeletePatient);
    addAction(QStringLiteral("修改"), &MainWindow::onEditPatient);
    bar->addSeparator();
    addAction(QStringLiteral("退出登录"), &MainWindow::onBackToLogin);

    if (auto *layout = qobject_cast<QVBoxLayout *>(ui->pagePatient->layout()))
        layout->insertWidget(0, bar);
}

// 选做部分：科室 / 医生 / 操作记录，三个页面都用通用的 CrudPage
void MainWindow::setupExtraPages()
{
    // ---- 科室管理：完整增删改查 ----
    CrudPage::Config dept;
    dept.table = QStringLiteral("Department");
    dept.columns = {QStringLiteral("ID"), QStringLiteral("NAME")};
    dept.headers = {QStringLiteral("科室编号"), QStringLiteral("科室名称")};
    dept.fields = {
        {QStringLiteral("ID"), QStringLiteral("科室编号"), FieldSpec::Text, true, false, {}, {}},
        {QStringLiteral("NAME"), QStringLiteral("科室名称"), FieldSpec::Text, true, false, {}, {}},
    };
    dept.orderBy = QStringLiteral("ID");
    dept.searchColumns = {QStringLiteral("ID"), QStringLiteral("NAME")};

    m_deptPage = new CrudPage(dept, this);
    m_deptPage->setObjectName(QStringLiteral("pageDepartment"));
    ui->stackedWidget->addWidget(m_deptPage);

    // ---- 医生管理：所属科室用下拉框选，库里存科室 ID ----
    QStringList deptTexts;
    QVariantList deptValues;
    {
        QSqlQuery query(Database::instance().db());
        if (query.exec(QStringLiteral("SELECT ID, NAME FROM Department ORDER BY ID"))) {
            while (query.next()) {
                deptTexts << QStringLiteral("%1（%2）").arg(query.value(1).toString(),
                                                           query.value(0).toString());
                deptValues << query.value(0);
            }
        }
    }

    CrudPage::Config doctor;
    doctor.table = QStringLiteral("Doctor");
    doctor.columns = {QStringLiteral("ID"), QStringLiteral("EMPLOYEEENO"),
                      QStringLiteral("NAME"), QStringLiteral("DEPARTMENT_NAME")};
    doctor.headers = {QStringLiteral("医生编号"), QStringLiteral("工号"),
                      QStringLiteral("姓名"), QStringLiteral("所属科室")};
    doctor.customSelect = QStringLiteral(
        "SELECT d.ID AS ID, d.EMPLOYEEENO AS EMPLOYEEENO, d.NAME AS NAME,"
        " IFNULL(p.NAME,'-') AS DEPARTMENT_NAME"
        " FROM Doctor d LEFT JOIN Department p ON p.ID = d.DEPARTMENT_ID");
    doctor.fields = {
        {QStringLiteral("ID"), QStringLiteral("医生编号"), FieldSpec::Text, true, false, {}, {}},
        {QStringLiteral("EMPLOYEEENO"), QStringLiteral("工号"), FieldSpec::Text, true, false, {}, {}},
        {QStringLiteral("NAME"), QStringLiteral("姓名"), FieldSpec::Text, true, false, {}, {}},
        {QStringLiteral("DEPARTMENT_ID"), QStringLiteral("所属科室"), FieldSpec::Combo, true, false,
         deptTexts, deptValues},
    };
    doctor.orderBy = QStringLiteral("d.ID");
    // 注意：这里做了 JOIN，Doctor 和 Department 都有 ID/NAME，
    // 搜索条件必须带表别名（d.），否则 SQLite 会报 ambiguous column name。
    doctor.searchColumns = {QStringLiteral("d.ID"), QStringLiteral("d.EMPLOYEEENO"),
                            QStringLiteral("d.NAME")};

    m_doctorPage = new CrudPage(doctor, this);
    m_doctorPage->setObjectName(QStringLiteral("pageDoctor"));
    ui->stackedWidget->addWidget(m_doctorPage);

    // ---- 操作记录：只读列表 + 关键字过滤 ----
    CrudPage::Config history;
    history.table = QStringLiteral("History");
    history.columns = {QStringLiteral("TIMESTAMP"), QStringLiteral("USER_ID"),
                       QStringLiteral("EVENT")};
    history.headers = {QStringLiteral("时间"), QStringLiteral("用户"), QStringLiteral("操作内容")};
    history.fields = {};
    history.readOnly = true;
    history.orderBy = QStringLiteral("TIMESTAMP DESC, ID DESC");
    history.searchColumns = {QStringLiteral("USER_ID"), QStringLiteral("EVENT")};

    m_historyPage = new CrudPage(history, this);
    m_historyPage->setObjectName(QStringLiteral("pageHistory"));
    ui->stackedWidget->addWidget(m_historyPage);

    for (CrudPage *page : {m_deptPage, m_doctorPage, m_historyPage}) {
        connect(page, &CrudPage::backRequested, this, [this] {
            ui->stackedWidget->setCurrentWidget(ui->pageWelcome);
        });
        connect(page, &CrudPage::changed, this, &MainWindow::appendHistory);
    }
}

// 写一条操作记录（失败也不影响主流程）
void MainWindow::appendHistory(const QString &event)
{
    static int seq = 0;
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "INSERT INTO History(ID,USER_ID,EVENT,TIMESTAMP)"
        " VALUES(?,?,?,datetime('now','localtime'))"));
    query.addBindValue(QStringLiteral("H%1%2")
                           .arg(QDateTime::currentMSecsSinceEpoch())
                           .arg(++seq));
    query.addBindValue(m_currentUser.isEmpty() ? QStringLiteral("-") : m_currentUser);
    query.addBindValue(event);
    query.exec();
}

// ---------------------------------------------------------------- 登录

void MainWindow::onLogin()
{
    const QString user = ui->editUser->text().trimmed();
    const QString pwd = ui->editPwd->text();

    if (user.isEmpty() || pwd.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("用户名和密码不能为空。"));
        return;
    }

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "SELECT FULLNAME FROM User WHERE USERNAME=? AND PASSWORD=?"));
    query.addBindValue(user);
    query.addBindValue(pwd);

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("数据库错误"), query.lastError().text());
        return;
    }

    if (!query.next()) {
        QMessageBox::warning(this, QStringLiteral("登录失败"),
                             QStringLiteral("用户名或密码错误，请重新输入。"));
        ui->editPwd->selectAll();
        ui->editPwd->setFocus();
        return;
    }

    m_currentUser = query.value(0).toString();
    ui->editPwd->clear();
    loadPatientTable();
    appendHistory(QStringLiteral("登录成功：%1").arg(user));
    ui->stackedWidget->setCurrentWidget(ui->pageWelcome);
    statusBar()->showMessage(QStringLiteral("欢迎，%1").arg(m_currentUser), 5000);
}

void MainWindow::onRegister()
{
    const QString user = ui->editUser->text().trimmed();
    const QString pwd = ui->editPwd->text();

    if (user.isEmpty() || pwd.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("请先填写要注册的用户名和密码。"));
        return;
    }

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "INSERT INTO User(ID,FULLNAME,USERNAME,PASSWORD) VALUES(?,?,?,?)"));
    query.addBindValue(QStringLiteral("U%1").arg(QDateTime::currentMSecsSinceEpoch()));
    query.addBindValue(user);
    query.addBindValue(user);
    query.addBindValue(pwd);

    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("注册失败"),
                             query.lastError().text());
        return;
    }
    QMessageBox::information(this, QStringLiteral("注册成功"),
                             QStringLiteral("账号 %1 已创建，现在可以直接登录。").arg(user));
}

void MainWindow::onBackToLogin()
{
    m_currentUser.clear();
    ui->editPwd->clear();
    ui->stackedWidget->setCurrentWidget(ui->pageLogin);
    statusBar()->showMessage(QStringLiteral("已退出登录"), 3000);
}

void MainWindow::onBackToWelcome()
{
    ui->stackedWidget->setCurrentWidget(ui->pageWelcome);
}

// ---------------------------------------------------------------- 患者列表

void MainWindow::loadPatientTable()
{
    if (!m_patientModel) {
        m_patientModel = new QSqlTableModel(this, Database::instance().db());
        m_patientModel->setTable(QStringLiteral("Patient"));
        m_patientModel->setEditStrategy(QSqlTableModel::OnManualSubmit);
        m_patientModel->setSort(0, Qt::AscendingOrder);
        ui->tableView->setModel(m_patientModel);
    }

    m_patientModel->select();
    if (m_patientModel->lastError().isValid()) {
        QMessageBox::warning(this, QStringLiteral("查询失败"),
                             m_patientModel->lastError().text());
        return;
    }

    const QStringList headers{
        QStringLiteral("病历号"), QStringLiteral("身份证"), QStringLiteral("姓名"),
        QStringLiteral("性别"), QStringLiteral("出生日期"), QStringLiteral("身高"),
        QStringLiteral("体重"), QStringLiteral("手机号"), QStringLiteral("年龄"),
        QStringLiteral("建档时间")};
    for (int i = 0; i < headers.size(); ++i)
        m_patientModel->setHeaderData(i, Qt::Horizontal, headers.at(i));

    ui->tableView->resizeColumnsToContents();
    statusBar()->showMessage(QStringLiteral("共 %1 条记录").arg(m_patientModel->rowCount()), 3000);
}

void MainWindow::onSearch()
{
    if (!m_patientModel)
        loadPatientTable();

    QString keyword = m_searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        m_patientModel->setFilter(QString());
    } else {
        keyword.replace(QLatin1Char('\''), QLatin1String("''"));   // 单引号转义
        m_patientModel->setFilter(QStringLiteral(
            "NAME LIKE '%%1%' OR ID_CARD LIKE '%%1%' OR ID LIKE '%%1%'").arg(keyword));
    }

    m_patientModel->select();
    if (m_patientModel->rowCount() == 0)
        statusBar()->showMessage(QStringLiteral("没有匹配的记录，请换个关键字"), 5000);
    else
        statusBar()->showMessage(QStringLiteral("匹配 %1 条").arg(m_patientModel->rowCount()), 3000);
}

void MainWindow::onAddPatient()
{
    PatientDialog dlg(this);
    dlg.setIdEditable(true);
    if (dlg.exec() != QDialog::Accepted)
        return;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "INSERT INTO Patient(ID,ID_CARD,NAME,SEX,DOB,HEIGHT,WEIGHT,MOBILEPHONE,AGE)"
        " VALUES(?,?,?,?,?,?,?,?,?)"));
    query.addBindValue(dlg.id());
    query.addBindValue(dlg.idCard());
    query.addBindValue(dlg.name());
    query.addBindValue(dlg.sex());
    query.addBindValue(dlg.dob());
    query.addBindValue(dlg.height());
    query.addBindValue(dlg.weight());
    query.addBindValue(dlg.mobile());
    query.addBindValue(dlg.age());

    if (!query.exec()) {
        // 主键重复 / 身份证唯一约束冲突都会走到这里
        QMessageBox::warning(this, QStringLiteral("添加失败"), query.lastError().text());
        return;
    }

    loadPatientTable();
    appendHistory(QStringLiteral("新增患者：%1 %2").arg(dlg.id(), dlg.name()));
    statusBar()->showMessage(QStringLiteral("已添加：%1").arg(dlg.name()), 3000);
}

void MainWindow::onEditPatient()
{
    if (!m_patientModel)
        return;

    const int row = ui->tableView->currentIndex().row();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格里选中要修改的患者。"));
        return;
    }

    const QString id = m_patientModel->record(row).value(QStringLiteral("ID")).toString();

    PatientDialog dlg(this);
    dlg.load(id);
    if (dlg.exec() != QDialog::Accepted)
        return;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "UPDATE Patient SET ID_CARD=?,NAME=?,SEX=?,DOB=?,HEIGHT=?,WEIGHT=?,"
        "MOBILEPHONE=?,AGE=? WHERE ID=?"));
    query.addBindValue(dlg.idCard());
    query.addBindValue(dlg.name());
    query.addBindValue(dlg.sex());
    query.addBindValue(dlg.dob());
    query.addBindValue(dlg.height());
    query.addBindValue(dlg.weight());
    query.addBindValue(dlg.mobile());
    query.addBindValue(dlg.age());
    query.addBindValue(id);

    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("修改失败"), query.lastError().text());
        return;
    }

    loadPatientTable();
    appendHistory(QStringLiteral("修改患者：%1").arg(id));
    statusBar()->showMessage(QStringLiteral("已修改：%1").arg(id), 3000);
}

void MainWindow::onDeletePatient()
{
    if (!m_patientModel)
        return;

    const int row = ui->tableView->currentIndex().row();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格里选中要删除的患者。"));
        return;
    }

    const QSqlRecord record = m_patientModel->record(row);
    const QString id = record.value(QStringLiteral("ID")).toString();
    const QString name = record.value(QStringLiteral("NAME")).toString();

    const auto answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定删除患者“%1”（%2）吗？\n删除后无法恢复。").arg(name, id),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("DELETE FROM Patient WHERE ID=?"));
    query.addBindValue(id);

    if (!query.exec()) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), query.lastError().text());
        return;
    }

    loadPatientTable();
    appendHistory(QStringLiteral("删除患者：%1 %2").arg(id, name));
    statusBar()->showMessage(QStringLiteral("已删除：%1").arg(name), 3000);
}

// ---------------------------------------------------------------- 通用查询

void MainWindow::onRunSql()
{
    const QString sql = ui->editSql->text().trimmed();
    if (sql.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请输入一条 SELECT 语句。"));
        return;
    }
    if (!sql.startsWith(QStringLiteral("select"), Qt::CaseInsensitive)) {
        QMessageBox::warning(this, QStringLiteral("只读查询"),
                             QStringLiteral("这里只允许执行 SELECT，防止误删数据。"));
        return;
    }

    auto *model = new QSqlQueryModel(ui->viewResult);
    model->setQuery(sql, Database::instance().db());
    if (model->lastError().isValid()) {
        QMessageBox::warning(this, QStringLiteral("SQL 错误"), model->lastError().text());
        delete model;
        return;
    }
    ui->viewResult->setModel(model);   // 视图接管所有权，上一份 model 会被释放
    statusBar()->showMessage(QStringLiteral("查询返回 %1 行").arg(model->rowCount()), 3000);
}

// ---------------------------------------------------------------- 选做：科室 / 医生 / 操作记录

void MainWindow::onShowDepartments()
{
    if (!m_deptPage)
        return;
    m_deptPage->refresh();
    ui->stackedWidget->setCurrentWidget(m_deptPage);
}

void MainWindow::onShowDoctors()
{
    if (!m_doctorPage)
        return;
    m_doctorPage->refresh();
    ui->stackedWidget->setCurrentWidget(m_doctorPage);
}

void MainWindow::onShowHistory()
{
    if (!m_historyPage)
        return;
    m_historyPage->refresh();
    ui->stackedWidget->setCurrentWidget(m_historyPage);
}
