#include "GroupController.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "FileController.h"
#include "io/Directory.h"
#include "model/FileGroup.h"
#include "qt/tree/WorkspaceTree.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("GroupController", LOG_FILE());

GroupController::GroupController(const FileController& files) : _fileController(files) {
}

void GroupController::initializeUI(WorkspaceTree* tree) {
    if (tree == nullptr) throw std::invalid_argument("Workspace tree is null. Application UI not created or corrupted.");
    _tree = tree;

    connect(_tree, &WorkspaceTree::createGroupRequested, this, &GroupController::createGroup);
    connect(_tree, &WorkspaceTree::deleteGroupRequested, this, &GroupController::deleteGroup);
    connect(_tree, &WorkspaceTree::groupRenameCommitted, this, &GroupController::renameGroup);
    connect(_tree, &WorkspaceTree::dataFrameDroppedOnGroup, this, &GroupController::addDataFrameToGroup);
    connect(_tree, &WorkspaceTree::removeDataFrameFromGroupRequested, this, &GroupController::removeDataFrameFromGroup);
}

void GroupController::createGroup() const {
    const WorkspacePtr& workspace = _fileController.workspace();
    if (workspace == nullptr) return;

    FileGroupPtr newGroup = std::make_shared<FileGroup>("My Related Files");
    workspace->addFileGroup(newGroup);
    if (_tree) _tree->addGroup(newGroup, true);  // opens the inline editor so the user can name it
}

void GroupController::deleteGroup(const Id& groupId) const {
    const WorkspacePtr& workspace = _fileController.workspace();
    if (workspace == nullptr) return;

    workspace->deleteFileGroup(groupId);
    if (_tree) _tree->removeGroup(groupId);
}

void GroupController::renameGroup(const Id& groupId, const std::string& newName) const {
    const WorkspacePtr& workspace = _fileController.workspace();
    if (workspace == nullptr) return;

    const FileGroupPtr group = workspace->getFileGroup(groupId);
    if (group == nullptr) {
        logger->warn("Group {} not found in workspace. This should not happen when renaming", groupId);
        return;
    }
    if (newName.empty()) {
        if (_tree) _tree->setGroupName(groupId, group->name());  // undo
        return;
    }
    if (newName != group->name()) group->rename(newName);
}

void GroupController::addDataFrameToGroup(const Id& dataFrameId, const Id& groupId) const {
    const WorkspacePtr& workspace = _fileController.workspace();
    if (workspace == nullptr) return;

    const FileGroupPtr group = workspace->getFileGroup(groupId);
    if (group == nullptr) {
        logger->warn("addDataFrameToGroup: group {} not found in workspace [{}-{}]", groupId, workspace->id(), workspace->name());
        return;
    }
    const DataFramePtr df = workspace->getDataFrame(dataFrameId);
    if (df == nullptr) {
        logger->warn("addDataFrameToGroup: dataframe {} not found in workspace [{}-{}]", dataFrameId, workspace->id(), workspace->name());
        return;
    }
    if (!group->addDataFrame(df)) return;  // already in the group

    if (_tree) _tree->addDataFrameToGroup(df, groupId);
    logger->info("Added dataframe {} to group {}", df->name(), group->name());
}

void GroupController::removeDataFrameFromGroup(const Id& dataFrameId, const Id& groupId) const {
    const WorkspacePtr& workspace = _fileController.workspace();
    if (workspace == nullptr) return;

    const FileGroupPtr group = workspace->getFileGroup(groupId);
    if (group == nullptr) {
        logger->warn("removeDataFrameFromGroup: group {} not found in workspace", groupId);
        return;
    }
    group->removeFrame(dataFrameId);
    if (_tree) _tree->removeDataFrameFromGroup(dataFrameId, groupId);
    // TODO maybe fire an event for DF deleted from group
}

}  // namespace dtp
