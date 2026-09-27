#ifndef DTP_CUSTOMTREEWIDGET_H
#define DTP_CUSTOMTREEWIDGET_H
#include <QDropEvent>
#include <qmainwindow.h>

#include "WorkspaceTreeItem.h"
#include "core/ISubscriber.h"
#include "model/Workspace.h"
#include "qt/DataframeStatsCache.h"

namespace dtp {

class WorkspaceTree : public QTreeWidget, public ISubscriber {
    Q_OBJECT

    WorkspacePtr _workspace = nullptr;
    WorkspaceTreeItemRawPtr _root = nullptr;
    WorkspaceTreeItemRawPtr _dataFrames = nullptr;
    WorkspaceTreeItemRawPtr _groups = nullptr;
    WorkspaceTreeItemRawPtr _reports = nullptr;
    WorkspaceTreeItemRawPtr _transforms = nullptr;
    bool _edited = false;
    DataframeStatsCachePtr _statsCache = nullptr;

   public:
    explicit WorkspaceTree(QWidget* parent = nullptr);

    ~WorkspaceTree() override;

    void handleMessage(Message* msg) override;

    void setWorkspace(const std::shared_ptr<Workspace>& w);

    void removeWorkspace() const;

    WorkspaceTreeItemRawPtr rootItem() const {
        return _root;
    }

    WorkspaceTreeItemRawPtr dataFramesItem() const {
        return _dataFrames;
    }

    WorkspaceTreeItemRawPtr groupsItem() const {
        return _groups;
    }

    WorkspaceTreeItemRawPtr reportsItem() const {
        return _reports;
    }

    WorkspaceTreeItemRawPtr transformsItem() const {
        return _transforms;
    }

    void setStatsCache(const DataframeStatsCachePtr& statsCache) {
        _statsCache = statsCache;
    }

    void addGroup(const FileGroupPtr& newGroup, bool edit);

    void addDataFrame(const DataFramePtr& newDataFrame) const;

    void addReport(const SingleReportPtr& report) const;

    static void addDataFrameToGroup(const DataFramePtr& dataFrame, const WorkspaceTreeItemRawPtr& groupNode);

    void selectTreeItem(const std::string& label) const;

    void contextMenu(const QPoint& pos, QMainWindow* parent, bool testMode = false) const;

    WorkspaceTree(const WorkspaceTree&) = delete;

    WorkspaceTree(WorkspaceTree&&) = delete;

    WorkspaceTree& operator=(const WorkspaceTree&) = delete;

    WorkspaceTree& operator=(WorkspaceTree&&) = delete;

   protected:
    void dropEvent(QDropEvent* event) override;

    void startDrag(Qt::DropActions supportedActions) override;

   public slots:
    void renameWorkspace();

    static void loadDataFrameAction();

    void createGroupAction();

    void renameGroupAction();

    void deleteGroupAction() const;

    void createTransformAction();

    void deleteDataFrameAction() const;

    void deleteDataFrameFromGroupAction() const;

    void treeEditComplete(QTreeWidgetItem* item, int d);

    void generateReportAction() const;

   private:
    void initTree();

    void deleteDataFrameFromAllGroups(const Id& dataframe) const;

    void groupRenamed(QTreeWidgetItem* item, int column) const;

    void processDataFrameContextMenu(QMainWindow* parent, QMenu& menu, const QPoint& menuPos, bool testMode) const;
};

}  // namespace dtp

#endif
