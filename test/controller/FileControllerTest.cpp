#include <catch2/catch_test_macros.hpp>

#include <QTabWidget>

#include "controller/FileController.h"
#include "core/PubSub.h"
#include "core/ISubscriber.h"
#include "helper/ApplicationHelper.h"
#include "helper/LoadHelper.h"
#include "helper/PreferenceHelper.h"
#include "model/FileGroup.h"
#include "model/WorkspaceMessage.h"
#include "model/dataframe/DataFrame.h"
#include "model/dataframe/DataFrameMessage.h"
#include "qt/tree/WorkspaceTree.h"

using namespace dtp;

namespace {

// counts every message of a given typeID that passes through PubSub while subscribed
class CountingSubscriber : public ISubscriber {
    MessageId _id;

   public:
    explicit CountingSubscriber(MessageId id) : _id(id) {
        PubSub::instance()->subscribe(_id, this);
    }

    ~CountingSubscriber() override {
        PubSub::instance()->unsubscribe(_id, this);
    }

    size32 received = 0;

    void handleMessage(Message* msg) override {
        if (msg != nullptr && msg->id() == _id) received++;
    }
};

}  // namespace

// LoadNewDataFrameMessage, not DataFrameLoadedMessage: FileController's constructor also
// default-constructs a Workspace, and Workspace's own constructor subscribes itself to
// DataFrameLoadedMessage - so that type's count goes up by 2 per FileController, not 1.
TEST_CASE("FileController - constructor subscribes to its message types", "[FileController]") {
    const PubSubPtr ps = PubSub::instance();
    const size32 before = ps->subscriberCount(LoadNewDataFrameMessage::typeID);

    FileController controller;

    REQUIRE(ps->subscriberCount(LoadNewDataFrameMessage::typeID) == before + 1);
}

TEST_CASE("FileController - destructor unsubscribes from its message types", "[FileController]") {
    const PubSubPtr ps = PubSub::instance();
    const size32 before = ps->subscriberCount(LoadNewDataFrameMessage::typeID);

    {
        FileController controller;
        REQUIRE(ps->subscriberCount(LoadNewDataFrameMessage::typeID) == before + 1);
    }

    REQUIRE(ps->subscriberCount(LoadNewDataFrameMessage::typeID) == before);
}

TEST_CASE("FileController - workspace returns a non-null default workspace", "[FileController]") {
    FileController controller;

    REQUIRE(controller.workspace() != nullptr);
}

TEST_CASE("FileController - initializeUI throws when both arguments are null", "[FileController]") {
    FileController controller;

    REQUIRE_THROWS_AS(controller.initializeUI(nullptr, nullptr), std::invalid_argument);
}

TEST_CASE("FileController - initializeUI throws when the tab container is null", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;

    REQUIRE_THROWS_AS(controller.initializeUI(&tree, nullptr), std::invalid_argument);
}

TEST_CASE("FileController - initializeUI throws when the tree is null", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    QTabWidget tab;

    REQUIRE_THROWS_AS(controller.initializeUI(nullptr, &tab), std::invalid_argument);
}

TEST_CASE("FileController - initializeUI succeeds with valid, non-null UI containers", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;
    QTabWidget tab;

    REQUIRE_NOTHROW(controller.initializeUI(&tree, &tab));
}

TEST_CASE("FileController - newWorkspace replaces the workspace and publishes a created message", "[FileController]") {
    FileController controller;
    CountingSubscriber sub(WorkspaceCreatedMessage::typeID);

    controller.newWorkspace();

    REQUIRE(controller.workspace() != nullptr);
    REQUIRE(controller.workspace()->name() == "New Workspace");
    REQUIRE(sub.received == 1);
}

TEST_CASE("FileController - removeWorkspace publishes a deleted message even without initializeUI", "[FileController]") {
    FileController controller;
    CountingSubscriber sub(WorkspaceDeletedMessage::typeID);
    const std::shared_ptr<Workspace> original = controller.workspace();

    controller.removeWorkspace();

    REQUIRE(sub.received == 1);
    // no tab container was set up via initializeUI, so the workspace itself is left untouched -
    // only the UI-driven branch (guarded by "if (_tab)") resets it
    REQUIRE(controller.workspace() == original);
}

TEST_CASE("FileController - removeWorkspace resets the workspace once a tab container is set", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;
    QTabWidget tab;
    controller.initializeUI(&tree, &tab);

    controller.removeWorkspace();

    REQUIRE(controller.workspace() == nullptr);
}

TEST_CASE("FileController - removeWorkspace is a no-op once the workspace is already null", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;
    QTabWidget tab;
    controller.initializeUI(&tree, &tab);
    controller.removeWorkspace();
    REQUIRE(controller.workspace() == nullptr);

    CountingSubscriber sub(WorkspaceDeletedMessage::typeID);
    controller.removeWorkspace();

    REQUIRE(sub.received == 0);
}

