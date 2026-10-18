#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <QTabWidget>
#include <QTextBrowser>

#include "controller/FileController.h"
#include "core/PubSub.h"
#include "core/ISubscriber.h"
#include "helper/ApplicationHelper.h"
#include "helper/LoadHelper.h"
#include "helper/PreferenceHelper.h"
#include "io/Directory.h"
#include "model/FileGroup.h"
#include "model/RenameMessage.h"
#include "model/Report.h"
#include "model/ReportMessage.h"
#include "model/Script.h"
#include "model/ScriptMessage.h"
#include "model/WorkspaceMessage.h"
#include "model/dataframe/DataFrame.h"
#include "model/dataframe/DataFrameMessage.h"
#include "qt/tree/WorkspaceTree.h"

using namespace dtp;

namespace {

// counts every message of a given typeID that passes through PubSub while subscribed.
// clearStale drops any subscribers already registered for the id first, as SubscriptionGuard
// does - so a stale subscriber left by another test for the same id is not also called.
class CountingSubscriber : public ISubscriber {
    MessageId _id;

   public:
    explicit CountingSubscriber(MessageId id, bool clearStale = false) : _id(id) {
        if (clearStale) PubSub::instance()->clearSubscribers(_id);
        PubSub::instance()->subscribe(_id, this);
    }

    ~CountingSubscriber() override {
        PubSub::instance()->unsubscribe(_id, this);
    }

    size32 received = 0;

