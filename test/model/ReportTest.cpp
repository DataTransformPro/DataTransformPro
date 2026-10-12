#include <catch2/catch_test_macros.hpp>

#include <nlohmann/json.hpp>

#include "helper/ApplicationHelper.h"
#include "model/LoadException.h"
#include "model/Report.h"

using namespace dtp;

TEST_CASE("Report - set then get returns same id", "[Report]") {
    auto doc = std::make_shared<QTextDocument>();
    const Id id = generateId("r");

    setReportId(*doc, id);

    REQUIRE(getReportId(doc).toStdString() == id);
}

TEST_CASE("Report - document without id returns empty id", "[Report]") {
    auto doc = std::make_shared<QTextDocument>();

    REQUIRE(getReportId(doc).toStdString().empty());
}

TEST_CASE("Report - setting id again overwrites previous id", "[Report]") {
    auto doc = std::make_shared<QTextDocument>();

    setReportId(*doc, "first");
    setReportId(*doc, "second");

    REQUIRE(getReportId(doc).toStdString() == "second");
}

TEST_CASE("Report - empty id round trips", "[Report]") {
    auto doc = std::make_shared<QTextDocument>();

    setReportId(*doc, "first");
    setReportId(*doc, "");

    REQUIRE(getReportId(doc).toStdString().empty());
}

TEST_CASE("Report - sentinel ids round trip", "[Report]") {
    auto doc = std::make_shared<QTextDocument>();

    setReportId(*doc, BAD_ID);
    REQUIRE(getReportId(doc).toStdString() == BAD_ID);

    setReportId(*doc, NO_ID);
    REQUIRE(getReportId(doc).toStdString() == NO_ID);
}

TEST_CASE("Report - non-ascii id round trips", "[Report]") {
    auto doc = std::make_shared<QTextDocument>();
    const Id id = "report-\xC3\xA9\xE2\x82\xAC-1";  // UTF-8 "é€"

    setReportId(*doc, id);

    REQUIRE(getReportId(doc).toStdString() == id);
}

TEST_CASE("Report - id is shared between copies of the same document pointer", "[Report]") {
    auto doc = std::make_shared<QTextDocument>();
    TextDocumentPtr copy = doc;

    setReportId(*doc, "shared");

    REQUIRE(getReportId(copy).toStdString() == "shared");
}

TEST_CASE("Report - ids on separate documents are independent", "[Report]") {
    auto doc1 = std::make_shared<QTextDocument>();
    auto doc2 = std::make_shared<QTextDocument>();

    setReportId(*doc1, "one");
    setReportId(*doc2, "two");

    REQUIRE(getReportId(doc1).toStdString() == "one");
    REQUIRE(getReportId(doc2).toStdString() == "two");
}

TEST_CASE("Report - setting id does not alter document content", "[Report]") {
    auto doc = std::make_shared<QTextDocument>();
    doc->setPlainText("report body");
    doc->setModified(false);

    setReportId(*doc, "r-1");

    REQUIRE(doc->toPlainText() == "report body");
    REQUIRE(doc->isModified() == false);
}

TEST_CASE("Report - save appends id and html to array", "[Report]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    auto doc = std::make_shared<QTextDocument>();
    doc->setPlainText("report body");
    setReportId(*doc, "r-1");
    nlohmann::ordered_json reportArray = nlohmann::json::array();

    saveReport(doc, reportArray);

    REQUIRE(reportArray.size() == 1);
    REQUIRE(reportArray[0].at("id") == "r-1");
    REQUIRE(reportArray[0].at("html").get<std::string>().find("report body") != std::string::npos);
}

TEST_CASE("Report - save null document leaves array unchanged", "[Report]") {
    nlohmann::ordered_json reportArray = nlohmann::json::array();

    saveReport(nullptr, reportArray);

    REQUIRE(reportArray.empty());
}

TEST_CASE("Report - save then load round trips id and content", "[Report]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    auto doc = std::make_shared<QTextDocument>();
    doc->setHtml("<h1>Title</h1><p>line 1</p>");
    setReportId(*doc, "r-2");
    nlohmann::ordered_json reportArray = nlohmann::json::array();
    saveReport(doc, reportArray);

    const TextDocumentPtr loaded = loadReport(reportArray[0]);

    REQUIRE(loaded != nullptr);
    REQUIRE(getReportId(loaded).toStdString() == "r-2");
    REQUIRE(loaded->toPlainText() == doc->toPlainText());
}

TEST_CASE("Report - save then load round trips dataframe id", "[Report]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    auto doc = std::make_shared<QTextDocument>();
    doc->setPlainText("report body");
    setReportId(*doc, "r-4");
    setReportDataFrameId(*doc, "df-1");
    nlohmann::ordered_json reportArray = nlohmann::json::array();
    saveReport(doc, reportArray);

    REQUIRE(reportArray[0].at("dataFrameId") == "df-1");
    const TextDocumentPtr loaded = loadReport(reportArray[0]);
    REQUIRE(getReportDataFrameId(loaded) == "df-1");
}

TEST_CASE("Report - load without dataframe id leaves it empty", "[Report]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const nlohmann::ordered_json reportData = {{"id", "r-5"}, {"html", "<p>x</p>"}};

    const TextDocumentPtr loaded = loadReport(reportData);

    REQUIRE(getReportId(loaded).toStdString() == "r-5");
    REQUIRE(getReportDataFrameId(loaded).empty());
}

TEST_CASE("Report - multiple reports save and load independently", "[Report]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    auto doc1 = std::make_shared<QTextDocument>();
    auto doc2 = std::make_shared<QTextDocument>();
    doc1->setPlainText("first");
    doc2->setPlainText("second");
    setReportId(*doc1, "one");
    setReportId(*doc2, "two");
    nlohmann::ordered_json reportArray = nlohmann::json::array();
    saveReport(doc1, reportArray);
    saveReport(doc2, reportArray);

    REQUIRE(reportArray.size() == 2);
    const TextDocumentPtr loaded1 = loadReport(reportArray[0]);
    const TextDocumentPtr loaded2 = loadReport(reportArray[1]);
    REQUIRE(getReportId(loaded1).toStdString() == "one");
    REQUIRE(loaded1->toPlainText() == "first");
    REQUIRE(getReportId(loaded2).toStdString() == "two");
    REQUIRE(loaded2->toPlainText() == "second");
}

TEST_CASE("Report - load with missing id throws", "[Report]") {
    const nlohmann::ordered_json reportData = {{"html", "<p>x</p>"}};

    REQUIRE_THROWS_AS(loadReport(reportData), LoadException);
}

TEST_CASE("Report - load with empty id throws", "[Report]") {
    const nlohmann::ordered_json reportData = {{"id", ""}, {"html", "<p>x</p>"}};

    REQUIRE_THROWS_AS(loadReport(reportData), LoadException);
}

TEST_CASE("Report - load with missing html throws", "[Report]") {
    const nlohmann::ordered_json reportData = {{"id", "r-3"}};

    REQUIRE_THROWS_AS(loadReport(reportData), LoadException);
}

TEST_CASE("Report - load with wrong value type throws", "[Report]") {
    const nlohmann::ordered_json reportData = {{"id", 42}, {"html", "<p>x</p>"}};

    REQUIRE_THROWS_AS(loadReport(reportData), LoadException);
}
