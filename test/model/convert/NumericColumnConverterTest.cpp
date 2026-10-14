#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>
#include <fstream>
#include "helper/ScopedFileCleanup.h"
#include "model/convert/IntegerColumnConverter.h"
#include "model/convert/RealColumnConverter.h"

using namespace dtp;

TEST_CASE("basic numeric", "[IntegerColumnConverter][RealColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);

    ConvertValue<std::int64_t> result = converter.transformCell("12");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 12);

    result = converter.transformCell(std::string("12"));
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 12);

    result = converter.transformCell("12345678");
    REQUIRE(result.isNA == false);
    REQUIRE(result.data == 12345678);

    RealColumnConverter realConverter("col1", 0);

    ConvertValue<double> realResult = realConverter.transformCell("12");
    REQUIRE(realResult.isNA == false);
    REQUIRE(realResult.data == 12);

    realResult = realConverter.transformCell(std::string("12"));
    REQUIRE(realResult.isNA == false);
    REQUIRE(realResult.data == 12);

    realResult = realConverter.transformCell("12345678");
    REQUIRE(realResult.isNA == false);
    REQUIRE(realResult.data == 12345678);
}

TEST_CASE("convert numeric", "[IntegerColumnConverter][RealColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);

    // "123.45" is not a valid integer - the trailing ".45" must not be silently truncated
    ConvertValue<std::int64_t> result = converter.transformCell("123.45");
    REQUIRE(result.isNA == true);

    RealColumnConverter realConverter("col1", 0);

    ConvertValue<double> realResult = realConverter.transformCell("123.45");
    REQUIRE(realResult.isNA == false);
    REQUIRE(realResult.data == 123.45);
}

TEST_CASE("convert numeric - trailing garbage is malformed, not truncated", "[IntegerColumnConverter][RealColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);

    ConvertValue<std::int64_t> intFromChars = converter.transformCell("123abc", 6);
    REQUIRE(intFromChars.isNA == true);

    ConvertValue<std::int64_t> intFromString = converter.transformCell(std::string("123abc"));
    REQUIRE(intFromString.isNA == true);

    RealColumnConverter realConverter("col1", 0);

    ConvertValue<double> realFromChars = realConverter.transformCell("123.4abc", 8);
    REQUIRE(realFromChars.isNA == true);

    ConvertValue<double> realFromString = realConverter.transformCell(std::string("123.4abc"));
    REQUIRE(realFromString.isNA == true);
}

TEST_CASE("convert numeric - leading whitespace is malformed, not skipped", "[IntegerColumnConverter][RealColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);

    ConvertValue<std::int64_t> intFromChars = converter.transformCell(" 123", 4);
    REQUIRE(intFromChars.isNA == true);

    ConvertValue<std::int64_t> intFromString = converter.transformCell(std::string(" 123"));
    REQUIRE(intFromString.isNA == true);

    RealColumnConverter realConverter("col1", 0);

    ConvertValue<double> realFromChars = realConverter.transformCell(" 123.4", 6);
    REQUIRE(realFromChars.isNA == true);

    ConvertValue<double> realFromString = realConverter.transformCell(std::string(" 123.4"));
    REQUIRE(realFromString.isNA == true);
}

TEST_CASE("NA Integer", "[IntegerColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);

    ConvertValue<std::int64_t> result = converter.transformCell("serge");
    REQUIRE(result.isNA == true);

    result = converter.transformCell(std::string(""));
    REQUIRE(result.isNA == true);
}

TEST_CASE("convert numeric - char* overload rejects empty input", "[IntegerColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);

    ConvertValue<std::int64_t> result = converter.transformCell("123", 0);
    REQUIRE(result.isNA == true);
}

TEST_CASE("convert numeric - negative integers are valid in both overloads", "[IntegerColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);

    ConvertValue<std::int64_t> intFromChars = converter.transformCell("-123", 4);
    REQUIRE(intFromChars.isNA == false);
    REQUIRE(intFromChars.data == -123);

    ConvertValue<std::int64_t> intFromString = converter.transformCell(std::string("-123"));
    REQUIRE(intFromString.isNA == false);
    REQUIRE(intFromString.data == -123);
}

// std::from_chars only accepts a leading '-', not '+'; std::stol accepts both. The string
// overload explicitly rejects a leading '+' to keep both overloads consistent.
TEST_CASE("convert numeric - leading plus sign is malformed in both overloads", "[IntegerColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);

    ConvertValue<std::int64_t> intFromChars = converter.transformCell("+123", 4);
    REQUIRE(intFromChars.isNA == true);

    ConvertValue<std::int64_t> intFromString = converter.transformCell(std::string("+123"));
    REQUIRE(intFromString.isNA == true);
}

TEST_CASE("convert numeric - sign with no digits is malformed", "[IntegerColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);

    ConvertValue<std::int64_t> intFromChars = converter.transformCell("-", 1);
    REQUIRE(intFromChars.isNA == true);

    ConvertValue<std::int64_t> intFromString = converter.transformCell(std::string("-"));
    REQUIRE(intFromString.isNA == true);
}

