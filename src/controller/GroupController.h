#ifndef DTP_GROUPCONTROLLER_H
#define DTP_GROUPCONTROLLER_H
#include <QObject>

#include "core/Id.h"

namespace dtp {

class FileController;
class WorkspaceTree;

/**
 * Handles FileGroup requests from the WorkspaceTree: updates the workspace's groups, then
 * updates the tree. The workspace is always read from FileController, which owns it.
 */
class GroupController : public QObject {
    Q_OBJECT
    const FileController& _fileController;
    WorkspaceTree* _tree = nullptr;

   public:
    explicit GroupController(const FileController& files);

    ~GroupController() override = default;

    void initializeUI(WorkspaceTree* tree);

    GroupController(const GroupController&) = delete;

    GroupController(GroupController&&) = delete;

    GroupController& operator=(const GroupController&) = delete;

    GroupController& operator=(GroupController&&) = delete;

   public slots:
    void createGroup() const;

    void deleteGroup(const Id& groupId) const;

    void renameGroup(const Id& groupId, const std::string& newName) const;

    void addDataFrameToGroup(const Id& dataFrameId, const Id& groupId) const;

    void removeDataFrameFromGroup(const Id& dataFrameId, const Id& groupId) const;
};

}  // namespace dtp

#endif
