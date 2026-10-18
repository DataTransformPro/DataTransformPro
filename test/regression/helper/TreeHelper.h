#ifndef TREEHELPER_H
#define TREEHELPER_H

#include <QTreeWidgetItem>
#include <vector>

#include "model/FileGroup.h"
#include "model/dataframe/DataFrame.h"
#include "qt/tree/WorkspaceTree.h"

// child of invisible root
QTreeWidgetItem* treeTopItem(QTreeWidget* tree);

std::vector<QTreeWidgetItem*> treeItemChildren(QTreeWidgetItem* item);

std::string itemName(const QTreeWidgetItem* item);

std::vector<std::string> toItemNames(const std::vector<QTreeWidgetItem*>& items);

QTreeWidgetItem* treeItem(QTreeWidgetItem* parent, const std::string& childItem);

QTreeWidgetItem* selectTreeItem(QTreeWidget* workspaceTree, QTreeWidgetItem* parent, const std::string& name);

std::vector<std::string> sortedDataFrames(dtp::DataFrameVectorPtr all);

std::vector<std::string> sortedGroups(const dtp::FileGroupVector& all);

void dragDrop(dtp::WorkspaceTree* tree, QTreeWidgetItem* dragged, QTreeWidgetItem* target);

#endif