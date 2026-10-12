#include <catch2/catch_test_macros.hpp>

#include <QListView>
#include <QPushButton>
#include <QTabWidget>
#include <QTimer>

#include "controller/FileController.h"
#include "controller/ReportController.h"
#include "helper/ApplicationHelper.h"
#include "helper/PreferenceHelper.h"
#include "helper/SamplePluginHelper.h"
#include "model/Report.h"
#include "model/dataframe/DataFrame.h"
#include "qt/ChoosePluginDialog.h"
#include "qt/tree/WorkspaceTree.h"

using namespace dtp;

namespace {

// generateReport() runs ChoosePluginDialog modally. Queued before the emit, this fires once the dialog's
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

}  // namespace

TEST_CASE("ReportController - initializeUI throws when the tree is null", "[ReportController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    QTabWidget tabs;
    ReportController reports(files);

    REQUIRE_THROWS_AS(reports.initializeUI(nullptr, &tabs), std::invalid_argument);
}

TEST_CASE("ReportController - initializeUI throws when the tab container is null", "[ReportController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    ReportController reports(files);

    REQUIRE_THROWS_AS(reports.initializeUI(&tree, nullptr), std::invalid_argument);
}

TEST_CASE("ReportController - setPluginLibrary throws when the library is null", "[ReportController]") {
    FileController files;
    ReportController reports(files);

    REQUIRE_THROWS_AS(reports.setPluginLibrary(nullptr), std::invalid_argument);
}

TEST_CASE("ReportController - generateReportRequested handles known and unknown dataframes", "[ReportController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    QTabWidget tabs;
    ReportController reports(files);
    reports.initializeUI(&tree, &tabs);
    // generateReport() requires a plugin library; the sample report plugins stand in for the real ones
    auto library = std::make_shared<PluginLibrary>(samplePluginPath());
    REQUIRE(library->load());
    reports.setPluginLibrary(library);
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    files.workspace()->addDataFrame(df);

    // choosing a plugin publishes ReportCreatedMessage, which the tree (a subscriber) shows under Reports
    bool okEnabled = false;
    answerChoosePluginDialog(true, okEnabled);
    REQUIRE_NOTHROW(emit tree.generateReportRequested(df->id()));
    REQUIRE(okEnabled);
    REQUIRE(tree.reportsItem()->childCount() == 1);
    const WorkspaceTreeItemRawPtr reportNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.reportsItem()->child(0));
    REQUIRE(reportNode != nullptr);
    REQUIRE(reportNode->dataFrameId() == df->id());
    REQUIRE(reportNode->report() != nullptr);

    // unknown dataframes return before the dialog is shown
    REQUIRE_NOTHROW(emit tree.generateReportRequested("no-such-dataframe"));
    REQUIRE(tree.reportsItem()->childCount() == 1);
}

TEST_CASE("ReportController - cancelling the plugin dialog publishes no report", "[ReportController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    QTabWidget tabs;
    ReportController reports(files);
    reports.initializeUI(&tree, &tabs);
    auto library = std::make_shared<PluginLibrary>(samplePluginPath());
    REQUIRE(library->load());
    reports.setPluginLibrary(library);
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    files.workspace()->addDataFrame(df);

    bool okEnabled = false;
    answerChoosePluginDialog(false, okEnabled);
    REQUIRE_NOTHROW(emit tree.generateReportRequested(df->id()));

    REQUIRE(tree.reportsItem()->childCount() == 0);
}

TEST_CASE("ReportController - two reports for one dataframe get different ids", "[ReportController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    QTabWidget tabs;
    ReportController reports(files);
    reports.initializeUI(&tree, &tabs);
    auto library = std::make_shared<PluginLibrary>(samplePluginPath());
    REQUIRE(library->load());
    reports.setPluginLibrary(library);
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    files.workspace()->addDataFrame(df);

    // both reports appear in the tree with the same name (the dataframe's), but are separate documents
    bool okEnabled = false;
    answerChoosePluginDialog(true, okEnabled);
    emit tree.generateReportRequested(df->id());
    answerChoosePluginDialog(true, okEnabled);
    emit tree.generateReportRequested(df->id());
    REQUIRE(tree.reportsItem()->childCount() == 2);
    const auto* n0 = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.reportsItem()->child(0));
    const auto* n1 = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.reportsItem()->child(1));
    REQUIRE(okEnabled);
    REQUIRE(n0 != nullptr);
    REQUIRE(n1 != nullptr);
    REQUIRE(n0->report() != n1->report());
    // ids are uuids (or a random-number fallback), so there is no fixed prefix to check
    REQUIRE(!getReportId(n0->report()).isEmpty());
    REQUIRE(getReportId(n0->report()) != getReportId(n1->report()));
}
