#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <fstream>
#include <iomanip>

#include "helper/ScopedFileCleanup.h"
#include "model/convert/NAColumnConverter.h"

using namespace dtp;

TEST_CASE("NAColumnConverter - cellType is always NAColumn", "[NAColumnConverter]") {
    NAColumnConverter converter("col1", 0);

    // the converter never sets its internal ConvertValue, so it stays at the default-constructed
    // NA state - this converter exists to mark a column as always-NA, not to convert cell text
    REQUIRE(converter.cellType() == NAColumn);
}

TEST_CASE("NAColumnConverter - stores column name and index", "[NAColumnConverter]") {
    NAColumnConverter converter("myColumn", 3);

    REQUIRE(converter.columnName() == "myColumn");
    REQUIRE(converter.columnIndex() == 3);
}

TEST_CASE("save and restore - NA Converter", "[NAColumnConverter]") {
    const std::filesystem::path FILE = std::filesystem::path(REPO_DIR) / "temp" / "naConverter.json";
    const ScopedFileCleanup cleanup{FILE};
    nlohmann::ordered_json obj;

    NAColumnConverter converter1("col1", 2);
    converter1.save(obj);

    std::ofstream out(FILE);
    out << std::setw(4) << obj;
    out.close();

    // load
    std::ifstream f(FILE);
    nlohmann::json obj2 = nlohmann::json::parse(f);

    NAColumnConverterPtr converter2 = NAColumnConverter::loadInstance(obj2);

    REQUIRE(converter1.columnIndex() == converter2->columnIndex());
    REQUIRE(converter1.columnName() == converter2->columnName());
    REQUIRE(converter2->cellType() == NAColumn);
}

TEST_CASE("save writes the NA converter type tag", "[NAColumnConverter]") {
    nlohmann::ordered_json obj;
    NAColumnConverter converter("col1", 0);

    converter.save(obj);

    REQUIRE(obj.at(CONVERTER_TYPE).get<std::string>() == NAColumnConverter::CONVERTER_NA);
}

TEST_CASE("loadInstance via the ColumnConverter factory", "[NAColumnConverter]") {
    nlohmann::ordered_json obj;
    NAColumnConverter converter1("col1", 5);
    converter1.save(obj);

    const ColumnConverterPtr loaded = ColumnConverter::load(obj);

    REQUIRE(loaded != nullptr);
    REQUIRE(loaded->columnName() == "col1");
    REQUIRE(loaded->columnIndex() == 5);
    REQUIRE(loaded->cellType() == NAColumn);
}
