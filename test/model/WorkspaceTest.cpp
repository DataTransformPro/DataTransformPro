#include <QtTest/qtestcase.h>
#include <QtTest/qtestsystem.h>
#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <set>
#include <nlohmann/json.hpp>

#include "catch2/matchers/catch_matchers.hpp"
#include "core/PubSub.h"
#include "model/Workspace.h"
#include "model/Script.h"
#include "model/ReportMessage.h"
#include "model/ScriptMessage.h"
#include "core/Preference.h"

#include "../helper/PreferenceHelper.h"
#include "../helper/ApplicationHelper.h"
#include "../helper/ScopedFileCleanup.h"
#include "model/convert/DateColumnConverter.h"

using namespace dtp;

namespace {
// returns false on timeout so callers can REQUIRE completion
bool waitForCompletion(DataFrameLoader& loader, int maxWaitMs = 5000) {
    // block on the worker thread itself (no polling), then deliver the queued complete() signal
    // that sets the loader's completed flag
    loader.dataThread()->wait(maxWaitMs);
    QCoreApplication::processEvents();
    return loader.hasCompleted();
}

DataFrameMetadataPtr createMetadata() {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);

    const DateColumnConverterPtr converter1 = std::make_shared<DateColumnConverter>("col1", 1, "yyyy-MM-dd HH:mm:ss");
    const DateColumnConverterPtr converter2 = std::make_shared<DateColumnConverter>("col2", 2, "yyyy/MM/dd");

    meta->setColumnConverter(1, converter1);
    meta->setColumnConverter(2, converter2);
    return meta;
}

DataFrameMetadataPtr createMetadataGeneCancerSig() {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(16);

    meta->setDelimiter(",");
    meta->setColumnType(0, characterColumn);  // gene
    meta->setColumnType(1, characterColumn);  // cancer
    meta->setColumnType(2, categoryColumn);   // gene_type
    meta->setColumnType(3, realColumn);       // t_alt_count
    meta->setColumnType(4, realColumn);       // purity
    meta->setColumnType(5, realColumn);       // ploidy
    meta->setColumnType(6, realColumn);       // XXXX
    meta->setColumnType(7, realColumn);       // t_ref_count
    meta->setColumnType(8, realColumn);       // t_depth
    meta->setColumnType(9, realColumn);       // dna_vaf
    meta->setColumnType(10, realColumn);      // p_value_raw
    meta->setColumnType(11, realColumn);      // slope
    meta->setColumnType(12, realColumn);      // p_cnv
    meta->setColumnType(13, integerColumn);   // mutation_count
    meta->setColumnType(14, realColumn);      // p_value
    meta->setColumnType(15, categoryColumn);  // cnv_type

    return meta;
}
}  // namespace

TEST_CASE("workspace default ctor", "[Workspace]") {
    Workspace workspace;
    REQUIRE(workspace.id() != "");
    REQUIRE(workspace.name() == "My Workspace");
}

TEST_CASE("workspace ctor", "[Workspace]") {
    Workspace workspace("id1", "name1");
    REQUIRE(workspace.id() == "id1");
    REQUIRE(workspace.name() == "name1");
}

TEST_CASE("workspace dataframe", "[Workspace]") {
    std::string name = "df";
    Workspace workspace("id1", "name1");

    DataFramePtr df = std::make_shared<DataFrame>(name, standardPreferences());
    workspace.addDataFrame(df);
    REQUIRE(workspace.dataFrameCount() == 1);
    // DF id is not persisted
    REQUIRE(workspace.getDataFrameByName(name) != nullptr);

    workspace.removeDataFrame(df->id());
    REQUIRE(workspace.dataFrameCount() == 0);
    // DF id is not persisted
    REQUIRE(workspace.getDataFrameByName(name) == nullptr);
}

TEST_CASE("workspace all dataframes", "[Workspace]") {
    const char* name = "df";
    Workspace workspace("id1", "name1");
    const DataFramePtr df = std::make_shared<DataFrame>(name, standardPreferences());
    workspace.addDataFrame(df);
    const DataFramePtr df2 = std::make_shared<DataFrame>("df2", standardPreferences());
    workspace.addDataFrame(df2);
    const DataFrameVectorPtr vec = workspace.allDataFrames();
    REQUIRE(vec->size() == 2);
}

