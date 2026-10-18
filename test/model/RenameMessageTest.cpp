#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "helper/ApplicationHelper.h"
#include "model/RenameMessage.h"

using namespace dtp;

TEST_CASE("RenameMessage holds the document, old and new names and its type id", "[RenameMessage]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    TextDocumentPtr doc = std::make_shared<QTextDocument>("body");

    RenameMessage msg(doc, "old.R", "new.R");

    REQUIRE(msg.id() == RenameMessage::typeID);
    REQUIRE(msg.document() == doc);
    REQUIRE(msg.oldName() == "old.R");
    REQUIRE(msg.newName() == "new.R");
}

TEST_CASE("RenameMessage rejects a null document", "[RenameMessage]") {
    REQUIRE_THROWS_AS(RenameMessage(nullptr, "old", "new"), std::invalid_argument);
}
