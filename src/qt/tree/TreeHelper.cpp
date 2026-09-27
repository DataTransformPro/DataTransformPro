#include "TreeHelper.h"
#include <QTreeWidget>

namespace dtp {

namespace tree {

std::string itemText(QTreeWidgetItem* item) {
    return item->text(0).toStdString();
}

// returns null if not found
QTreeWidgetItem* findItem(QTreeWidget* tree, const std::string& text) {
    return findItem(tree, text.c_str());
}

// returns null if not found
QTreeWidgetItem* findItem(QTreeWidget* tree, const char* text) {
    QList<QTreeWidgetItem*> items = tree->findItems(text, Qt::MatchExactly | Qt::MatchRecursive, 0);
    if (!items.isEmpty()) {
        return items.first();
    }
    return nullptr;
}

}  // namespace tree

}  // namespace dtp
