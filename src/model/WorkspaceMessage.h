#ifndef DTP_WORKSPACEMESSAGE_H
#define DTP_WORKSPACEMESSAGE_H
#include "Workspace.h"
#include "core/Message.h"
#include "core/MessageTypes.h"

namespace dtp {

class WorkspaceMessage : public Message {
    std::shared_ptr<Workspace> _workspace;

   protected:
    WorkspaceMessage(MessageId id, std::shared_ptr<Workspace> w);

   public:
    ~WorkspaceMessage() override = default;

    const std::shared_ptr<Workspace>& workspace() const;

    static constexpr unsigned typeID = WORKSPACE_MESSAGE;

    WorkspaceMessage(const WorkspaceMessage&) = delete;

    WorkspaceMessage(WorkspaceMessage&&) = delete;

    WorkspaceMessage& operator=(const WorkspaceMessage&) = delete;

    WorkspaceMessage& operator=(WorkspaceMessage&&) = delete;
};

/**
 * Published after the workspace has been renamed; the workspace already has the new name
 */
class RenamedWorkspaceMessage : public WorkspaceMessage {
    std::string _oldName;
    std::string _newName;

   public:
    RenamedWorkspaceMessage(std::shared_ptr<Workspace> w, const std::string& oldName, const std::string& newName);

    ~RenamedWorkspaceMessage() override = default;

    const std::string& oldName() const;

    const std::string& newName() const;

    static constexpr unsigned typeID = RENAME_WORKSPACE_MESSAGE;

    RenamedWorkspaceMessage(const RenamedWorkspaceMessage&) = delete;

    RenamedWorkspaceMessage(RenamedWorkspaceMessage&&) = delete;

    RenamedWorkspaceMessage& operator=(const RenamedWorkspaceMessage&) = delete;

    RenamedWorkspaceMessage& operator=(RenamedWorkspaceMessage&&) = delete;
};

/**
 * Published when the workspace is being deleted
 */
class WorkspaceDeletedMessage : public WorkspaceMessage {
   public:
    explicit WorkspaceDeletedMessage(std::shared_ptr<Workspace> w);

    ~WorkspaceDeletedMessage() override = default;

    static constexpr unsigned typeID = DELETED_WORKSPACE_MESSAGE;

   public:
    WorkspaceDeletedMessage(const WorkspaceDeletedMessage&) = delete;

    WorkspaceDeletedMessage(WorkspaceDeletedMessage&&) = delete;

    WorkspaceDeletedMessage& operator=(const WorkspaceDeletedMessage&) = delete;

    WorkspaceDeletedMessage& operator=(WorkspaceDeletedMessage&&) = delete;
};

/**
 * Published when a workspace has been created
 */
class WorkspaceCreatedMessage : public WorkspaceMessage {
   public:
    explicit WorkspaceCreatedMessage(std::shared_ptr<Workspace> w);

    ~WorkspaceCreatedMessage() override = default;

    static constexpr unsigned typeID = CREATED_WORKSPACE_MESSAGE;

   public:
    WorkspaceCreatedMessage(const WorkspaceCreatedMessage&) = delete;

    WorkspaceCreatedMessage(WorkspaceCreatedMessage&&) = delete;

    WorkspaceCreatedMessage& operator=(const WorkspaceCreatedMessage&) = delete;

    WorkspaceCreatedMessage& operator=(WorkspaceCreatedMessage&&) = delete;
};

}  // namespace dtp

#endif
