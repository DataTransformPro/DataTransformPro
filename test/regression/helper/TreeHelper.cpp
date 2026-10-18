#include "../helper/TreeHelper.h"

#include <qeventloop.h>
#include <QApplication>

#include "model/Workspace.h"
#include "qt/tree/WorkspaceTree.h"

QTreeWidgetItem* treeTopItem(QTreeWidget* tree) {
    const QTreeWidgetItem* root = tree->invisibleRootItem();
    return root->child(0);
}

std::vector<QTreeWidgetItem*> treeItemChildren(QTreeWidgetItem* item) {
    std::vector<QTreeWidgetItem*> childItems;
    for (int i = 0; i < item->childCount(); i++) {
        childItems.emplace_back(item->child(i));
    }
    return childItems;
}

std::string itemName(const QTreeWidgetItem* item) {
    // if (item == nullptr)
    //     throw RegressionException("Tree item was null. itemName() failed.");
    return item->text(0).toStdString();
}

std::vector<std::string> toItemNames(const std::vector<QTreeWidgetItem*>& items) {
    std::vector<std::string> names;
    for (auto item : items) {
        names.emplace_back(itemName(item));
    }
    return names;
}

QTreeWidgetItem* treeItem(QTreeWidgetItem* parent, const std::string& childItem) {
    for (int i = 0; i < parent->childCount(); i++) {
        QTreeWidgetItem* child = parent->child(i);
        if (child->text(0).toStdString() == childItem) {
            return child;
        }
    }
    return nullptr;
}

QTreeWidgetItem* selectTreeItem(QTreeWidget* workspaceTree, QTreeWidgetItem* parent, const std::string& name) {
    // click on item in tree
    QTreeWidgetItem* genItem = treeItem(parent, name);
    assert(genItem->text(0) == name);

    // it appears both of these fire correct events......maybe
    workspaceTree->setCurrentItem(genItem);
    genItem->setSelected(true);

    // Process pending events to ensure UI updates
    QApplication::processEvents(QEventLoop::AllEvents);

    return genItem;
}

std::vector<std::string> sortedDataFrames(dtp::DataFrameVectorPtr all) {
    // Convert to sorted list of dataframe names
    std::vector<std::string> sortedNames;
    for (const auto& frame : *all) {
        sortedNames.push_back(frame->name());
    }
    std::ranges::sort(sortedNames);
    return sortedNames;
}

std::vector<std::string> sortedGroups(const dtp::FileGroupVector& all) {
    // Convert to sorted list of dataframe names
    std::vector<std::string> sortedNames;
    for (const auto& group : all) {
        sortedNames.push_back(group->name());
    }
    std::ranges::sort(sortedNames);
    return sortedNames;
}

namespace {
// exposes the protected WorkspaceTree::dropEvent so it can be called through a member pointer on the real tree
struct DropAccess : dtp::WorkspaceTree {
    using dtp::WorkspaceTree::dropEvent;
};
}  // namespace

/**
 *
 * @param tree Simulate drag and drop, by just dropping at event on destination tree item.
 * QApplication discards a QDropEvent sent outside a real QDrag, so the event goes straight to dropEvent().
 * @param dragged
 * @param target
 */
void dragDrop(dtp::WorkspaceTree* tree, QTreeWidgetItem* dragged, QTreeWidgetItem* target) {
    QPoint targetPt = tree->visualItemRect(target).center();
    tree->setCurrentItem(dragged);
    QDropEvent event(targetPt, Qt::LinkAction, nullptr, Qt::LeftButton, Qt::NoModifier);
    (tree->*(&DropAccess::dropEvent))(&event);
    QApplication::processEvents(QEventLoop::AllEvents);
}
