#include "TestTree.h"

#include <iostream>
#include <qtestcase.h>
#include <qtestmouse.h>

#include "ui_DataTransformPro.h"
#include "../../../src/app/DataTransformPro.h"

#include "../helper/TreeHelper.h"
#include "qt/DataFrameTab.h"
#include "qt/tree/WorkspaceNode.h"

TestTree::TestTree(const std::shared_ptr<QApplication>& app) : FullApplicationTest(app) {
}

void TestTree::initTestCase() {
}

void TestTree::cleanupTestCase() const {
}

void TestTree::dataFramesLoaded() const {
    dtp::WorkspaceTree* tree = _ui->workspaceTree;
    const dtp::WorkspacePtr ws = _pro->fileController().workspace();

    // dataframes
    dtp::WorkspaceTreeItemRawPtr dataFrames = tree->dataFramesItem();
    int frameNodeCount = dataFrames->childCount();

    QVERIFY(frameNodeCount == ws->dataFrameCount());
    QVERIFY(frameNodeCount == 3);

    // each df
    std::vector<QTreeWidgetItem*> frameNodes = treeItemChildren(dataFrames);
    std::vector<std::string> expectedFrames = sortedDataFrames(ws->allDataFrames());

    for (int i = 0; i < frameNodes.size(); i++) {
        QVERIFY(itemName(frameNodes[i]) == expectedFrames[i]);
    }
}

void TestTree::groupsLoaded() const {
    dtp::WorkspaceTree* tree = _ui->workspaceTree;
    const dtp::WorkspacePtr ws = _pro->fileController().workspace();

    // groups
    dtp::WorkspaceTreeItemRawPtr groups = tree->groupsItem();
    int groupNodeCount = groups->childCount();

    QVERIFY(groupNodeCount == ws->groupCount());
    QVERIFY(groupNodeCount == 2);

    // each df
    std::vector<QTreeWidgetItem*> groupNodes = treeItemChildren(groups);
    std::vector<std::string> expectedGroup = sortedGroups(ws->allGroups());

    for (int i = 0; i < groupNodes.size(); i++) {
        QVERIFY(groupNodes[i]->text(0) == expectedGroup[i]);
    }
}

void TestTree::selectedDataFrameTabShown() const {
    const std::string dataframe("observed_cna_40");

    dtp::WorkspaceTree* tree = _ui->workspaceTree;

    QTreeWidgetItem* frames = tree->dataFramesItem();
    frames->setSelected(false);
    frames->setExpanded(true);

    // Group2 should have medium_154 DF
    QTreeWidgetItem* observedCna = selectTreeItem(tree, frames, dataframe);
    QVERIFY(observedCna != nullptr);

    QWidget* tab = _ui->dataTab->currentWidget();
    QVERIFY(tab != nullptr);
    dtp::DataFrameTab* dfTab = dynamic_cast<dtp::DataFrameTab*>(tab);
    QVERIFY(dfTab != nullptr);
    QVERIFY(dfTab->name() == dataframe);
}

void TestTree::addDataFrameToGroup() const {
    dtp::WorkspaceTree* tree = _ui->workspaceTree;

    QTreeWidgetItem* medium154 = selectTreeItem(tree, tree->dataFramesItem(), "medium_154");
    QTreeWidgetItem* group2 = selectTreeItem(tree, tree->groupsItem(), "Group2");  // empty

    std::vector<QTreeWidgetItem*> groupFrames = treeItemChildren(group2);
    QVERIFY(groupFrames.size() == 0);

    dragDrop(tree, medium154, group2);

    groupFrames = treeItemChildren(group2);
    QVERIFY(groupFrames.size() == 1);

    dtp::WorkspaceTreeItemRawPtr dfGroup = dynamic_cast<dtp::WorkspaceTreeItem*>(groupFrames.at(0));
    QVERIFY(dfGroup != nullptr);

    dtp::WorkspaceTreeData meta = dfGroup->workSpaceData();
    QVERIFY(meta.nodeId == dtp::NODE_GROUP_DATAFRAME);
    QVERIFY(dfGroup->text(0) == medium154->text(0));
}

void TestTree::removeDataFrameFromGroup() const {
    dtp::WorkspaceTree* tree = _ui->workspaceTree;

    tree->groupsItem()->setSelected(false);
    tree->groupsItem()->setExpanded(true);

    // Group2 should have medium_154 DF
    QTreeWidgetItem* group2 = selectTreeItem(tree, tree->groupsItem(), "Group2");
    std::vector<QTreeWidgetItem*> groupFrames = treeItemChildren(group2);
    QVERIFY(groupFrames.size() == 1);
    group2->setSelected(false);
    group2->setExpanded(true);

    QTreeWidgetItem* groupDataFrame = groupFrames.at(0);
    QVERIFY(groupDataFrame->text(0) == "medium_154");
    groupDataFrame->setSelected(true);

    // simulate click of group 1 DF node
    QPoint centre = tree->visualItemRect(groupDataFrame).center();
    std::unique_ptr<QMenu> menu = tree->buildContextMenu(centre);
    QVERIFY(menu != nullptr);
    QAction* remove = nullptr;
    for (QAction* action : menu->actions()) {
        if (action->text() == "Remove From Group") remove = action;
    }
    QVERIFY(remove != nullptr);
    remove->trigger();
    QApplication::processEvents();

    // confirm DF removed from group
    groupFrames = treeItemChildren(group2);
    QVERIFY(groupFrames.size() == 0);
}