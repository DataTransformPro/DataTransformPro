#include <fstream>
#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>

#include "model/convert/CategoryColumnConverter.h"

using namespace dtp;

// run thrugh a few values and make sure converters resident category works
TEST_CASE("basic category", "[CategoryColumnConverter]") {
    CategoryColumnConverter converter("col1", 0);

    ConvertValue<size32> result = converter.transformCell("dog");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 1);

    result = converter.transformCell("cat");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 2);

    result = converter.transformCell("dog");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 1);

    result = converter.transformCell("eel");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 3);
}

// run thrugh a few values and make sure converters resident category works
TEST_CASE("basic category - duplicates", "[CategoryColumnConverter]") {
    CategoryColumnConverter converter("col1", 0);

    ConvertValue<size32> result = converter.transformCell("bill");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 1);

    result = converter.transformCell("ted");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 2);

    result = converter.transformCell("ted");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 2);
}

// run thrugh a few values and make sure converters resident category works
TEST_CASE("basic category - empty values", "[CategoryColumnConverter]") {
    CategoryColumnConverter converter("col1", 0);

    ConvertValue<size32> result = converter.transformCell("bill");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 1);

    result = converter.transformCell("");
    REQUIRE(result.isNA == true);
    REQUIRE(result.data == Category::EMPTY_INDEX);
}

TEST_CASE("CategoryColumnConverter - transformCell from char* and length", "[CategoryColumnConverter]") {
    CategoryColumnConverter converter("col1", 0);

    ConvertValue<size32> result = converter.transformCell("dog", 3);
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 1);

    result = converter.transformCell("dog", 3);
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 1);

    result = converter.transformCell("cat", 3);
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 2);
}

TEST_CASE("CategoryColumnConverter - transformCell from char* throws on empty input", "[CategoryColumnConverter]") {
    CategoryColumnConverter converter("col1", 0);

    const ConvertValue<size32> result = converter.transformCell("");
    REQUIRE(result.isNA == true);
    REQUIRE(result.data == 0);
}

TEST_CASE(
    "CategoryColumnConverter - transformCell from char* - buffer", "[CategoryColumnConverter]") {
    CategoryColumnConverter converter("col1", 0);
    constexpr std::string buffer = "catdog";

    //just read 3 chars to get "cat"
    ConvertValue<size32> result = converter.transformCell(buffer.c_str(), 3);
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 1);

    CategoryPtr category = converter.category();
    REQUIRE(category->size() == 1);
    REQUIRE(category->getIndex("cat") == 1);
    REQUIRE(category->getIndex("catdog") == Category::EMPTY_INDEX);
}

TEST_CASE("CategoryColumnConverter - cellType", "[CategoryColumnConverter]") {
    CategoryColumnConverter converter("col1", 0);

    REQUIRE(converter.cellType() == categoryColumn);
}

TEST_CASE("CategoryColumnConverter - category exposes labels added so far", "[CategoryColumnConverter]") {
    CategoryColumnConverter converter("col1", 0);

    converter.transformCell("dog");
    converter.transformCell("cat");

    CategoryPtr category = converter.category();
    REQUIRE(category->size() == 2);
    REQUIRE(category->getIndex("dog") == 1);
    REQUIRE(category->getIndex("cat") == 2);
}

TEST_CASE("save and restore - Category Converter", "[CategoryColumnConverter]") {
    const std::filesystem::path FILE = std::filesystem::path(REPO_DIR) / "temp" / "categoryConverter.json";
    nlohmann::ordered_json obj;

    CategoryColumnConverter converter1("col1", 3);
    converter1.transformCell("dog");
    converter1.save(obj);

    std::ofstream out(FILE);
    out << std::setw(4) << obj;
    out.close();

    std::ifstream f(FILE);
    nlohmann::json obj2 = nlohmann::json::parse(f);

    CategoryColumnConverterPtr converter2 = CategoryColumnConverter::loadInstance(obj2);

    REQUIRE(converter1.columnIndex() == converter2->columnIndex());
    REQUIRE(converter1.columnName() == converter2->columnName());
    // category contents are intentionally not persisted
    REQUIRE(converter2->category()->size() == 0);

    std::filesystem::remove(FILE);
}
