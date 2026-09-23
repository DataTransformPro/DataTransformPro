#ifndef DTP_FILTERTABLEDELEGATE_H
#define DTP_FILTERTABLEDELEGATE_H
#include <qstyleditemdelegate.h>

class FilterTableDelegate : public QStyledItemDelegate {
   public:
    explicit FilterTableDelegate(QObject* parent = nullptr);

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

    void setEditorData(QWidget* editor, const QModelIndex& index) const override;
};

#endif