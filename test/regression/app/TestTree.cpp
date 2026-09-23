#include "TestTree.h"

#include <iostream>
#include <qtestcase.h>
#include <qtestmouse.h>

#include "ui_DataTransformPro.h"
#include "../../../src/app/DataTransformPro.h"

#include "../helper/TreeHelper.h"
#include "qt/DataFrameTab.h"
#include "qt/tree/WorkspaceNode.h"

#include <catch2/catch_test_macros.hpp>

TestTree::TestTree() {
}

void TestTree::initTestCase() {
}

void TestTree::cleanupTestCase() const {
}

void TestTree::dataFramesLoaded() const {
    WorkspaceTree* tree = _ui->workspaceTree;
    const WorkspacePtr ws = _pro->fileController().workspace();

    // dataframes
    WorkspaceTreeItemRawPtr dataFrames = tree->dataFramesItem();
    int frameNodeCount = dataFrames->childCount();

    REQUIRE(frameNodeCount == ws->dataFrameCount());
    REQUIRE(frameNodeCount == 3);

    // each df
    std::vector<QTreeWidgetItem*> frameNodes = treeItemChildren(dataFrames);
    std::vector<std::string> expectedFrames = sortedDataFrames(ws->allDataFrames());

    for (int i = 0; i < frameNodes.size(); i++) {
        REQUIRE(itemName(frameNodes[i]) == expectedFrames[i]);
    }
}

void TestTree::groupsLoaded() const {
    WorkspaceTree* tree = _ui->workspaceTree;
    const WorkspacePtr ws = _pro->fileController().workspace();

    // groups
    WorkspaceTreeItemRawPtr groups = tree->groupsItem();
    int groupNodeCount = groups->childCount();

    REQUIRE(groupNodeCount == ws->groupCount());
    REQUIRE(groupNodeCount == 2);

    // each df
    std::vector<QTreeWidgetItem*> groupNodes = treeItemChildren(groups);
    std::vector<std::string> expectedGroup = sortedGroups(ws->allGroups());

    for (int i = 0; i < groupNodes.size(); i++) {
        REQUIRE(groupNodes[i]->text(0) == expectedGroup[i]);
    }
}

void TestTree::selectedDataFrameTabShown() const {
    constexpr std::string dataframe("observed_cna_40");

    WorkspaceTree* tree = _ui->workspaceTree;

    QTreeWidgetItem* frames = tree->dataFramesItem();
    frames->setSelected(false);
    frames->setExpanded(true);

    // Group2 should have medium_154 DF
    QTreeWidgetItem* observedCna = selectTreeItem(tree, frames, dataframe);
    QVERIFY(observedCna != nullptr);

    QWidget* tab = _ui->dataTab->currentWidget();
    QVERIFY(tab != nullptr);
    DataFrameTab* dfTab = dynamic_cast<DataFrameTab*>(tab);
    QVERIFY(dfTab != nullptr);
    REQUIRE(dfTab->name() == dataframe);
}

void TestTree::addDataFrameToGroup() const {
    WorkspaceTree* tree = _ui->workspaceTree;

    QTreeWidgetItem* medium154 = selectTreeItem(tree, tree->dataFramesItem(), "medium_154");
    QTreeWidgetItem* group2 = selectTreeItem(tree, tree->groupsItem(), "Group2");  // empty

    std::vector<QTreeWidgetItem*> groupFrames = treeItemChildren(group2);
    REQUIRE(groupFrames.size() == 0);

    dragDrop(tree, medium154, group2);

    groupFrames = treeItemChildren(group2);
    REQUIRE(groupFrames.size() == 1);

    WorkspaceTreeItemRawPtr dfGroup = dynamic_cast<WorkspaceTreeItem*>(groupFrames.at(0));
    QVERIFY(dfGroup != nullptr);

    WorkspaceTreeData meta = dfGroup->workSpaceData();
    REQUIRE(meta.nodeId == NODE_GROUP_DATAFRAME);
    REQUIRE(dfGroup->text(0) == medium154->text(0));
}

void TestTree::removeDataFrameFromGroup() const {
    WorkspaceTree* tree = _ui->workspaceTree;

    tree->groupsItem()->setSelected(false);
    tree->groupsItem()->setExpanded(true);

    // Group2 should have medium_154 DF
    QTreeWidgetItem* group2 = selectTreeItem(tree, tree->groupsItem(), "Group2");
    std::vector<QTreeWidgetItem*> groupFrames = treeItemChildren(group2);
    REQUIRE(groupFrames.size() == 1);
    group2->setSelected(false);
    group2->setExpanded(true);

    QTreeWidgetItem* groupDataFrame = groupFrames.at(0);
    REQUIRE(groupDataFrame->text(0) == "medium_154");
    groupDataFrame->setSelected(true);

    // simulate click of group 1 DF node
    QPoint centre = tree->visualItemRect(groupDataFrame).center();
    tree->contextMenu(centre, _pro, true);

    // confirm DF removed from group
    groupFrames = treeItemChildren(group2);
    REQUIRE(groupFrames.size() == 0);
}