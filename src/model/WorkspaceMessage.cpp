#include "WorkspaceMessage.h"

#include <utility>

namespace dtp {

WorkspaceMessage::WorkspaceMessage(const MessageId id, std::shared_ptr<Workspace> w) : Message(id), _workspace(std::move(w)) {
}

RenamedWorkspaceMessage::RenamedWorkspaceMessage(std::shared_ptr<Workspace> w, const std::string& oldName, const std::string& newName)
    : WorkspaceMessage(RENAME_WORKSPACE_MESSAGE, std::move(w)), _oldName(oldName), _newName(newName) {
}

WorkspaceDeletedMessage::WorkspaceDeletedMessage(std::shared_ptr<Workspace> w) : WorkspaceMessage(DELETED_WORKSPACE_MESSAGE, std::move(w)) {
}

WorkspaceCreatedMessage::WorkspaceCreatedMessage(std::shared_ptr<Workspace> w) : WorkspaceMessage(CREATED_WORKSPACE_MESSAGE, std::move(w)) {
}

const std::shared_ptr<Workspace>& WorkspaceMessage::workspace() const {
    return _workspace;
}

const std::string& RenamedWorkspaceMessage::oldName() const {
    return _oldName;
}

const std::string& RenamedWorkspaceMessage::newName() const {
    return _newName;
}

}  // namespace dtp
