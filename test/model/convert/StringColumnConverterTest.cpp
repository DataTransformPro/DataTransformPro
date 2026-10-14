#include <fstream>
#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>

#include "helper/ScopedFileCleanup.h"
#include "model/convert/StringColumnConverter.h"

using namespace dtp;

TEST_CASE("StringColumnConverter - transformCell from char* and length", "[StringColumnConverter]") {
    StringColumnConverter converter("col1", 0);

    ConvertValue<std::string> result = converter.transformCell("hello", 5);

    REQUIRE(result.isNA == false);
    REQUIRE(result.data == "hello");
}

TEST_CASE("StringColumnConverter - transformCell from char* honours the given length", "[StringColumnConverter]") {
    StringColumnConverter converter("col1", 0);

    ConvertValue<std::string> result = converter.transformCell("hello world", 5);

    REQUIRE(result.isNA == false);
    REQUIRE(result.data == "hello");
}

TEST_CASE("StringColumnConverter - transformCell from std::string", "[StringColumnConverter]") {
    StringColumnConverter converter("col1", 0);

    ConvertValue<std::string> result = converter.transformCell(std::string("serge"));

    REQUIRE(result.isNA == false);
    REQUIRE(result.data == "serge");
}

TEST_CASE("StringColumnConverter - cellType", "[StringColumnConverter]") {
    StringColumnConverter converter("col1", 0);

    REQUIRE(converter.cellType() == characterColumn);
}

TEST_CASE("save and restore - String Converter", "[StringColumnConverter]") {
    const std::filesystem::path FILE = std::filesystem::path(REPO_DIR) / "temp" / "stringConverter.json";
    const ScopedFileCleanup cleanup{FILE};
    nlohmann::ordered_json obj;

    StringColumnConverter converter1("col1", 3);
    converter1.save(obj);

    std::ofstream out(FILE);
    out << std::setw(4) << obj;
    out.close();

    std::ifstream f(FILE);
    nlohmann::json obj2 = nlohmann::json::parse(f);

    StringColumnConverterPtr converter2 = StringColumnConverter::loadInstance(obj2);

    REQUIRE(converter1.columnIndex() == converter2->columnIndex());
    REQUIRE(converter1.columnName() == converter2->columnName());
}
