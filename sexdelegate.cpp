#include "sexdelegate.h"

#include <QComboBox>
#include <QLocale>
#include <QVariant>

QWidget *SexDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                   const QModelIndex &) const
{
    auto *box = new QComboBox(parent);
    box->addItem(QStringLiteral("女"));   // 0
    box->addItem(QStringLiteral("男"));   // 1
    return box;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    if (auto *box = qobject_cast<QComboBox *>(editor))
        box->setCurrentIndex(index.data(Qt::EditRole).toInt() == 1 ? 1 : 0);
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    if (auto *box = qobject_cast<QComboBox *>(editor))
        model->setData(index, box->currentIndex(), Qt::EditRole);
}

void SexDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                       const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}

QString SexDelegate::displayText(const QVariant &value, const QLocale &) const
{
    if (value.isNull())
        return QString();
    return value.toInt() == 1 ? QStringLiteral("男") : QStringLiteral("女");
}
