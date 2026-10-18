#include <catch2/catch_test_macros.hpp>

#include <QListView>
#include <QFontDatabase>
#include <QPushButton>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTimer>

#include "controller/FileController.h"
#include "controller/ScriptController.h"
#include "core/PubSub.h"
#include "helper/ApplicationHelper.h"
#include "helper/PreferenceHelper.h"
#include "helper/SamplePluginHelper.h"
#include "model/Script.h"
#include "model/ScriptMessage.h"
#include "model/dataframe/DataFrame.h"
#include "qt/ChoosePluginDialog.h"
#include "qt/tree/WorkspaceTree.h"

using namespace dtp;

namespace {

// generateScript() runs ChoosePluginDialog modally. Queued before the emit, this fires once the dialog's
// event loop has started: it selects the first plugin and presses OK (accept), or presses Cancel.
// REQUIRE can't throw out of a Qt event handler, so what was seen is reported back via okEnabled.
void answerChoosePluginDialog(bool accept, bool& okEnabled) {
    QTimer::singleShot(0, [accept, &okEnabled] {
        QWidget* modal = QApplication::activeModalWidget();
        auto* dialog = qobject_cast<ChoosePluginDialog*>(modal);
        if (dialog == nullptr) {
            if (modal != nullptr) modal->close();  // never leave a modal open - the test would hang
            return;
        }
        auto* list = dialog->findChild<QListView*>("pluginListView");
        auto* ok = dialog->findChild<QPushButton*>("okButton");
        auto* cancel = dialog->findChild<QPushButton*>("cancelButton");
        if (list == nullptr || ok == nullptr || cancel == nullptr) {
            dialog->reject();
            return;
        }
        if (!accept) {
            cancel->click();
            return;
        }
        list->setCurrentIndex(list->model()->index(0, 0));
        okEnabled = ok->isEnabled();
        if (okEnabled) {
            ok->click();
        } else {
            dialog->reject();
        }
    });
}

// a controller wired to a tree, tab container and the sample plugin library, with one dataframe loaded
struct ScriptFixture {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    QTabWidget tabs;
    // declared before the controller so it outlives it - the controller doesn't own it
    std::shared_ptr<PluginLibrary> library = std::make_shared<PluginLibrary>(samplePluginPath());
    ScriptController scripts{files};
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());

    ScriptFixture() {
        scripts.initializeUI(&tree, &tabs);
        // generateScript() requires a plugin library; the sample script plugin stands in for the real ones
        REQUIRE(library->load());
        scripts.setPluginLibrary(library.get());
        files.workspace()->addDataFrame(df);
    }
};

}  // namespace

TEST_CASE("ScriptController - initializeUI throws when the tree is null", "[ScriptController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    QTabWidget tabs;
    ScriptController scripts(files);

    REQUIRE_THROWS_AS(scripts.initializeUI(nullptr, &tabs), std::invalid_argument);
}

TEST_CASE("ScriptController - initializeUI throws when the tab container is null", "[ScriptController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    ScriptController scripts(files);

    REQUIRE_THROWS_AS(scripts.initializeUI(&tree, nullptr), std::invalid_argument);
}

TEST_CASE("ScriptController - setPluginLibrary throws when the library is null", "[ScriptController]") {
    FileController files;
    ScriptController scripts(files);

    REQUIRE_THROWS_AS(scripts.setPluginLibrary(nullptr), std::invalid_argument);
}

TEST_CASE("ScriptController - published ScriptCreatedMessage reaches the tree and the workspace", "[ScriptController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    QTabWidget tabs;
    ScriptController scripts(files);
    scripts.initializeUI(&tree, &tabs);
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    files.workspace()->addDataFrame(df);

    // what generateScript() publishes once a plugin has filled the document
    TextDocumentPtr doc = std::make_shared<QTextDocument>("script body");
    ScriptCreatedMessage msg(df, doc);
    PubSub::instance()->publish(msg);

    REQUIRE(tree.scriptsItem()->childCount() == 1);
    const auto* scriptNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.scriptsItem()->child(0));
    REQUIRE(scriptNode != nullptr);
    REQUIRE(scriptNode->dataFrameId() == df->id());
    REQUIRE(scriptNode->document() == doc);
    REQUIRE(files.workspace()->scriptCount() == 1);
}

TEST_CASE("ScriptController - showReport ignores a null script", "[ScriptController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    QTabWidget tabs;
    ScriptController scripts(files);
    scripts.initializeUI(&tree, &tabs);

    REQUIRE_NOTHROW(scripts.showReport("orders", nullptr));
    REQUIRE(tabs.count() == 0);
}