TEST_CASE("FileController - selectDataFrame does nothing when no UI tree is set", "[FileController]") {
    FileController controller;

    REQUIRE_NOTHROW(controller.selectDataFrame("does-not-matter"));
}

TEST_CASE("FileController - saveWorkspace does nothing when no UI tab container is set", "[FileController]") {
    FileController controller;

    REQUIRE_NOTHROW(controller.saveWorkspace());
}

TEST_CASE("FileController - handleMessage ignores a null message", "[FileController]") {
    FileController controller;

    REQUIRE_NOTHROW(controller.handleMessage(nullptr));
}

TEST_CASE("FileController - DataFramePrepareDeleteMessage is a no-op without a tab container", "[FileController]") {
    FileController controller;

    DataFramePrepareDeleteMessage msg("some-id");
    REQUIRE_NOTHROW(PubSub::instance()->publish(msg));
}

TEST_CASE("FileController - DataFrameLoadedMessage without a tab container skips UI creation", "[FileController]") {
    FileController controller;
    DataFramePtr df = loadSmallCsv();

    DataFrameLoadedMessage msg(df);
    REQUIRE_NOTHROW(PubSub::instance()->publish(msg));
}

TEST_CASE("FileController - LoadNewDataFrameMessage and DataFrameDeletedMessage are no-ops", "[FileController]") {
    FileController controller;

    LoadNewDataFrameMessage loadMsg;
    REQUIRE_NOTHROW(PubSub::instance()->publish(loadMsg));

    DataFrameDeletedMessage deletedMsg("some-id");
    REQUIRE_NOTHROW(PubSub::instance()->publish(deletedMsg));
}

TEST_CASE("FileController - deleteDataFrameRequested removes the dataframe from the workspace, the Files node and any groups", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;
    QTabWidget tab;
    controller.initializeUI(&tree, &tab);

    const WorkspacePtr& ws = controller.workspace();
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    ws->addDataFrame(df);
    FileGroupPtr group = std::make_shared<FileGroup>("Group E");
    group->addDataFrame(df);
    ws->addFileGroup(group);
    tree.setWorkspace(ws);
    tree.addDataFrame(df);
    CountingSubscriber prepare(DataFramePrepareDeleteMessage::typeID);

    emit tree.deleteDataFrameRequested(df->id());

    REQUIRE(prepare.received == 1);
    REQUIRE(ws->getDataFrame(df->id()) == nullptr);
    REQUIRE(group->dataFrames().empty());
    REQUIRE(tree.dataFramesItem()->childCount() == 0);
    REQUIRE(tree.groupsItem()->child(0)->childCount() == 0);
}

TEST_CASE("FileController - workspaceRenameCommitted renames the workspace and publishes a message", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;
    QTabWidget tab;
    controller.initializeUI(&tree, &tab);
    controller.workspace()->rename("Old Name");
    tree.setWorkspace(controller.workspace());
    // RENAME_WORKSPACE_MESSAGE (2) shares its id with PubSubTest's NUMBER_ID, whose stack subscriber is
    // never unsubscribed - clear stale entries first, as SubscriptionGuard does
    PubSub::instance()->clearSubscribers(RenamedWorkspaceMessage::typeID);
    CountingSubscriber renamed(RenamedWorkspaceMessage::typeID);

    tree.renameWorkspace();
    tree.rootItem()->setText(0, "New Name");  // fires itemChanged -> workspaceRenameCommitted

    REQUIRE(controller.workspace()->name() == "New Name");
    REQUIRE(renamed.received == 1);
}

TEST_CASE("FileController - an empty workspace name is rejected and the tree text restored", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;
    QTabWidget tab;
    controller.initializeUI(&tree, &tab);
    controller.workspace()->rename("Keep Me");
    tree.setWorkspace(controller.workspace());
    // RENAME_WORKSPACE_MESSAGE (2) shares its id with PubSubTest's NUMBER_ID, whose stack subscriber is
    // never unsubscribed - clear stale entries first, as SubscriptionGuard does
    PubSub::instance()->clearSubscribers(RenamedWorkspaceMessage::typeID);
    CountingSubscriber renamed(RenamedWorkspaceMessage::typeID);

    emit tree.workspaceRenameCommitted("");

    REQUIRE(controller.workspace()->name() == "Keep Me");
    REQUIRE(tree.rootItem()->text(0).toStdString() == "Keep Me");
    REQUIRE(renamed.received == 0);
}

TEST_CASE("FileController - renaming the workspace to the same name publishes nothing", "[FileController]") {
    FileController controller;
    controller.workspace()->rename("Same");
    // RENAME_WORKSPACE_MESSAGE (2) shares its id with PubSubTest's NUMBER_ID, whose stack subscriber is
    // never unsubscribed - clear stale entries first, as SubscriptionGuard does
    PubSub::instance()->clearSubscribers(RenamedWorkspaceMessage::typeID);
    CountingSubscriber renamed(RenamedWorkspaceMessage::typeID);

    controller.renameWorkspace("Same");

    REQUIRE(renamed.received == 0);
}