TEST_CASE("save and restore workspace", "[Workspace]") {
    // Workspace::load() reconstructs its dataframes asynchronously: completion arrives via a
    // cross-thread queued signal/slot (DataFrameDataThread::complete -> DataFrameLoader's
    // dataFrameThreadFinished slot -> DataFrameLoadedMessage -> Workspace::handleMessage), which
    // only gets dispatched while an event loop is running and pumped on this thread.
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    const std::filesystem::path tempDir = std::filesystem::path(REPO_DIR) / "temp";
    InputConversionPtr conversion = std::make_shared<InputConversion>();

    std::string lastDir = "Users/smerz/foo";
    Workspace wk("id1", "workspace1");
    wk.updateLastDirectory(lastDir);
    auto prefs = standardPreferences();
    // POS
    DataFrameMetadataPtr meta = createMetadataGeneCancerSig();
    DataFrameLoader loaderPos(std::filesystem::path(REPO_DIR) / "data" / "medium_154.csv", meta, prefs, conversion);
    loaderPos.spawn(NO_ID);
    REQUIRE(waitForCompletion(loaderPos));
    wk.addDataFrame(loaderPos.dataFrame());

    // NEG
    DataFrameMetadataPtr metaNeg = createMetadataGeneCancerSig();
    DataFrameLoader loaderNeg(std::filesystem::path(REPO_DIR) / "data" / "gene_cancer_sig_neg.csv", metaNeg, prefs, conversion);
    loaderNeg.spawn(NO_ID);
    REQUIRE(waitForCompletion(loaderNeg));
    wk.addDataFrame(loaderNeg.dataFrame());

    FileGroupPtr posGroup = std::make_shared<FileGroup>("medium");
    posGroup->addDataFrame(loaderPos.dataFrame());
    wk.addFileGroup(posGroup);

    FileGroupPtr negGroup = std::make_shared<FileGroup>("sig neg");
    negGroup->addDataFrame(loaderNeg.dataFrame());
    wk.addFileGroup(negGroup);

    std::filesystem::path output = wk.save(tempDir);

    // Ensure cleanup happens even if assertions fail or exceptions are thrown
    const ScopedFileCleanup cleanup{output};

    // NOW LOAD
    DataFramePtr posFrame = loaderPos.dataFrame();
    DataFramePtr negFrame = loaderNeg.dataFrame();
    WorkspacePtr wk2 = Workspace::load(output, prefs);

    // wait for wk2's async dataframe loaders to complete and their completion messages to be
    // dispatched (see comment above)
    bool successfulCompletion = QTest::qWaitFor([&] { return wk2->dataFrameCount() >= wk.dataFrameCount(); }, 5000);

    REQUIRE(successfulCompletion == true);
    REQUIRE(wk.id() == wk2->id());
    REQUIRE(wk.lastDirectory() == wk2->lastDirectory());
    REQUIRE(wk.dataFrameCount() == wk2->dataFrameCount());
    // DataFramePtr posFrameLoaded = wk2->getDataFrame(posFrame->id());

    // check groups
    REQUIRE(2 == wk2->groupCount());
    FileGroupVector groupsLoaded = wk2->allGroups();

    // order flips around, so compare as a set - both groups must be present, not one twice
    const std::set<Id> loadedIds = {groupsLoaded.at(0)->id(), groupsLoaded.at(1)->id()};
    REQUIRE(loadedIds == std::set<Id>{posGroup->id(), negGroup->id()});

    // GROUP 1 - check
    FileGroupPtr grpCheck1 = wk2->getFileGroup(posGroup->id());
    REQUIRE(1 == grpCheck1->size());
    // DF does not preserve id when serialized
    DataFramePtr check1 = grpCheck1->getDataFrameByName(posFrame->name());
    REQUIRE(check1 != nullptr);
    REQUIRE(posFrame->name() == check1->name());

    // GROUP 2 - check
    FileGroupPtr grpCheck2 = wk2->getFileGroup(negGroup->id());
    DataFramePtr check2 = grpCheck2->getDataFrameByName(negFrame->name());
    REQUIRE(check2 != nullptr);
    REQUIRE(negFrame->name() == check2->name());

    // check dataframe metadata loaded correctly
    DataFramePtr orgDataFrame = wk.getDataFrame(posFrame->id());
    DataFramePtr loadedDataFrame = wk2->getDataFrame(posFrame->id());

    // TODO no column converter tests
    REQUIRE(orgDataFrame->metadata()->columns() == loadedDataFrame->metadata()->columns());
}

