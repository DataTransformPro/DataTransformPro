#include <catch2/catch_test_macros.hpp>
#include <QtTest/qtestcase.h>

#include "model/PreferenceUpdatedMessage.h"

using namespace dtp;

TEST_CASE("PreferenceUpdatedMessage - stores updated preferences", "[PreferenceUpdatedMessage]") {
    std::vector<std::string> domains = {"date", "format"};
    UserPreferencePtr pref = std::make_shared<UserPreference>("Date Format", "Formatting", "Date Look", "dd-MM-yyyy", domains, UserPreferenceType::String);

    std::vector<UserPreferencePtr> updated = {pref};
    PreferenceUpdatedMessage msg(updated);

    REQUIRE(msg.updatedPreferences().size() == 1);
    REQUIRE(msg.updatedPreferences()[0] == pref);
}

TEST_CASE("PreferenceUpdatedMessage - sets message type id", "[PreferenceUpdatedMessage]") {
    PreferenceUpdatedMessage msg({});

    REQUIRE(msg.id() == PreferenceUpdatedMessage::typeID);
}
