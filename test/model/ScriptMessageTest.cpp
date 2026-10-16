#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "helper/ApplicationHelper.h"
#include "model/ScriptMessage.h"

using namespace dtp;

TEST_CASE("SaveScriptMessage holds the script and its type id", "[ScriptMessage]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    TextDocumentPtr script = std::make_shared<QTextDocument>("script body");

    SaveScriptMessage msg(script);

    REQUIRE(msg.id() == SaveScriptMessage::typeID);
    REQUIRE(msg.script() == script);
}

TEST_CASE("DeleteScriptMessage holds the script and its type id", "[ScriptMessage]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    TextDocumentPtr script = std::make_shared<QTextDocument>("script body");

    DeleteScriptMessage msg(script);

    REQUIRE(msg.id() == DeleteScriptMessage::typeID);
    REQUIRE(msg.script() == script);
}

TEST_CASE("Script messages reject a null script", "[ScriptMessage]") {
    REQUIRE_THROWS_AS(SaveScriptMessage(nullptr), std::invalid_argument);
    REQUIRE_THROWS_AS(DeleteScriptMessage(nullptr), std::invalid_argument);
}