TEST_CASE("Workspace::load skips a dataframe whose file failed to load", "[Workspace]") {
    // Simulates reopening a saved workspace after one of its referenced CSV files has been
    // deleted/moved - Workspace::load() must skip that dataframe (and log an error) instead of
    // silently registering a broken, unloaded DataFrame as if it had loaded fine.
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    const std::filesystem::path tempDir = std::filesystem::path(REPO_DIR) / "temp";
    InputConversionPtr conversion = std::make_shared<InputConversion>();
    auto prefs = standardPreferences();

    Workspace wk("id-fail-test", "workspace-fail-test");

    // a dataframe that loads successfully
    DataFrameMetadataPtr goodMeta = createMetadataGeneCancerSig();
    DataFrameLoader goodLoader(std::filesystem::path(REPO_DIR) / "data" / "gene_cancer_sig_neg.csv", goodMeta, prefs, conversion);
    goodLoader.spawn(NO_ID);
    REQUIRE(waitForCompletion(goodLoader));
    REQUIRE_FALSE(goodLoader.loadFailed());
    wk.addDataFrame(goodLoader.dataFrame());

    // a dataframe pointing at a file that does not exist - e.g. deleted/moved after the
    // workspace was last saved
    DataFrameMetadataPtr badMeta = createMetadataGeneCancerSig();
    DataFrameLoader badLoader(std::filesystem::path(REPO_DIR) / "data" / "does_not_exist_12345.csv", badMeta, prefs, conversion);
    badLoader.spawn(NO_ID);
    REQUIRE(waitForCompletion(badLoader));
    REQUIRE(badLoader.loadFailed());
    wk.addDataFrame(badLoader.dataFrame());

    REQUIRE(wk.dataFrameCount() == 2);

    std::filesystem::path output = wk.save(tempDir);

    // Ensure cleanup happens even if assertions fail or exceptions are thrown
    const ScopedFileCleanup cleanup{output};

    WorkspacePtr wk2 = Workspace::load(output, prefs);

    // only the dataframe that actually loaded should be present in the reloaded workspace
    REQUIRE(wk2->dataFrameCount() == 1);
    REQUIRE(wk2->getDataFrameByName(goodLoader.dataFrame()->name()) != nullptr);
    REQUIRE(wk2->getDataFrameByName(badLoader.dataFrame()->name()) == nullptr);
    // the failed loader must not linger, or the file could never be reopened in wk2
    REQUIRE(wk2->loader(badLoader.dataFrame()) == nullptr);
}

