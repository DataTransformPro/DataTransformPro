#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>

#include "model/UserPreference.h"

using namespace dtp;

TEST_CASE("UserPreference - default constructor", "[UserPreference]") {
    UserPreference pref;

    REQUIRE("name" == pref.name());
    REQUIRE("description" == pref.description());
    REQUIRE(pref.value().empty());
    REQUIRE(UserPreferenceType::String == pref.type());
    REQUIRE(1 == pref.version());
    REQUIRE(pref.category().empty());
    REQUIRE(pref.subcategory().empty());
    REQUIRE(pref.domains().empty());
    REQUIRE(pref.customValues().empty());
}

TEST_CASE("UserPreference - name/category/description/type constructor", "[UserPreference]") {
    UserPreference pref("Show Grid", "Display", "Show grid lines", UserPreferenceType::Boolean, 3);

    REQUIRE("Show Grid" == pref.name());
    REQUIRE("Display" == pref.category());
    REQUIRE("Show grid lines" == pref.description());
    REQUIRE(UserPreferenceType::Boolean == pref.type());
    REQUIRE(3 == pref.version());
    REQUIRE(pref.value().empty());
    REQUIRE(pref.domains().empty());
}

TEST_CASE("UserPreference - full constructor with value and domains", "[UserPreference]") {
    std::vector<std::string> domains = {"date", "format"};
    UserPreference pref("Date Format", "Formatting", "Date Look", "dd-MM-yyyy", domains, UserPreferenceType::String, 2);

    REQUIRE("Date Format" == pref.name());
    REQUIRE("Formatting" == pref.category());
    REQUIRE("Date Look" == pref.description());
    REQUIRE("dd-MM-yyyy" == pref.value());
    REQUIRE(UserPreferenceType::String == pref.type());
    REQUIRE(2 == pref.version());
    REQUIRE(2 == pref.domains().size());
    REQUIRE(pref.domains().count("date") == 1);
    REQUIRE(pref.domains().count("format") == 1);
}

TEST_CASE("UserPreference - copy constructor", "[UserPreference]") {
    UserPreference original("Name", "Cat", "Desc", "val", {"d1"}, UserPreferenceType::Integer, 5);
    original.setSubcategory("Sub");
    original.setCustomValue("custom1");

    UserPreference copy(original);

    REQUIRE(copy == original);
    REQUIRE("Sub" == copy.subcategory());
    REQUIRE(copy.customValues().count("custom1") == 1);
}

TEST_CASE("UserPreference - move constructor", "[UserPreference]") {
    UserPreference original("Name", "Cat", "Desc", "val", {"d1"}, UserPreferenceType::Integer, 5);
    original.setSubcategory("Sub");

    UserPreference reference(original);
    UserPreference moved(std::move(original));

    REQUIRE(moved == reference);
}

TEST_CASE("UserPreference - copy assignment", "[UserPreference]") {
    UserPreference source("Name", "Cat", "Desc", "val", {"d1"}, UserPreferenceType::Real, 4);
    UserPreference target;

    target = source;

    REQUIRE(target == source);

    // self-assignment is safe
    target = target;
    REQUIRE(target == source);
}

TEST_CASE("UserPreference - move assignment", "[UserPreference]") {
    UserPreference source("Name", "Cat", "Desc", "val", {"d1"}, UserPreferenceType::Real, 4);
    UserPreference reference(source);
    UserPreference target;

    target = std::move(source);

    REQUIRE(target == reference);
}

TEST_CASE("UserPreference - setSubcategory and subcategory", "[UserPreference]") {
    UserPreference pref;
    pref.setSubcategory("Advanced");

    REQUIRE("Advanced" == pref.subcategory());
}

TEST_CASE("UserPreference - setCustomValues and customValues", "[UserPreference]") {
    UserPreference pref;
    std::set<std::string> values = {"a", "b", "c"};

    pref.setCustomValues(values);

    REQUIRE(values == pref.customValues());
}

TEST_CASE("UserPreference - setCustomValue appends", "[UserPreference]") {
    UserPreference pref;

    pref.setCustomValue("first");
    pref.setCustomValue("second");

    REQUIRE(2 == pref.customValues().size());
    REQUIRE(pref.customValues().count("first") == 1);
    REQUIRE(pref.customValues().count("second") == 1);
}

TEST_CASE("UserPreference - value with default when empty", "[UserPreference]") {
    UserPreference pref;

    REQUIRE("fallback" == pref.value("fallback"));

    pref.setValue("actual");
    REQUIRE("actual" == pref.value("fallback"));
}

TEST_CASE("UserPreference - setType and type", "[UserPreference]") {
    UserPreference pref;

    pref.setType(UserPreferenceType::Colour);

    REQUIRE(UserPreferenceType::Colour == pref.type());
}

