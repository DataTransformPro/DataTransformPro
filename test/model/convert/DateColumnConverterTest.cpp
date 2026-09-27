#include <fstream>
#include <iomanip>
#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include "model/convert/DateColumnConverter.h"

using namespace dtp;

namespace {
void requireDate20250225_091232(const ConvertValue<QDateTime>& qdt) {
    REQUIRE(qdt.isNA == false);

    REQUIRE(2025 == qdt.data.date().year());
    REQUIRE(2 == qdt.data.date().month());
    REQUIRE(25 == qdt.data.date().day());

    REQUIRE(9 == qdt.data.time().hour());
    REQUIRE(12 == qdt.data.time().minute());
    REQUIRE(32 == qdt.data.time().second());
}
}  // namespace

TEST_CASE("date conversion", "[DateColumnConverter]") {
    DateColumnConverter converter("col1", 0, "yyyy-MM-dd HH:mm:ss");

    // const char* overload
    requireDate20250225_091232(converter.transformCell("2025-02-25 09:12:32"));
    // std::string overload
    requireDate20250225_091232(converter.transformCell(std::string("2025-02-25 09:12:32")));
}

TEST_CASE("date conversion - default format constructor", "[DateColumnConverter]") {
    DateColumnConverter converter("col1", 0);

    REQUIRE(converter.inputFormat().toStdString() == "yyyy-MM-dd HH:mm:ss");

    ConvertValue<QDateTime> qdt = converter.transformCell("2025-02-25 09:12:32");
    REQUIRE(qdt.isNA == false);
    REQUIRE(2025 == qdt.data.date().year());
}

TEST_CASE("setInputFormat changes how transformCell parses", "[DateColumnConverter]") {
    DateColumnConverter converter("col1", 0);
    converter.setInputFormat("dd/MM/yyyy");

    REQUIRE(converter.inputFormat().toStdString() == "dd/MM/yyyy");

    ConvertValue<QDateTime> qdt = converter.transformCell("25/02/2025");
    REQUIRE(qdt.isNA == false);
    REQUIRE(2025 == qdt.data.date().year());
    REQUIRE(2 == qdt.data.date().month());
    REQUIRE(25 == qdt.data.date().day());

    // old format no longer matches once changed
    qdt = converter.transformCell("2025-02-25 09:12:32");
    REQUIRE(qdt.isNA == true);
}

TEST_CASE("cellType returns dateColumn", "[DateColumnConverter]") {
    DateColumnConverter converter("col1", 0, "yyyy-MM-dd HH:mm:ss");
    REQUIRE(converter.cellType() == dateColumn);
}

TEST_CASE("date conversion failed", "[DateColumnConverter]") {
    DateColumnConverter converter("col1", 0, "yyyy-MM-dd HH:mm:ss");

    ConvertValue<QDateTime> qdt = converter.transformCell("2025-02-25 BAD_DATE");
    REQUIRE(qdt.isNA == true);
}

TEST_CASE("date conversion to another format", "[DateColumnConverter]") {
    DateColumnConverter converter("col1", 0, "yyyy-MM-dd HH:mm:ss");

    ConvertValue<QDateTime> qdt = converter.transformCell("2025-02-21 09:12:32");
    REQUIRE(qdt.isNA == false);
    REQUIRE("21--Feb--25" == qdt.data.toString("dd--MMM--yy").toStdString());
}

TEST_CASE("save and restore - Date Converter", "[DateColumnConverter]") {
    const std::filesystem::path FILE = std::filesystem::path(REPO_DIR) / "temp" / "dateConverter.json";
    nlohmann::ordered_json obj;

    // remove the file even if an assertion below fails
    struct ScopedRemove {
        std::filesystem::path path;

        ~ScopedRemove() {
            std::error_code ec;
            std::filesystem::remove(path, ec);
        }
    } cleanup{FILE};

    DateColumnConverter converter1("col1", 0, "yyyy-MM-dd HH:mm:ss");
    converter1.save(obj);

    std::ofstream out(FILE);
    out << std::setw(4) << obj;
    out.close();

    // load
    std::ifstream f(FILE);
    nlohmann::json obj2 = nlohmann::json::parse(f);

    DateColumnConverterPtr converter2 = DateColumnConverter::loadInstance(obj2);

    REQUIRE(converter1.columnIndex() == converter2->columnIndex());
    REQUIRE(converter1.columnName() == converter2->columnName());
    REQUIRE(converter1.inputFormat() == converter2->inputFormat());
}