TEST_CASE("Workspace can reopen a file after a failed load", "[Workspace]") {
    // A failed DataFrameDataThread never emits complete(), so its loader is not removed by the
    // normal completion path. loadNewDataFrame() for the same path must still work once the
    // file has been restored, rather than being ignored as "already loading".
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    const std::filesystem::path tempDir = std::filesystem::path(REPO_DIR) / "temp";
    const std::filesystem::path path = tempDir / "reopen_after_failed_load.csv";
    std::filesystem::remove(path);
    const ScopedFileCleanup cleanup{path};

    InputConversionPtr conversion = std::make_shared<InputConversion>();
    auto prefs = standardPreferences();
    // gene_cancer_sig_neg.csv - same layout as createMetadataGeneCancerSig()
    const std::vector<ColumnType> columnTypes = {characterColumn, characterColumn, categoryColumn, realColumn,    realColumn, realColumn,
                                                 realColumn,      realColumn,      realColumn,     realColumn,    realColumn, realColumn,
                                                 realColumn,      integerColumn,   realColumn,     categoryColumn};

    Workspace wk("id-reopen-test", "workspace-reopen-test");

    // first attempt - file is missing, so the load fails
    wk.loadNewDataFrame(path, columnTypes, conversion, ",", prefs);
    // only used to look the loader up by path
    const DataFramePtr probe = std::make_shared<DataFrame>(path, prefs);
    const DataFrameLoaderPtr failedLoader = wk.loader(probe);
    REQUIRE(failedLoader != nullptr);
    REQUIRE(waitForCompletion(*failedLoader));
    REQUIRE(failedLoader->loadFailed());
    REQUIRE(wk.dataFrameCount() == 0);

    // restore the file and try again
    std::filesystem::copy_file(std::filesystem::path(REPO_DIR) / "data" / "gene_cancer_sig_neg.csv", path);
    wk.loadNewDataFrame(path, columnTypes, conversion, ",", prefs);

    const DataFrameLoaderPtr newLoader = wk.loader(probe);
    REQUIRE(newLoader != nullptr);
    REQUIRE(newLoader != failedLoader);

    // completion is delivered via queued signal -> DataFrameLoadedMessage -> Workspace::handleMessage
    REQUIRE(QTest::qWaitFor([&] { return wk.dataFrameCount() == 1; }, 5000));
    REQUIRE_FALSE(newLoader->loadFailed());
}

namespace {
TextDocumentPtr createReport(const Id& id, const QString& text) {
    TextDocumentPtr doc = std::make_shared<QTextDocument>();
    doc->setPlainText(text);
    setReportId(*doc, id);
    return doc;
}
}  // namespace

TEST_CASE("Workspace adds report on ReportCreatedMessage", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    Workspace wk("id-report", "workspace-report");
    TextDocumentPtr doc = createReport("r-1", "report body");

    ReportCreatedMessage msg(nullptr, doc);
    PubSub::instance()->publish(msg);

    REQUIRE(wk.reportCount() == 1);
    REQUIRE(wk.getReport("r-1") == doc);
}

TEST_CASE("Workspace addScript ignores null and duplicate scripts", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    Workspace wk("id-script-add", "workspace-script-add");
    TextDocumentPtr script = std::make_shared<QTextDocument>("script body");

    wk.addScript(nullptr);
    wk.addScript(script);
    wk.addScript(script);

    REQUIRE(wk.scriptCount() == 1);
}

TEST_CASE("Workspace deletes only the matching script on DeleteScriptMessage", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    Workspace wk("id-script-delete", "workspace-script-delete");
    TextDocumentPtr first = std::make_shared<QTextDocument>("first");
    TextDocumentPtr second = std::make_shared<QTextDocument>("second");
    wk.addScript(first);
    wk.addScript(second);

    DeleteScriptMessage msg(first);
    PubSub::instance()->publish(msg);
    REQUIRE(wk.scriptCount() == 1);

    // a script the workspace does not hold is a no-op
    DeleteScriptMessage unknown(std::make_shared<QTextDocument>("unknown"));
    PubSub::instance()->publish(unknown);
    REQUIRE(wk.scriptCount() == 1);

    wk.deleteScript(second);
    REQUIRE(wk.scriptCount() == 0);
}

TEST_CASE("Workspace deletes only the matching report on DeleteReportMessage", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    Workspace wk("id-report-delete", "workspace-report-delete");
    TextDocumentPtr first = createReport("r-1", "first");
    TextDocumentPtr second = createReport("r-2", "second");
    wk.addReport(first);
    wk.addReport(second);

    DeleteReportMessage msg(first);
    PubSub::instance()->publish(msg);
    REQUIRE(wk.reportCount() == 1);
    REQUIRE(wk.getReport("r-1") == nullptr);
    REQUIRE(wk.getReport("r-2") == second);

    // a report the workspace does not hold is a no-op, even with a matching id
    DeleteReportMessage unknown(createReport("r-2", "other document"));
    PubSub::instance()->publish(unknown);
    REQUIRE(wk.reportCount() == 1);

    wk.deleteReport(nullptr);
    REQUIRE(wk.reportCount() == 1);

    wk.deleteReport(second);
    REQUIRE(wk.reportCount() == 0);
}