TEST_CASE("convert numeric - trailing whitespace is malformed, not truncated", "[IntegerColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);

    ConvertValue<std::int64_t> intFromChars = converter.transformCell("123 ", 4);
    REQUIRE(intFromChars.isNA == true);

    ConvertValue<std::int64_t> intFromString = converter.transformCell(std::string("123 "));
    REQUIRE(intFromString.isNA == true);
}

TEST_CASE("convert numeric - out of range values are NA in both overloads", "[IntegerColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);

    ConvertValue<std::int64_t> intFromChars = converter.transformCell("99999999999999999999", 21);
    REQUIRE(intFromChars.isNA == true);

    ConvertValue<std::int64_t> intFromString = converter.transformCell(std::string("99999999999999999999"));
    REQUIRE(intFromString.isNA == true);
}

TEST_CASE("Integer - cellType reflects last transform", "[IntegerColumnConverter]") {
    IntegerColumnConverter converter("col1", 0);
    REQUIRE(converter.cellType() == NAColumn);

    converter.transformCell(std::string("123"));
    REQUIRE(converter.cellType() == integerColumn);

    converter.transformCell(std::string("not a number"));
    REQUIRE(converter.cellType() == NAColumn);
}

TEST_CASE("save and restore - Int Converter", "[IntegerColumnConverter]") {
    const std::filesystem::path FILE = std::filesystem::path(REPO_DIR) / "temp" / "intConverter.json";
    const ScopedFileCleanup cleanup{FILE};
    nlohmann::ordered_json obj;

    IntegerColumnConverter converter1("col1", 0);
    converter1.save(obj);

    std::ofstream out(FILE);
    out << std::setw(4) << obj;
    out.close();

    // load
    std::ifstream f(FILE);
    nlohmann::json obj2 = nlohmann::json::parse(f);

    IntegerColumnConverterPtr converter2 = IntegerColumnConverter::loadInstance(obj2);

    REQUIRE(converter1.columnIndex() == converter2->columnIndex());
    REQUIRE(converter1.columnName() == converter2->columnName());
}

TEST_CASE("NA Real", "[RealColumnConverter]") {
    RealColumnConverter realConverter("col1", 0);

    ConvertValue<double> realResult = realConverter.transformCell("serge");
    REQUIRE(realResult.isNA == true);

    realResult = realConverter.transformCell(std::string(""));
    REQUIRE(realResult.isNA == true);
}

TEST_CASE("Real - cellType reflects last transform", "[RealColumnConverter]") {
    RealColumnConverter converter("col1", 0);
    REQUIRE(converter.cellType() == NAColumn);

    converter.transformCell(std::string("123.45"));
    REQUIRE(converter.cellType() == realColumn);

    converter.transformCell(std::string("not a number"));
    REQUIRE(converter.cellType() == NAColumn);
}

TEST_CASE("Real - out of range values are NA", "[RealColumnConverter]") {
    RealColumnConverter converter("col1", 0);

    ConvertValue<double> result = converter.transformCell(std::string("1e400"));
    REQUIRE(result.isNA == true);
}

TEST_CASE("save and restore - Real Converter", "[RealColumnConverter]") {
    const std::filesystem::path FILE = std::filesystem::path(REPO_DIR) / "temp" / "realConverter.json";
    const ScopedFileCleanup cleanup{FILE};
    nlohmann::ordered_json obj;

    RealColumnConverter converter1("col1", 0);
    converter1.save(obj);

    std::ofstream out(FILE);
    out << std::setw(4) << obj;
    out.close();

    // load
    std::ifstream f(FILE);
    nlohmann::json obj2 = nlohmann::json::parse(f);

    RealColumnConverterPtr converter2 = RealColumnConverter::loadInstance(obj2);

    REQUIRE(converter1.columnIndex() == converter2->columnIndex());
    REQUIRE(converter1.columnName() == converter2->columnName());
}

TEST_CASE("Real - leading plus sign is valid in both overloads, a second sign is not", "[RealColumnConverter]") {
    RealColumnConverter converter("col1", 0);

    for (const std::string s : {"+1.5", "+0.25", "+3"}) {
        const double expected = std::stod(s);
        REQUIRE(converter.transformCell(s).data == expected);
        REQUIRE_FALSE(converter.transformCell(s).isNA);
        REQUIRE(converter.transformCell(s.c_str(), s.size()).data == expected);
        REQUIRE_FALSE(converter.transformCell(s.c_str(), s.size()).isNA);
    }

    for (const std::string s : {"+", "+-1.5", "++1.5", "+ 1.5", "+abc"}) {
        REQUIRE(converter.transformCell(s).isNA);
        REQUIRE(converter.transformCell(s.c_str(), s.size()).isNA);
    }
}
