#include "FilterTableDelegate.h"

#include <QLineEdit>
#include <qstyleditemdelegate.h>

namespace dtp {

FilterTableDelegate::FilterTableDelegate(QObject* parent) : QStyledItemDelegate(parent) {
}

QWidget* FilterTableDelegate::createEditor(QWidget* parent, const QStyleOptionViewItem& option, const QModelIndex& index) const {
    QLineEdit* editor = new QLineEdit(parent);
    // Don't select all text when entering edit mode
    editor->setProperty("selectAllOnFocus", false);
    return editor;
}

void FilterTableDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const {
    QLineEdit* lineEdit = qobject_cast<QLineEdit*>(editor);
    if (lineEdit) {
        QString value = index.model()->data(index, Qt::DisplayRole).toString();
        lineEdit->setText(value);
        // Position cursor at end instead of selecting all
        lineEdit->setCursorPosition(value.length());
    }
}

}  // namespace dtp
