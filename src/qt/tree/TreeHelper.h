#ifndef DTP_TREEHELPER_H
#define DTP_TREEHELPER_H
#include <QTreeWidgetItem>
#include <string>

namespace dtp {

namespace tree {
std::string itemText(QTreeWidgetItem* item);

QTreeWidgetItem* findItem(QTreeWidget* tree, const std::string& text);

QTreeWidgetItem* findItem(QTreeWidget* tree, const char* text);
}  // namespace tree

}  // namespace dtp

#endif
