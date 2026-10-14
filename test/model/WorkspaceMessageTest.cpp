#include <catch2/catch_test_macros.hpp>
#include <QtTest/qtestcase.h>

#include "model/WorkspaceMessage.h"

using namespace dtp;

TEST_CASE("WorkspaceMessage - stores workspace", "[WorkspaceMessage]") {
    std::shared_ptr<Workspace> ws = std::make_shared<Workspace>("id1", "name1");

    WorkspaceCreatedMessage msg(ws);

    REQUIRE(msg.workspace() == ws);
}

TEST_CASE("RenamedWorkspaceMessage - stores old and new names", "[WorkspaceMessage]") {
    std::shared_ptr<Workspace> ws = std::make_shared<Workspace>("id1", "name1");

    RenamedWorkspaceMessage msg(ws, "oldName", "newName");

    REQUIRE(msg.oldName() == "oldName");
    REQUIRE(msg.newName() == "newName");
    REQUIRE(msg.workspace() == ws);
}

TEST_CASE("RenamedWorkspaceMessage - sets message type id", "[WorkspaceMessage]") {
    std::shared_ptr<Workspace> ws = std::make_shared<Workspace>("id1", "name1");

    RenamedWorkspaceMessage msg(ws, "old", "new");

    REQUIRE(msg.id() == RenamedWorkspaceMessage::typeID);
}

TEST_CASE("WorkspaceDeletedMessage - stores workspace and type id", "[WorkspaceMessage]") {
    std::shared_ptr<Workspace> ws = std::make_shared<Workspace>("id1", "name1");

    WorkspaceDeletedMessage msg(ws);

    REQUIRE(msg.workspace() == ws);
    REQUIRE(msg.id() == WorkspaceDeletedMessage::typeID);
}

TEST_CASE("WorkspaceCreatedMessage - stores workspace and type id", "[WorkspaceMessage]") {
    std::shared_ptr<Workspace> ws = std::make_shared<Workspace>("id1", "name1");

    WorkspaceCreatedMessage msg(ws);

    REQUIRE(msg.workspace() == ws);
    REQUIRE(msg.id() == WorkspaceCreatedMessage::typeID);
}