TEST_CASE("Workspace report with same id replaces previous report", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    Workspace wk("id-report", "workspace-report");
    TextDocumentPtr first = createReport("r-1", "first");
    TextDocumentPtr second = createReport("r-1", "second");

    wk.addReport(first);
    wk.addReport(second);

    REQUIRE(wk.reportCount() == 1);
    REQUIRE(wk.getReport("r-1") == second);
}

TEST_CASE("Workspace ignores null report and report without id", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    Workspace wk("id-report", "workspace-report");

    wk.addReport(nullptr);
    wk.addReport(std::make_shared<QTextDocument>());

    REQUIRE(wk.reportCount() == 0);
    REQUIRE(wk.getReport("missing") == nullptr);
}

TEST_CASE("save and restore workspace reports", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const std::filesystem::path tempDir = std::filesystem::path(REPO_DIR) / "temp";
    auto prefs = standardPreferences();

    Workspace wk("id-report-save", "workspace-report-save");
    wk.addReport(createReport("r-1", "first report"));
    wk.addReport(createReport("r-2", "second report"));

    std::filesystem::path output = wk.save(tempDir);
    const ScopedFileCleanup cleanup{output};

    WorkspacePtr wk2 = Workspace::load(output, prefs);

    REQUIRE(wk2->reportCount() == 2);
    REQUIRE(wk2->getReport("r-1") != nullptr);
    REQUIRE(wk2->getReport("r-1")->toPlainText() == "first report");
    REQUIRE(wk2->getReport("r-2") != nullptr);
    REQUIRE(wk2->getReport("r-2")->toPlainText() == "second report");
}

TEST_CASE("save and restore workspace scripts", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const std::filesystem::path tempDir = std::filesystem::path(REPO_DIR) / "temp";
    auto prefs = standardPreferences();

    Workspace wk("id-script-save", "workspace-script-save");
    TextDocumentPtr first = std::make_shared<QTextDocument>();
    first->setPlainText("first script\nsecond line");
    setScriptId(*first, "sc-1");
    setScriptDataFrameId(*first, "df-1");
    setScriptLanguage(*first, api::ScriptLanguage::Python);
    first->setMetaInformation(QTextDocument::DocumentTitle, "orders.py");
    TextDocumentPtr second = std::make_shared<QTextDocument>();
    second->setPlainText("second script");
    setScriptDataFrameId(*second, "df-2");
    setScriptLanguage(*second, api::ScriptLanguage::R);
    wk.addScript(first);
    wk.addScript(second);

    std::filesystem::path output = wk.save(tempDir);
    const ScopedFileCleanup cleanup{output};

    WorkspacePtr wk2 = Workspace::load(output, prefs);

    const std::vector<TextDocumentPtr> scripts = wk2->allScripts();
    REQUIRE(scripts.size() == 2);
    REQUIRE(scripts[0]->toPlainText() == "first script\nsecond line");
    REQUIRE(scriptId(scripts[0]) == "sc-1");
    REQUIRE(scriptDataFrameId(scripts[0]) == "df-1");
    REQUIRE(scriptLanguage(scripts[0]) == api::ScriptLanguage::Python);
    REQUIRE(scripts[0]->metaInformation(QTextDocument::DocumentTitle) == "orders.py");
    REQUIRE(scripts[1]->toPlainText() == "second script");
    REQUIRE(scriptDataFrameId(scripts[1]) == "df-2");
    REQUIRE(scriptLanguage(scripts[1]) == api::ScriptLanguage::R);
}

TEST_CASE("workspace load gives a script saved without an id a new one", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const std::filesystem::path tempDir = std::filesystem::path(REPO_DIR) / "temp";
    auto prefs = standardPreferences();

    Workspace wk("id-script-noid", "workspace-script-noid");
    wk.addScript(std::make_shared<QTextDocument>("old script"));
    std::filesystem::path output = wk.save(tempDir);
    const ScopedFileCleanup cleanup{output};

    // scripts saved before ids existed have no "id" key
    nlohmann::ordered_json json;
    {
        std::ifstream in(output);
        json = nlohmann::ordered_json::parse(in);
    }
    json["scripts"][0].erase("id");
    {
        std::ofstream out(output);
        out << json.dump();
    }

    WorkspacePtr wk2 = Workspace::load(output, prefs);

    REQUIRE(wk2->scriptCount() == 1);
    REQUIRE_FALSE(scriptId(wk2->allScripts()[0]).empty());
}

