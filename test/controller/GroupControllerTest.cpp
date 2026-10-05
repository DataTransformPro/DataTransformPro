#include <catch2/catch_test_macros.hpp>

#include "controller/FileController.h"
#include "controller/GroupController.h"
#include "helper/ApplicationHelper.h"
#include "helper/PreferenceHelper.h"
#include "model/FileGroup.h"
#include "model/dataframe/DataFrame.h"
#include "qt/tree/WorkspaceTree.h"

using namespace dtp;

namespace {

DataFramePtr makeDataFrame(const std::string& name) {
    return std::make_shared<DataFrame>(name, standardPreferences());
}

// FileController owns the workspace; GroupController reads it from there
struct GroupFixture {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    GroupController groups{files};

    GroupFixture() {
        tree.setWorkspace(files.workspace());
        groups.initializeUI(&tree);
    }

    const WorkspacePtr& workspace() const {
        return files.workspace();
    }

    QTreeWidgetItem* groupNode(int i) const {
        return tree.groupsItem()->child(i);
    }
};

}  // namespace

TEST_CASE("GroupController - initializeUI throws when the tree is null", "[GroupController]") {
    FileController files;
    GroupController groups(files);

    REQUIRE_THROWS_AS(groups.initializeUI(nullptr), std::invalid_argument);
}

TEST_CASE("GroupController - createGroupRequested adds a group to the workspace and the tree", "[GroupController]") {
    GroupFixture f;

    emit f.tree.createGroupRequested();

    REQUIRE(f.workspace()->groupCount() == 1);
    REQUIRE(f.tree.groupsItem()->childCount() == 1);
    REQUIRE(f.groupNode(0)->text(0).toStdString() == "My Related Files");
}

TEST_CASE("GroupController - deleteGroupRequested removes the group from the workspace and the tree", "[GroupController]") {
    GroupFixture f;
    FileGroupPtr group = std::make_shared<FileGroup>("Group To Delete");
    f.workspace()->addFileGroup(group);
    f.tree.addGroup(group, false);

    emit f.tree.deleteGroupRequested(group->id());

    REQUIRE(f.workspace()->groupCount() == 0);
    REQUIRE(f.tree.groupsItem()->childCount() == 0);
}

TEST_CASE("GroupController - groupRenameCommitted renames the FileGroup", "[GroupController]") {
    GroupFixture f;
    FileGroupPtr group = std::make_shared<FileGroup>("Group Old Name");
    f.workspace()->addFileGroup(group);
    f.tree.addGroup(group, false);

    emit f.tree.groupRenameCommitted(group->id(), "Group New Name");

    REQUIRE(group->name() == "Group New Name");
}

TEST_CASE("GroupController - an empty group name is rejected and the tree text restored", "[GroupController]") {
    GroupFixture f;
    FileGroupPtr group = std::make_shared<FileGroup>("Keep Me");
    f.workspace()->addFileGroup(group);
    f.tree.addGroup(group, false);
    f.groupNode(0)->setText(0, "");

    emit f.tree.groupRenameCommitted(group->id(), "");

    REQUIRE(group->name() == "Keep Me");
    REQUIRE(f.groupNode(0)->text(0).toStdString() == "Keep Me");
}

TEST_CASE("GroupController - renaming a group through the tree editor updates the FileGroup", "[GroupController]") {
    GroupFixture f;
    FileGroupPtr group = std::make_shared<FileGroup>("Group Old Name");
    f.workspace()->addFileGroup(group);
    f.tree.addGroup(group, false);

    f.tree.renameGroup(f.groupNode(0));
    f.groupNode(0)->setText(0, "Group New Name");  // fires itemChanged -> groupRenameCommitted

    REQUIRE(group->name() == "Group New Name");
}

TEST_CASE("GroupController - dataFrameDroppedOnGroup adds the dataframe once", "[GroupController]") {
    GroupFixture f;
    DataFramePtr df = makeDataFrame("orders");
    f.workspace()->addDataFrame(df);
    FileGroupPtr group = std::make_shared<FileGroup>("Group A");
    f.workspace()->addFileGroup(group);
    f.tree.addGroup(group, false);

    emit f.tree.dataFrameDroppedOnGroup(df->id(), group->id());
    emit f.tree.dataFrameDroppedOnGroup(df->id(), group->id());  // duplicate is ignored

    REQUIRE(group->dataFrames().size() == 1);
    REQUIRE(f.groupNode(0)->childCount() == 1);
}

TEST_CASE("GroupController - dataFrameDroppedOnGroup ignores unknown dataframes and groups", "[GroupController]") {
    GroupFixture f;
    FileGroupPtr group = std::make_shared<FileGroup>("Group A");
    f.workspace()->addFileGroup(group);
    f.tree.addGroup(group, false);

    emit f.tree.dataFrameDroppedOnGroup("no-such-dataframe", group->id());
    emit f.tree.dataFrameDroppedOnGroup("no-such-dataframe", "no-such-group");

    REQUIRE(group->dataFrames().empty());
    REQUIRE(f.groupNode(0)->childCount() == 0);
}

TEST_CASE("GroupController - removeDataFrameFromGroupRequested removes only the group membership", "[GroupController]") {
    GroupFixture f;
    DataFramePtr df = makeDataFrame("orders");
    f.workspace()->addDataFrame(df);
    FileGroupPtr group = std::make_shared<FileGroup>("Group F");
    group->addDataFrame(df);
    f.workspace()->addFileGroup(group);
    f.tree.addGroup(group, false);
    f.tree.addDataFrame(df);

    emit f.tree.removeDataFrameFromGroupRequested(df->id(), group->id());

    REQUIRE(group->dataFrames().empty());
    REQUIRE(f.groupNode(0)->childCount() == 0);
    // untouched: the dataframe still exists at the workspace and Files-node level
    REQUIRE(f.workspace()->getDataFrame(df->id()) != nullptr);
    REQUIRE(f.tree.dataFramesItem()->childCount() == 1);
}
