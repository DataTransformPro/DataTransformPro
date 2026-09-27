#include "WorkspaceMessage.h"

namespace dtp {

WorkspaceMessage::WorkspaceMessage(const std::shared_ptr<Workspace>& w) : _workspace(w) {
}

RenamedWorkspaceMessage::RenamedWorkspaceMessage(std::shared_ptr<Workspace> w, const std::string& oldName, const std::string& newName) : WorkspaceMessage(w) {
    setId(RENAME_WORKSPACE_MESSAGE);
    _oldName = oldName;
    _newName = newName;
}

WorkspaceDeletedMessage::WorkspaceDeletedMessage(std::shared_ptr<Workspace> w) : WorkspaceMessage(w) {
    setId(DELETED_WORKSPACE_MESSAGE);
}

WorkspaceCreatedMessage::WorkspaceCreatedMessage(std::shared_ptr<Workspace> w) : WorkspaceMessage(w) {
    setId(CREATED_WORKSPACE_MESSAGE);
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