TEST_CASE("workspace load skips a bad script and keeps the rest", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const std::filesystem::path tempDir = std::filesystem::path(REPO_DIR) / "temp";
    auto prefs = standardPreferences();

    Workspace wk("id-script-bad", "workspace-script-bad");
    TextDocumentPtr good = std::make_shared<QTextDocument>("good script");
    wk.addScript(good);
    std::filesystem::path output = wk.save(tempDir);
    const ScopedFileCleanup cleanup{output};

    // add an entry with no text to the saved file
    nlohmann::ordered_json json;
    {
        std::ifstream in(output);
        json = nlohmann::ordered_json::parse(in);
    }
    json["scripts"].push_back({{"dataFrameId", "df-x"}});
    {
        std::ofstream out(output);
        out << json.dump();
    }

    WorkspacePtr wk2 = Workspace::load(output, prefs);

    REQUIRE(wk2->scriptCount() == 1);
    REQUIRE(wk2->allScripts()[0]->toPlainText() == "good script");
}

TEST_CASE("save and restore workspace open tabs", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const std::filesystem::path tempDir = std::filesystem::path(REPO_DIR) / "temp";
    auto prefs = standardPreferences();

    Workspace wk("id-tabs-save", "workspace-tabs-save");
    const std::vector<WorkspaceTab> tabs = {
        {std::string(WorkspaceTab::DATAFRAME), "df-1"},
        {std::string(WorkspaceTab::REPORT), "r-1"},
        {std::string(WorkspaceTab::SCRIPT), "sc-1"},
    };
    wk.setOpenTabs(tabs, 1);

    std::filesystem::path output = wk.save(tempDir);
    const ScopedFileCleanup cleanup{output};

    WorkspacePtr wk2 = Workspace::load(output, prefs);

    REQUIRE(wk2->openTabsRecorded());
    REQUIRE(wk2->openTabs() == tabs);
    REQUIRE(wk2->currentTab() == 1);
}

TEST_CASE("version 1 workspace does not record its open tabs", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const std::filesystem::path tempDir = std::filesystem::path(REPO_DIR) / "temp";
    auto prefs = standardPreferences();

    Workspace wk("id-tabs-v1", "workspace-tabs-v1");
    wk.setOpenTabs({}, -1);
    std::filesystem::path output = wk.save(tempDir);
    const ScopedFileCleanup cleanup{output};

    // older files always wrote an empty "tabs" array, which must not mean "no tabs open"
    nlohmann::ordered_json json;
    {
        std::ifstream in(output);
        json = nlohmann::ordered_json::parse(in);
    }
    json["version"] = "1";
    {
        std::ofstream out(output);
        out << json.dump();
    }

    WorkspacePtr wk2 = Workspace::load(output, prefs);

    REQUIRE_FALSE(wk2->openTabsRecorded());
    REQUIRE(wk2->openTabs().empty());
}

TEST_CASE("workspace open tabs ignore an out of range current tab", "[Workspace]") {
    Workspace wk("id-tabs-current", "workspace-tabs-current");
    wk.setOpenTabs({{std::string(WorkspaceTab::DATAFRAME), "df-1"}}, 5);
    REQUIRE(wk.currentTab() == -1);
}