    void handleMessage(Message& msg) override {
        if (msg.id() == _id) received++;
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

    controller.removeWorkspace();

    REQUIRE(sub.received == 1);
    // the workspace is reset even though no tab container was set up via initializeUI -
    // only the tab cleanup is guarded by "if (_tab)"
    REQUIRE(controller.workspace() == nullptr);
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
    const WorkspacePtr before = controller.workspace();

    controller.selectDataFrame("does-not-matter");

    REQUIRE(controller.workspace() == before);
}

TEST_CASE("FileController - saveWorkspace does nothing when no UI tab container is set", "[FileController]") {
    FileController controller;
    std::filesystem::path workspacePath(homeDirectory());
    workspacePath /= DIR_DTP;
    workspacePath /= DIR_WORKSPACE;
    workspacePath /= controller.workspace()->id();
    workspacePath += CONFIG_FILE_EXTENSION;

    controller.saveWorkspace();

    REQUIRE_FALSE(std::filesystem::exists(workspacePath));
}

TEST_CASE("FileController - DataFramePrepareDeleteMessage is a no-op without a tab container", "[FileController]") {
    FileController controller;
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    controller.workspace()->addDataFrame(df);

    DataFramePrepareDeleteMessage msg(df->id());
    PubSub::instance()->publish(msg);

    // only the UI is torn down on prepare-delete - the dataframe itself stays in the workspace
    REQUIRE(controller.workspace()->getDataFrame(df->id()) == df);
}

TEST_CASE("FileController - DataFrameLoadedMessage without a tab container skips UI creation", "[FileController]") {
    FileController controller;
    DataFramePtr df = loadSmallCsv();

    DataFrameLoadedMessage msg(df);
    PubSub::instance()->publish(msg);

    // the workspace's own subscription still adds the dataframe
    REQUIRE(controller.workspace()->getDataFrame(df->id()) == df);
}

TEST_CASE("FileController - LoadNewDataFrameMessage and DataFrameDeletedMessage are no-ops", "[FileController]") {
    FileController controller;
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    controller.workspace()->addDataFrame(df);
    const WorkspacePtr before = controller.workspace();

    LoadNewDataFrameMessage loadMsg;
    PubSub::instance()->publish(loadMsg);

    DataFrameDeletedMessage deletedMsg(df->id());
    PubSub::instance()->publish(deletedMsg);

    REQUIRE(controller.workspace() == before);
    REQUIRE(controller.workspace()->allDataFrames()->size() == 1);
    REQUIRE(controller.workspace()->getDataFrame(df->id()) == df);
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

TEST_CASE("FileController - DeleteScriptMessage closes the script tab and removes it from the Scripts node and the workspace", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;
    QTabWidget tab;
    controller.initializeUI(&tree, &tab);

    const WorkspacePtr& ws = controller.workspace();
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    TextDocumentPtr kept = std::make_shared<QTextDocument>("kept");
    setScriptId(*kept, "sc-kept");
    TextDocumentPtr deleted = std::make_shared<QTextDocument>("deleted");
    setScriptId(*deleted, "sc-deleted");
    ws->addScript(kept);
    ws->addScript(deleted);
    tree.addScript(df, kept);
    tree.addScript(df, deleted);
    // script tabs are QTextBrowsers named by script id (ScriptController::showReport)
    QTextBrowser* keptTab = new QTextBrowser();
    keptTab->setObjectName("sc-kept");
    tab.addTab(keptTab, "orders.R");
    QTextBrowser* deletedTab = new QTextBrowser();
    deletedTab->setObjectName("sc-deleted");
    tab.addTab(deletedTab, "orders.py");

    DeleteScriptMessage msg(deleted);
    PubSub::instance()->publish(msg);

    REQUIRE(ws->scriptCount() == 1);
    REQUIRE(tree.scriptsItem()->childCount() == 1);
    const WorkspaceTreeItemRawPtr remaining = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.scriptsItem()->child(0));
    REQUIRE(remaining != nullptr);
    REQUIRE(remaining->document() == kept);
    REQUIRE(tab.count() == 1);
    REQUIRE(tab.widget(0) == keptTab);
}

TEST_CASE("FileController - DeleteReportMessage closes the report tab and removes it from the Reports node and the workspace", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;
    QTabWidget tab;
    controller.initializeUI(&tree, &tab);

    const WorkspacePtr& ws = controller.workspace();
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    TextDocumentPtr kept = std::make_shared<QTextDocument>("kept");
    setReportId(*kept, "r-kept");
    TextDocumentPtr deleted = std::make_shared<QTextDocument>("deleted");
    setReportId(*deleted, "r-deleted");
    ws->addReport(kept);
    ws->addReport(deleted);
    tree.addReport(df, kept);
    tree.addReport(df, deleted);
    // report tabs are QTextBrowsers named by report id (ReportController::showReport)
    QTextBrowser* keptTab = new QTextBrowser();
    keptTab->setObjectName("r-kept");
    tab.addTab(keptTab, "Report: orders");
    QTextBrowser* deletedTab = new QTextBrowser();
    deletedTab->setObjectName("r-deleted");
    tab.addTab(deletedTab, "Report: orders");

    DeleteReportMessage msg(deleted);
    PubSub::instance()->publish(msg);

    REQUIRE(ws->reportCount() == 1);
    REQUIRE(ws->getReport("r-kept") == kept);
    REQUIRE(tree.reportsItem()->childCount() == 1);
    const WorkspaceTreeItemRawPtr remaining = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.reportsItem()->child(0));
    REQUIRE(remaining != nullptr);
    REQUIRE(remaining->document() == kept);
    REQUIRE(tab.count() == 1);
    REQUIRE(tab.widget(0) == keptTab);
}

TEST_CASE("FileController - DeleteReportMessage for a report without id leaves unnamed tabs open", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;
    QTabWidget tab;
    controller.initializeUI(&tree, &tab);
    tab.addTab(new QWidget(), "unnamed");  // objectName is empty
    TextDocumentPtr noId = std::make_shared<QTextDocument>("no id");
    tree.addReport(std::make_shared<DataFrame>("orders", standardPreferences()), noId);

    DeleteReportMessage msg(noId);
    PubSub::instance()->publish(msg);

    REQUIRE(tab.count() == 1);
    REQUIRE(tree.reportsItem()->childCount() == 0);
}

TEST_CASE("FileController - constructor subscribes to the report messages", "[FileController]") {
    const PubSubPtr ps = PubSub::instance();
    const size32 saveBefore = ps->subscriberCount(SaveReportMessage::typeID);
    const size32 deleteBefore = ps->subscriberCount(DeleteReportMessage::typeID);

    {
        // the default Workspace also subscribes to DeleteReportMessage
        FileController controller;
        REQUIRE(ps->subscriberCount(SaveReportMessage::typeID) == saveBefore + 1);
        REQUIRE(ps->subscriberCount(DeleteReportMessage::typeID) == deleteBefore + 2);
    }

    REQUIRE(ps->subscriberCount(SaveReportMessage::typeID) == saveBefore);
    REQUIRE(ps->subscriberCount(DeleteReportMessage::typeID) == deleteBefore);
}

TEST_CASE("FileController - writeReport writes the report's html to the file", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const std::filesystem::path path = std::filesystem::path("temp") / "writeReportTest.html";
    std::filesystem::remove(path);
    TextDocumentPtr report = std::make_shared<QTextDocument>();
    report->setHtml("<p><b>bold</b> report</p>");

    REQUIRE(FileController::writeReport(report, path));

    std::ifstream in(path);
    std::stringstream content;
    content << in.rdbuf();
    REQUIRE(content.str() == report->toHtml().toStdString());
    REQUIRE(content.str().find("bold") != std::string::npos);
    in.close();
    std::filesystem::remove(path);
}

TEST_CASE("FileController - writeReport fails for a null report or an unwritable path", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    TextDocumentPtr report = std::make_shared<QTextDocument>("body");

    REQUIRE_FALSE(FileController::writeReport(nullptr, std::filesystem::path("temp") / "nullReport.html"));
    REQUIRE_FALSE(FileController::writeReport(report, std::filesystem::path("no_such_dir") / "x" / "report.html"));
}

TEST_CASE("FileController - constructor subscribes to the script messages", "[FileController]") {
    const PubSubPtr ps = PubSub::instance();
    const size32 saveBefore = ps->subscriberCount(SaveScriptMessage::typeID);
    const size32 deleteBefore = ps->subscriberCount(DeleteScriptMessage::typeID);

    {
        // the default Workspace also subscribes to DeleteScriptMessage
        FileController controller;
        REQUIRE(ps->subscriberCount(SaveScriptMessage::typeID) == saveBefore + 1);
        REQUIRE(ps->subscriberCount(DeleteScriptMessage::typeID) == deleteBefore + 2);
    }

    REQUIRE(ps->subscriberCount(SaveScriptMessage::typeID) == saveBefore);
    REQUIRE(ps->subscriberCount(DeleteScriptMessage::typeID) == deleteBefore);
}

TEST_CASE("FileController - writeScript writes the script's plain text to the file", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const std::filesystem::path path = std::filesystem::path("temp") / "writeScriptTest.txt";
    std::filesystem::remove(path);
    TextDocumentPtr script = std::make_shared<QTextDocument>("line one\nline two");

    REQUIRE(FileController::writeScript(script, path));

    std::ifstream in(path);
    std::stringstream content;
    content << in.rdbuf();
    REQUIRE(content.str() == "line one\nline two");
    in.close();
    std::filesystem::remove(path);
}

TEST_CASE("FileController - writeScript fails for a null script or an unwritable path", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    TextDocumentPtr script = std::make_shared<QTextDocument>("body");

    REQUIRE_FALSE(FileController::writeScript(nullptr, std::filesystem::path("temp") / "nullScript.txt"));
    REQUIRE_FALSE(FileController::writeScript(script, std::filesystem::path("no_such_dir") / "x" / "script.txt"));
}

TEST_CASE("FileController - workspaceRenameCommitted renames the workspace and publishes a message", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;
    QTabWidget tab;
    controller.initializeUI(&tree, &tab);
    controller.workspace()->rename("Old Name");
    tree.setWorkspace(controller.workspace());
    CountingSubscriber renamed(RenamedWorkspaceMessage::typeID, true);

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
    CountingSubscriber renamed(RenamedWorkspaceMessage::typeID, true);

    emit tree.workspaceRenameCommitted("");

    REQUIRE(controller.workspace()->name() == "Keep Me");
    REQUIRE(tree.rootItem()->text(0).toStdString() == "Keep Me");
    REQUIRE(renamed.received == 0);
}

TEST_CASE("FileController - renaming the workspace to the same name publishes nothing", "[FileController]") {
    FileController controller;
    controller.workspace()->rename("Same");
    CountingSubscriber renamed(RenamedWorkspaceMessage::typeID, true);

    controller.renameWorkspace("Same");

    REQUIRE(renamed.received == 0);
}

TEST_CASE("FileController - renameDocument sets the title and retitles the document's tab and tree node", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController controller;
    WorkspaceTree tree;
    QTabWidget tab;
    controller.initializeUI(&tree, &tab);
    CountingSubscriber renamed(RenameMessage::typeID);

    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    TextDocumentPtr report = std::make_shared<QTextDocument>("report");
    TextDocumentPtr script = std::make_shared<QTextDocument>("script");
    tree.addReport(df, report);
    tree.addScript(df, script);
    // report/script tabs are QTextBrowsers sharing the document (ReportController/ScriptController::showReport)
    QTextBrowser* reportTab = new QTextBrowser();
    reportTab->setDocument(report.get());
    tab.addTab(reportTab, "Report: orders");
    QTextBrowser* scriptTab = new QTextBrowser();
    scriptTab->setDocument(script.get());
    tab.addTab(scriptTab, "orders.txt");

    REQUIRE(FileController::renameDocument(report, "  Orders summary "));

    REQUIRE(renamed.received == 1);
    REQUIRE(report->metaInformation(QTextDocument::DocumentTitle) == "Orders summary");
    REQUIRE(tab.tabText(0) == "Orders summary");
    REQUIRE(tab.tabText(1) == "orders.txt");
    REQUIRE(tree.reportsItem()->child(0)->text(0) == "Orders summary");
    REQUIRE(tree.scriptsItem()->child(0)->text(0) == "orders");
}

TEST_CASE("FileController - renameDocument ignores an empty or unchanged name", "[FileController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    CountingSubscriber renamed(RenameMessage::typeID);
    TextDocumentPtr script = std::make_shared<QTextDocument>("script");
    script->setMetaInformation(QTextDocument::DocumentTitle, "orders.R");

    REQUIRE_FALSE(FileController::renameDocument(script, "   "));
    REQUIRE_FALSE(FileController::renameDocument(script, "orders.R"));
    REQUIRE_FALSE(FileController::renameDocument(nullptr, "orders.py"));

    REQUIRE(renamed.received == 0);
    REQUIRE(script->metaInformation(QTextDocument::DocumentTitle) == "orders.R");
}
