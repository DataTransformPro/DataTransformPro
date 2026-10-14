#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <fstream>
#include <iomanip>

#include "helper/ScopedFileCleanup.h"
#include "model/convert/BooleanColumnConverter.h"

using namespace dtp;

TEST_CASE("true", "[BooleanColumnConverter]") {
    BooleanColumnConverter converter("col1", 0);

    ConvertValue<bool> result = converter.transformCell("true");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == true);

    result = converter.transformCell("TRUE");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == true);

    result = converter.transformCell("True");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == true);

    result = converter.transformCell("TruE");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == true);
}

TEST_CASE("false", "[BooleanColumnConverter]") {
    BooleanColumnConverter converter("col1", 0);

    ConvertValue<bool> result = converter.transformCell("false");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == false);

    result = converter.transformCell("FALSE");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == false);

    result = converter.transformCell("False");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == false);

    result = converter.transformCell("FaLSe");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == false);
}

TEST_CASE("single-letter and word truthy tokens", "[BooleanColumnConverter]") {
    BooleanColumnConverter converter("col1", 0);

    ConvertValue<bool> result = converter.transformCell(std::string("t"));
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == true);

    result = converter.transformCell(std::string("T"));
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == true);

    result = converter.transformCell(std::string("yes"));
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == true);

    result = converter.transformCell(std::string("y"));
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == true);
}

TEST_CASE("single-letter and word falsy tokens", "[BooleanColumnConverter]") {
    BooleanColumnConverter converter("col1", 0);

    ConvertValue<bool> result = converter.transformCell(std::string("f"));
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == false);

    result = converter.transformCell(std::string("no"));
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == false);

    result = converter.transformCell(std::string("n"));
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == false);
}

TEST_CASE("transformCell from char* mirrors std::string overload", "[BooleanColumnConverter]") {
    BooleanColumnConverter converter("col1", 0);

    ConvertValue<bool> result = converter.transformCell("true");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == true);

    result = converter.transformCell("no");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == false);

    result = converter.transformCell("garbage");
    REQUIRE(result.isNA == true);
}

TEST_CASE("transformCell from char* returns NA for nullptr", "[BooleanColumnConverter]") {
    BooleanColumnConverter converter("col1", 0);

    const char* input = nullptr;
    ConvertValue<bool> result = converter.transformCell(input);
    REQUIRE(result.isNA == true);
}

TEST_CASE("BooleanColumnConverter - cellType", "[BooleanColumnConverter]") {
    BooleanColumnConverter converter("col1", 0);

    REQUIRE(converter.cellType() == booleanColumn);
}

TEST_CASE("number 1 is true", "[BooleanColumnConverter]") {
    BooleanColumnConverter converter("col1", 0);

    ConvertValue<bool> result = converter.transformCell("1");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == true);
}

TEST_CASE("number 0 is false", "[BooleanColumnConverter]") {
    BooleanColumnConverter converter("col1", 0);

    ConvertValue<bool> result = converter.transformCell("0");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == false);
}

TEST_CASE("NA tests", "[BooleanColumnConverter]") {
    BooleanColumnConverter converter("col1", 0);

    ConvertValue<bool> result = converter.transformCell("");
    REQUIRE(result.isNA == true);

    result = converter.transformCell("CORRECT");
    REQUIRE(result.isNA == true);

    result = converter.transformCell("serge");
    REQUIRE(result.isNA == true);

    result = converter.transformCell("0000");
    REQUIRE(result.isNA == true);

    result = converter.transformCell("11");
    REQUIRE(result.isNA == true);
}

TEST_CASE("save and restore - Bool Converter", "[BooleanColumnConverter]") {
    const std::filesystem::path FILE = std::filesystem::path(REPO_DIR) / "temp" / "boolConverter.json";
    const ScopedFileCleanup cleanup{FILE};
    nlohmann::ordered_json obj;

    BooleanColumnConverter converter1("col1", 0);
    converter1.save(obj);

    std::ofstream out(FILE);
    out << std::setw(4) << obj;
    out.close();

    // load
    std::ifstream f(FILE);
    nlohmann::json obj2 = nlohmann::json::parse(f);

    BooleanColumnConverterPtr converter2 = BooleanColumnConverter::loadInstance(obj2);

    REQUIRE(converter1.columnIndex() == converter2->columnIndex());
    REQUIRE(converter1.columnName() == converter2->columnName());
}