TEST_CASE("workspace preference overrides persist and win over later global edits", "[Workspace]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const std::filesystem::path tempDir = std::filesystem::path(REPO_DIR) / "temp";
    UserPreferenceListPtr global = std::make_shared<UserPreferenceList>();
    global->addPreference(std::make_shared<UserPreference>(PREF_FIELD_DELIM, PREF_CAT_DATA_PROCESS, "Field Delimiter", ",", std::vector<std::string>{"data"},
                                                           UserPreferenceType::String));
    global->addPreference(std::make_shared<UserPreference>(PREF_FIELD_DATE_FORMAT, PREF_CAT_DATA_PROCESS, "Date Format", "dd-MM-yyyy",
                                                           std::vector<std::string>{"date"}, UserPreferenceType::String));

    Workspace wk("id-pref-save", "workspace-pref-save");
    wk.preferences()->addPreference(std::make_shared<UserPreference>(PREF_FIELD_DELIM, PREF_CAT_DATA_PROCESS, "Field Delimiter", ";",
                                                                     std::vector<std::string>{"data"}, UserPreferenceType::String));

    std::filesystem::path output = wk.save(tempDir);
    const ScopedFileCleanup cleanup{output};

    WorkspacePtr wk2 = Workspace::load(output, global);
    // only the override is stored - globals are not copied into the workspace layer
    REQUIRE(wk2->preferences()->size() == 1);

    // a global edit made after the workspace loaded is still picked up
    global->updatePreference(PREF_CAT_DATA_PROCESS, PREF_FIELD_DATE_FORMAT, "yyyy-MM-dd");
    global->updatePreference(PREF_CAT_DATA_PROCESS, PREF_FIELD_DELIM, "|");

    UserPreferenceListPtr effective = wk2->effectivePreferences(global);
    REQUIRE(effective->size() == 2);
    REQUIRE(effective->preference(PREF_CAT_DATA_PROCESS, PREF_FIELD_DELIM)->value() == ";");
    REQUIRE(effective->preference(PREF_CAT_DATA_PROCESS, PREF_FIELD_DATE_FORMAT)->value() == "yyyy-MM-dd");
    // the effective list is a copy - editing it does not change the workspace overrides
    effective->updatePreference(PREF_CAT_DATA_PROCESS, PREF_FIELD_DELIM, "\t");
    REQUIRE(wk2->preferences()->preference(PREF_CAT_DATA_PROCESS, PREF_FIELD_DELIM)->value() == ";");
}

TEST_CASE("workspace file is named by id", "[Workspace]") {
    Workspace wk("w_named", "my workspace");
    const std::filesystem::path output = wk.save(std::filesystem::path("temp") / "ignored.wk");
    const ScopedFileCleanup cleanup{output};

    REQUIRE(output == std::filesystem::path("temp") / "w_named.wk");
    REQUIRE(std::filesystem::exists(output));
}

TEST_CASE("migrateWorkspaceFiles renames name-based workspace files to id", "[Workspace]") {
    const std::filesystem::path dir = std::filesystem::path("temp") / "wk_migrate";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);

    auto write = [&dir](const std::string& stem, const std::string& content) {
        std::ofstream(dir / (stem + std::string(Workspace::FILE_EXTENSION))) << content;
    };
    write("first", R"({"id": "w1", "workspace": "first"})");
    write("w2", R"({"id": "w2", "workspace": "already migrated"})");
    write("clash", R"({"id": "w2", "workspace": "clash"})");  // target w2.wk exists
    write("broken", "not json");

    const std::unordered_map<std::string, Id> stemToId = Workspace::migrateWorkspaceFiles(dir);

    REQUIRE(std::filesystem::exists(dir / "w1.wk"));
    REQUIRE_FALSE(std::filesystem::exists(dir / "first.wk"));
    REQUIRE(std::filesystem::exists(dir / "w2.wk"));
    REQUIRE(std::filesystem::exists(dir / "clash.wk"));
    REQUIRE(std::filesystem::exists(dir / "broken.wk"));

    REQUIRE(stemToId.at("first") == "w1");
    REQUIRE(stemToId.at("already migrated") == "w2");
    // not migrated, so references to it must stay as they are
    REQUIRE_FALSE(stemToId.contains("clash"));
    REQUIRE_FALSE(stemToId.contains("broken"));

    // idempotent: the renamed stem is gone, but its workspace name still resolves (e.g. a config not yet saved)
    REQUIRE(Workspace::migrateWorkspaceFiles(dir).at("first") == "w1");

    std::filesystem::remove_all(dir);
}
