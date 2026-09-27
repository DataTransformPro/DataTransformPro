#include <catch2/catch_test_macros.hpp>

#include "model/ThemeUpdatedMessage.h"

using namespace dtp;

TEST_CASE("ThemeUpdatedMessage - stores theme", "[ThemeUpdatedMessage]") {
    ThemePtr theme = std::make_shared<Theme>();
    theme->setName("Dark");

    ThemeUpdatedMessage msg(theme);

    REQUIRE(msg.theme() == theme);
    REQUIRE(msg.theme()->name() == "Dark");
}

TEST_CASE("ThemeUpdatedMessage - sets message type id", "[ThemeUpdatedMessage]") {
    ThemePtr theme = std::make_shared<Theme>();

    ThemeUpdatedMessage msg(theme);

    REQUIRE(msg.id() == ThemeUpdatedMessage::typeID);
}
