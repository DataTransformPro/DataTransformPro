#include <catch2/catch_test_macros.hpp>

#include <nlohmann/json.hpp>

#include "helper/ApplicationHelper.h"
#include "model/LoadException.h"
#include "model/Script.h"

using namespace dtp;

TEST_CASE("Script - document without dataframe id returns empty id", "[Script]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    auto doc = std::make_shared<QTextDocument>("script body");

    REQUIRE(scriptDataFrameId(doc).empty());

    setScriptDataFrameId(*doc, "df-1");
    REQUIRE(scriptDataFrameId(doc) == "df-1");
}

TEST_CASE("Script - save appends dataframe id and plain text to array", "[Script]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    auto doc = std::make_shared<QTextDocument>();
    doc->setPlainText("line one\nline two");
    setScriptDataFrameId(*doc, "df-1");
    nlohmann::ordered_json scriptArray = nlohmann::json::array();

    saveScript(doc, scriptArray);

    REQUIRE(scriptArray.size() == 1);
    REQUIRE(scriptArray[0].at("dataFrameId") == "df-1");
    REQUIRE(scriptArray[0].at("text") == "line one\nline two");  // plain text, not html
}

TEST_CASE("Script - save null document leaves array unchanged", "[Script]") {
    nlohmann::ordered_json scriptArray = nlohmann::json::array();

    saveScript(nullptr, scriptArray);

    REQUIRE(scriptArray.empty());
}

TEST_CASE("Script - save then load round trips text and dataframe id", "[Script]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    auto doc = std::make_shared<QTextDocument>();
    doc->setPlainText("select <a> & \"b\"\n\tindented");
    setScriptDataFrameId(*doc, "df-2");
    nlohmann::ordered_json scriptArray = nlohmann::json::array();
    saveScript(doc, scriptArray);

    const TextDocumentPtr loaded = loadScript(scriptArray[0]);

    REQUIRE(loaded != nullptr);
    REQUIRE(loaded != doc);
    REQUIRE(loaded->toPlainText() == doc->toPlainText());
    REQUIRE(scriptDataFrameId(loaded) == "df-2");
}

TEST_CASE("Script - save then load round trips language and title", "[Script]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    auto doc = std::make_shared<QTextDocument>("import pandas as pd");
    setScriptLanguage(*doc, api::ScriptLanguage::Python);
    doc->setMetaInformation(QTextDocument::DocumentTitle, "orders.py");
    nlohmann::ordered_json scriptArray = nlohmann::json::array();
    saveScript(doc, scriptArray);

    const TextDocumentPtr loaded = loadScript(scriptArray[0]);

    REQUIRE(scriptLanguage(loaded) == api::ScriptLanguage::Python);
    REQUIRE(loaded->metaInformation(QTextDocument::DocumentTitle) == "orders.py");
}

TEST_CASE("Script - load without language or title defaults to None and no title", "[Script]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const nlohmann::ordered_json scriptData = {{"text", "script body"}};

    const TextDocumentPtr loaded = loadScript(scriptData);

    REQUIRE(scriptLanguage(loaded) == api::ScriptLanguage::None);
    REQUIRE(loaded->metaInformation(QTextDocument::DocumentTitle).isEmpty());
}

TEST_CASE("Script - load without dataframe id leaves it empty", "[Script]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const nlohmann::ordered_json scriptData = {{"text", "script body"}};

    const TextDocumentPtr loaded = loadScript(scriptData);

    REQUIRE(loaded->toPlainText() == "script body");
    REQUIRE(scriptDataFrameId(loaded).empty());
}

TEST_CASE("Script - load with missing text throws", "[Script]") {
    const nlohmann::ordered_json scriptData = {{"dataFrameId", "df-3"}};

    REQUIRE_THROWS_AS(loadScript(scriptData), LoadException);
}

TEST_CASE("Script - load with wrong value type throws", "[Script]") {
    const nlohmann::ordered_json scriptData = {{"text", 42}};

    REQUIRE_THROWS_AS(loadScript(scriptData), LoadException);
}
