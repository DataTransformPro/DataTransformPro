#include <catch2/catch_test_macros.hpp>

#include "helper/ApplicationHelper.h"
#include "qt/RenameDialog.h"

using namespace dtp;

TEST_CASE("RenameDialog starts with the current name and cannot be accepted unchanged", "[RenameDialog]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    RenameDialog dialog("Rename", "orders");

    REQUIRE(dialog.windowTitle() == "Rename");
    REQUIRE(dialog.name() == "orders");
    REQUIRE_FALSE(dialog.canAccept());
}

TEST_CASE("RenameDialog accepts only a non-empty name different from the current one", "[RenameDialog]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    RenameDialog dialog("Rename", "orders");

    dialog.setName("orders summary");
    REQUIRE(dialog.canAccept());

    dialog.setName("   ");
    REQUIRE_FALSE(dialog.canAccept());

    dialog.setName("  orders  ");  // same once trimmed
    REQUIRE_FALSE(dialog.canAccept());
}

TEST_CASE("RenameDialog name is trimmed", "[RenameDialog]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    RenameDialog dialog("Rename", "");

    REQUIRE_FALSE(dialog.canAccept());
    dialog.setName("  orders.R ");
    REQUIRE(dialog.name() == "orders.R");
    REQUIRE(dialog.canAccept());
}
