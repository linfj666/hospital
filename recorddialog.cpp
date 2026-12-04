#include "recorddialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

RecordDialog::RecordDialog(const QString &title, const QList<FieldSpec> &fields,
                           QWidget *parent)
    : QDialog(parent)
    , m_fields(fields)
{
    setWindowTitle(title);

    m_form = new QFormLayout;
    for (const FieldSpec &field : m_fields) {
        QWidget *editor = nullptr;
        switch (field.kind) {
        case FieldSpec::Integer: {
            auto *spin = new QSpinBox(this);
            spin->setRange(0, 999999);
            editor = spin;
            break;
        }
        case FieldSpec::Real: {
            auto *spin = new QDoubleSpinBox(this);
            spin->setRange(0, 999999);
            spin->setDecimals(1);
            editor = spin;
            break;
        }
        case FieldSpec::Combo: {
            auto *box = new QComboBox(this);
            for (int i = 0; i < field.comboTexts.size(); ++i)
                box->addItem(field.comboTexts.at(i),
                             i < field.comboValues.size() ? field.comboValues.at(i)
                                                          : field.comboTexts.at(i));
            editor = box;
            break;
        }
        case FieldSpec::Text:
        default: {
            auto *edit = new QLineEdit(this);
            edit->setReadOnly(field.readOnly);
            editor = edit;
            break;
        }
        }

        m_editors.append(editor);
        m_form->addRow(field.label, editor);
    }

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    if (auto *button = m_buttons->button(QDialogButtonBox::Save))
        button->setText(QStringLiteral("保存(&S)"));
    if (auto *button = m_buttons->button(QDialogButtonBox::Cancel))
        button->setText(QStringLiteral("取消(&C)"));

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(m_form);
    layout->addWidget(m_buttons);

    connect(m_buttons, &QDialogButtonBox::accepted, this, &RecordDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &RecordDialog::reject);
}

void RecordDialog::setValues(const QVariantMap &values)
{
    for (int i = 0; i < m_fields.size(); ++i) {
        const FieldSpec &field = m_fields.at(i);
        const QVariant value = values.value(field.column);
        QWidget *editor = m_editors.at(i);

        switch (field.kind) {
        case FieldSpec::Integer:
            if (auto *spin = qobject_cast<QSpinBox *>(editor))
                spin->setValue(value.toInt());
            break;
        case FieldSpec::Real:
            if (auto *spin = qobject_cast<QDoubleSpinBox *>(editor))
                spin->setValue(value.toDouble());
            break;
        case FieldSpec::Combo:
            if (auto *box = qobject_cast<QComboBox *>(editor)) {
                const int index = box->findData(value);
                box->setCurrentIndex(index < 0 ? 0 : index);
            }
            break;
        case FieldSpec::Text:
        default:
            if (auto *edit = qobject_cast<QLineEdit *>(editor))
                edit->setText(value.toString());
            break;
        }
    }
}

QVariantMap RecordDialog::values() const
{
    QVariantMap result;
    for (int i = 0; i < m_fields.size(); ++i) {
        const FieldSpec &field = m_fields.at(i);
        QWidget *editor = m_editors.at(i);

        switch (field.kind) {
        case FieldSpec::Integer:
            result.insert(field.column, qobject_cast<QSpinBox *>(editor)->value());
            break;
        case FieldSpec::Real:
            result.insert(field.column, qobject_cast<QDoubleSpinBox *>(editor)->value());
            break;
        case FieldSpec::Combo:
            result.insert(field.column,
                          qobject_cast<QComboBox *>(editor)->currentData());
            break;
        case FieldSpec::Text:
        default:
            result.insert(field.column,
                          qobject_cast<QLineEdit *>(editor)->text().trimmed());
            break;
        }
    }
    return result;
}

void RecordDialog::accept()
{
    for (int i = 0; i < m_fields.size(); ++i) {
        const FieldSpec &field = m_fields.at(i);
        if (!field.required)
            continue;

        QWidget *editor = m_editors.at(i);
        bool empty = false;
        if (auto *edit = qobject_cast<QLineEdit *>(editor))
            empty = edit->text().trimmed().isEmpty();
        else if (auto *box = qobject_cast<QComboBox *>(editor))
            empty = box->currentIndex() < 0;

        if (empty) {
            QMessageBox::warning(this, QStringLiteral("校验失败"),
                                 QStringLiteral("“%1”不能为空。").arg(field.label));
            editor->setFocus();
            return;
        }
    }
    QDialog::accept();
}
