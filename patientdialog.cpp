#include "patientdialog.h"
#include "ui_patientdialog.h"

#include "database.h"

#include <QDate>
#include <QDialogButtonBox>
#include <QLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>

PatientDialog::PatientDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::PatientDialog)
{
    ui->setupUi(this);
    setWindowTitle(QStringLiteral("患者信息"));

    ui->dateDob->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    ui->dateDob->setCalendarPopup(true);
    ui->dateDob->setDate(QDate(2000, 1, 1));

    ui->spinHeight->setRange(0, 250);
    ui->spinHeight->setDecimals(1);
    ui->spinHeight->setSuffix(QStringLiteral(" cm"));

    ui->spinWeight->setRange(0, 300);
    ui->spinWeight->setDecimals(1);
    ui->spinWeight->setSuffix(QStringLiteral(" kg"));

    ui->spinAge->setRange(0, 130);

    // 按钮文字中文化：不依赖 Qt 自带翻译包，任何机器上都显示中文
    if (auto *button = ui->buttonBox->button(QDialogButtonBox::Save))
        button->setText(QStringLiteral("保存(&S)"));
    if (auto *button = ui->buttonBox->button(QDialogButtonBox::Cancel))
        button->setText(QStringLiteral("取消(&C)"));

    // 让对话框高度贴合表单内容，不留大片空白
    if (layout())
        layout()->setSizeConstraint(QLayout::SetFixedSize);

    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &PatientDialog::accept);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &PatientDialog::reject);
}

PatientDialog::~PatientDialog()
{
    delete ui;
}

void PatientDialog::setIdEditable(bool editable)
{
    ui->editId->setReadOnly(!editable);
}

void PatientDialog::load(const QString &id)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "SELECT ID_CARD,NAME,SEX,DOB,HEIGHT,WEIGHT,MOBILEPHONE,AGE"
        " FROM Patient WHERE ID=?"));
    query.addBindValue(id);
    if (!query.exec() || !query.next()) {
        QMessageBox::warning(this, QStringLiteral("读取失败"),
                             query.lastError().text());
        return;
    }

    ui->editId->setText(id);
    ui->editId->setReadOnly(true);
    ui->editIdCard->setText(query.value(0).toString());
    ui->editName->setText(query.value(1).toString());
    ui->comboSex->setCurrentIndex(query.value(2).toInt() == 1 ? 1 : 0);

    const QDate dob = QDate::fromString(query.value(3).toString(), QStringLiteral("yyyy-MM-dd"));
    if (dob.isValid())
        ui->dateDob->setDate(dob);

    ui->spinHeight->setValue(query.value(4).toDouble());
    ui->spinWeight->setValue(query.value(5).toDouble());
    ui->editMobile->setText(query.value(6).toString());
    ui->spinAge->setValue(query.value(7).toInt());
}

void PatientDialog::accept()
{
    const QString id = ui->editId->text().trimmed();
    const QString name = ui->editName->text().trimmed();
    const QString idCard = ui->editIdCard->text().trimmed();
    const QString mobile = ui->editMobile->text().trimmed();

    if (id.isEmpty() || name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("校验失败"),
                             QStringLiteral("病历号和姓名不能为空。"));
        return;
    }
    if (idCard.length() != 18) {
        QMessageBox::warning(this, QStringLiteral("校验失败"),
                             QStringLiteral("身份证号必须是 18 位。"));
        return;
    }
    if (!mobile.isEmpty() && mobile.length() != 11) {
        QMessageBox::warning(this, QStringLiteral("校验失败"),
                             QStringLiteral("手机号应为 11 位（也可以留空）。"));
        return;
    }

    QDialog::accept();   // 校验通过才真正关窗
}

QString PatientDialog::id() const { return ui->editId->text().trimmed(); }
QString PatientDialog::name() const { return ui->editName->text().trimmed(); }
QString PatientDialog::idCard() const { return ui->editIdCard->text().trimmed(); }
QString PatientDialog::mobile() const { return ui->editMobile->text().trimmed(); }

QString PatientDialog::dob() const
{
    return ui->dateDob->date().toString(QStringLiteral("yyyy-MM-dd"));
}

int PatientDialog::sex() const { return ui->comboSex->currentIndex(); }
double PatientDialog::height() const { return ui->spinHeight->value(); }
double PatientDialog::weight() const { return ui->spinWeight->value(); }
int PatientDialog::age() const { return ui->spinAge->value(); }
