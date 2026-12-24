#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "core/AppException.h"
#include "core/Id.h"
#include "model/dataframe/CsvWriter.h"
#include "model/dataframe/DataFrame.h"

#include "helper/PreferenceHelper.h"
#include "helper/ScopedFileCleanup.h"

using namespace dtp;

namespace {

using Fields = std::vector<std::string>;

std::filesystem::path newPath() {
    return std::filesystem::path(REPO_DIR) / "temp" / (generateId("csv") + ".csv");
}

std::string contents(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

// the text written for a row with only this field, without the line end
std::string written(const std::string& field) {
    const std::filesystem::path path = newPath();
    const ScopedFileCleanup cleanup(path);
    CsvWriter writer(path);
    writer.writeRow(Fields{field});
    writer.close();
    std::string text = contents(path);
    REQUIRE(text.ends_with('\n'));
    text.pop_back();
    return text;
}

}  // namespace

TEST_CASE("CsvWriter - writes rows of strings and views", "[CsvWriter]") {
    const std::filesystem::path path = newPath();
    const ScopedFileCleanup cleanup(path);
    CsvWriter writer(path);

    writer.writeRow(Fields{"name", "age"});
    writer.writeRow(std::vector<std::string_view>{"serge", ""});
    writer.writeRow(Fields{});  // ignored
    writer.close();

    REQUIRE("name,age\nserge,\n" == contents(path));
    REQUIRE(2 == writer.rowsWritten());
    REQUIRE(path == writer.path());
}

TEST_CASE("CsvWriter - quotes a field only if necessary", "[CsvWriter]") {
    REQUIRE("plain" == written("plain"));
    REQUIRE("\"a,b\"" == written("a,b"));
    REQUIRE("\"a\nb\"" == written("a\nb"));
    REQUIRE("\"say \"\"hi\"\"\"" == written("say \"hi\""));
    REQUIRE("\"\"\"\"" == written("\""));
}

TEST_CASE("CsvWriter - keeps a field which is already quoted", "[CsvWriter]") {
    REQUIRE("\"a,b\"" == written("\"a,b\""));
    REQUIRE("\"say \"\"hi\"\"\"" == written("\"say \"\"hi\"\"\""));
    REQUIRE("\"\"" == written("\"\""));
    // 2 quoted cells joined by a concat are not 1 quoted field
    REQUIRE("\"\"\"a\"\",\"\"b\"\"\"" == written("\"a\",\"b\""));
}

TEST_CASE("CsvWriter - adds to the end of an existing file", "[CsvWriter]") {
    const std::filesystem::path path = newPath();
    const ScopedFileCleanup cleanup(path);
    {
        CsvWriter writer(path);
        writer.writeRow(Fields{"name"});
    }  // the destructor closes the file

    CsvWriter writer(path);
    writer.writeRow(Fields{"serge"});
    writer.close();

    REQUIRE("name\nserge\n" == contents(path));
    REQUIRE(1 == writer.rowsWritten());
}

TEST_CASE("CsvWriter - throws if it cannot open or is closed", "[CsvWriter]") {
    REQUIRE_THROWS_AS(CsvWriter(newPath() / "missing" / "a.csv"), AppException);

    const std::filesystem::path path = newPath();
    const ScopedFileCleanup cleanup(path);
    CsvWriter writer(path);
    writer.close();
    REQUIRE_NOTHROW(writer.close());
    REQUIRE_THROWS_AS(writer.writeRow(Fields{"a"}), AppException);
}

TEST_CASE("CsvWriter - DataFrame reads the rows after a reload", "[CsvWriter]") {
    const std::filesystem::path path = newPath();
    const ScopedFileCleanup cleanup(path);
    CsvWriter header(path);
    header.writeRow(Fields{"name", "note"});
    header.close();
    DataFrame df(path, stripQuotesPref());
    const DataFrameMetadataPtr metadata = std::make_shared<DataFrameMetadata>(2);
    metadata->setDelimiter(",");
    df.setMetadata(metadata);
    df.load();
    REQUIRE(0 == df.rowCount());

    CsvWriter writer(path);
    writer.writeRow(Fields{"serge", "a,b"});
    writer.writeRow(Fields{"kathy", "line 1\nline 2"});
    writer.close();
    REQUIRE(0 == df.rowCount());
    df.load();

    REQUIRE(2 == df.rowCount());
    REQUIRE("serge" == df.at(0, 0));
    // no show quotes preference is set, so a raw cell keeps its quotes
    REQUIRE("\"a,b\"" == df.at(1, 0));
    REQUIRE("\"line 1\nline 2\"" == df.at(1, 1));
}

TEST_CASE("CsvWriter - not copyable or movable", "[CsvWriter]") {
    REQUIRE_FALSE(std::is_copy_constructible_v<CsvWriter>);
    REQUIRE_FALSE(std::is_copy_assignable_v<CsvWriter>);
    REQUIRE_FALSE(std::is_move_constructible_v<CsvWriter>);
    REQUIRE_FALSE(std::is_move_assignable_v<CsvWriter>);
}