TEST_CASE("ScriptController - showReport opens one fixed-width tab per script, titled by the document", "[ScriptController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    QTabWidget tabs;
    ScriptController scripts(files);
    scripts.initializeUI(&tree, &tabs);

    TextDocumentPtr first = std::make_shared<QTextDocument>("first body");
    first->setMetaInformation(QTextDocument::DocumentTitle, "orders.R");
    TextDocumentPtr second = std::make_shared<QTextDocument>("second body");
    second->setMetaInformation(QTextDocument::DocumentTitle, "customers.R");

    scripts.showReport("orders", first);
    REQUIRE(tabs.count() == 1);
    REQUIRE(tabs.tabText(0) == "orders.R");
    const auto* browser = qobject_cast<QTextBrowser*>(tabs.widget(0));
    REQUIRE(browser != nullptr);
    REQUIRE(browser->document() == first.get());
    const QFont fixed = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    REQUIRE(browser->font().family() == fixed.family());
    REQUIRE(first->defaultFont().family() == fixed.family());

    scripts.showReport("customers", second);
    REQUIRE(tabs.count() == 2);
    REQUIRE(tabs.tabText(1) == "customers.R");
    REQUIRE(tabs.currentIndex() == 1);

    // showing an already open script selects its tab instead of adding another
    scripts.showReport("orders", first);
    REQUIRE(tabs.count() == 2);
    REQUIRE(tabs.currentIndex() == 0);
}

#ifdef DTP_OSX
TEST_CASE_METHOD(ScriptFixture, "ScriptController - generateScriptRequested handles known and unknown dataframes", "[ScriptController][SamplePlugins]") {

    // choosing a plugin publishes ScriptCreatedMessage, which the tree and workspace (subscribers) pick up
    bool okEnabled = false;
    answerChoosePluginDialog(true, okEnabled);
    REQUIRE_NOTHROW(emit tree.generateScriptRequested(df->id(), api::ScriptLanguage::R));
    REQUIRE(okEnabled);
    REQUIRE(tree.scriptsItem()->childCount() == 1);
    const auto* scriptNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.scriptsItem()->child(0));
    REQUIRE(scriptNode != nullptr);
    REQUIRE(scriptNode->dataFrameId() == df->id());
    const TextDocumentPtr doc = scriptNode->document();
    REQUIRE(doc != nullptr);
    REQUIRE(scriptDataFrameId(doc) == df->id());
    // the sample plugin writes the spec it was given into the script
    REQUIRE(doc->toPlainText().contains("# Sample Script"));
    REQUIRE(doc->toPlainText().contains("# dataframe: orders"));
    REQUIRE(scriptLanguage(doc) == api::ScriptLanguage::R);
    REQUIRE(files.workspace()->scriptCount() == 1);

    // unknown dataframes return before the dialog is shown
    REQUIRE_NOTHROW(emit tree.generateScriptRequested("no-such-dataframe", api::ScriptLanguage::R));
    REQUIRE(tree.scriptsItem()->childCount() == 1);
}

TEST_CASE_METHOD(ScriptFixture, "ScriptController - Python script request keeps its language", "[ScriptController][SamplePlugins]") {

    bool okEnabled = false;
    answerChoosePluginDialog(true, okEnabled);
    emit tree.generateScriptRequested(df->id(), api::ScriptLanguage::Python);
    REQUIRE(okEnabled);
    REQUIRE(tree.scriptsItem()->childCount() == 1);
    const auto* scriptNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.scriptsItem()->child(0));
    REQUIRE(scriptNode != nullptr);
    REQUIRE(scriptLanguage(scriptNode->document()) == api::ScriptLanguage::Python);
}

TEST_CASE_METHOD(ScriptFixture, "ScriptController - cancelling the plugin dialog publishes no script", "[ScriptController][SamplePlugins]") {

    bool okEnabled = false;
    answerChoosePluginDialog(false, okEnabled);
    REQUIRE_NOTHROW(emit tree.generateScriptRequested(df->id(), api::ScriptLanguage::R));

    REQUIRE(tree.scriptsItem()->childCount() == 0);
    REQUIRE(files.workspace()->scriptCount() == 0);
}

TEST_CASE_METHOD(ScriptFixture, "ScriptController - two scripts for one dataframe are separate documents", "[ScriptController][SamplePlugins]") {

    bool okEnabled = false;
    answerChoosePluginDialog(true, okEnabled);
    emit tree.generateScriptRequested(df->id(), api::ScriptLanguage::R);
    answerChoosePluginDialog(true, okEnabled);
    emit tree.generateScriptRequested(df->id(), api::ScriptLanguage::R);
    REQUIRE(okEnabled);
    REQUIRE(tree.scriptsItem()->childCount() == 2);
    const auto* n0 = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.scriptsItem()->child(0));
    const auto* n1 = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.scriptsItem()->child(1));
    REQUIRE(n0 != nullptr);
    REQUIRE(n1 != nullptr);
    REQUIRE(n0->document() != n1->document());
    REQUIRE(files.workspace()->scriptCount() == 2);
}
#endif