TEST_CASE("UserPreference - setDomains and domains", "[UserPreference]") {
    UserPreference pref;
    std::set<std::string> domains = {"x", "y"};

    pref.setDomains(domains);

    REQUIRE(domains == pref.domains());
}

TEST_CASE("UserPreference - addDomain", "[UserPreference]") {
    UserPreference pref;

    pref.addDomain("one");
    pref.addDomain("two");

    REQUIRE(2 == pref.domains().size());
    REQUIRE(pref.domains().count("one") == 1);
    REQUIRE(pref.domains().count("two") == 1);
}

TEST_CASE("UserPreference - setValue string overloads", "[UserPreference]") {
    UserPreference pref;

    pref.setValue(std::string("stringValue"));
    REQUIRE("stringValue" == pref.value());

    pref.setValue("charValue");
    REQUIRE("charValue" == pref.value());
}

TEST_CASE("UserPreference - setValue bool and valueAsBoolean", "[UserPreference]") {
    UserPreference pref;

    pref.setValue(true);
    REQUIRE("true" == pref.value());
    REQUIRE(pref.valueAsBoolean());

    pref.setValue(false);
    REQUIRE("false" == pref.value());
    REQUIRE_FALSE(pref.valueAsBoolean());
}

TEST_CASE("UserPreference - setValue int and valueAsInt", "[UserPreference]") {
    UserPreference pref;

    pref.setValue(42);

    REQUIRE(42 == pref.valueAsInt());
}

TEST_CASE("UserPreference - valueAsInt returns 0 on invalid value", "[UserPreference]") {
    UserPreference pref;
    pref.setValue("not a number");

    REQUIRE(0 == pref.valueAsInt());
}

TEST_CASE("UserPreference - setValue double and valueAsDouble", "[UserPreference]") {
    UserPreference pref;

    pref.setValue(3.5);

    REQUIRE(3.5 == pref.valueAsDouble());
}

TEST_CASE("UserPreference - valueAsDouble returns 0 on invalid value", "[UserPreference]") {
    UserPreference pref;
    pref.setValue("not a number");

    REQUIRE(0.0 == pref.valueAsDouble());
}

TEST_CASE("UserPreference - operator== detects differences", "[UserPreference]") {
    UserPreference a("Name", "Cat", "Desc", "val", {"d1"}, UserPreferenceType::String, 1);
    UserPreference b("Name", "Cat", "Desc", "val", {"d1"}, UserPreferenceType::String, 1);

    REQUIRE(a == b);

    b.setValue("different");
    REQUIRE_FALSE(a == b);
}

TEST_CASE("UserPreference - save and load", "[UserPreference]") {
    std::vector<std::string> domains = {"date", "format"};
    UserPreference dateFormat("Date Format", "Formatting", "Date Look", "dd-MM-yyyy", domains, UserPreferenceType::String);
    dateFormat.setSubcategory("Sub");
    dateFormat.setCustomValue("custom1");

    nlohmann::ordered_json obj;
    dateFormat.save(obj);

    UserPreference dateFormat2;
    dateFormat2.load(obj);

    REQUIRE(dateFormat == dateFormat2);
}

TEST_CASE("UserPreference - save and load round-trips every preference type", "[UserPreference]") {
    const std::vector<UserPreferenceType> types = {
        UserPreferenceType::String, UserPreferenceType::Boolean, UserPreferenceType::Integer,      UserPreferenceType::Real,
        UserPreferenceType::Factor, UserPreferenceType::Colour,  UserPreferenceType::FactorCustom,
    };

    for (const auto type : types) {
        UserPreference pref("Name", "Cat", "Desc", "val", {"d1"}, type);

        nlohmann::ordered_json obj;
        pref.save(obj);

        UserPreference loaded;
        loaded.load(obj);

        REQUIRE(type == loaded.type());
    }
}

TEST_CASE("UserPreference - load tolerates missing optional keys", "[UserPreference]") {
    const nlohmann::ordered_json obj = {{"name", "theme"}, {"category", "display"}, {"type", "string"}, {"value", "2"}};

    UserPreference pref;
    pref.load(obj);

    REQUIRE(pref.name() == "theme");
    REQUIRE(pref.value() == "2");
    REQUIRE(pref.subcategory().empty());
    REQUIRE(pref.domains().empty());
    REQUIRE(pref.customValues().empty());
    // const json - load must not insert null entries for the missing keys
    REQUIRE(obj.size() == 4);
}

TEST_CASE("UserPreference - load throws on missing required key", "[UserPreference]") {
    const nlohmann::ordered_json obj = {{"name", "theme"}, {"category", "display"}, {"type", "string"}};

    UserPreference pref;
    REQUIRE_THROWS(pref.load(obj));
}
