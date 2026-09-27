#include <catch2/catch_test_macros.hpp>

#include <filesystem>

#include "qt/model/MemoryMapModel.h"
#include "catch2/matchers/catch_matchers.hpp"
#include "helper/PreferenceHelper.h"

using namespace dtp;

static QString testDataPath(const char* name) {
    return QString::fromStdString((std::filesystem::path(REPO_DIR) / "data" / name).string());
}

TEST_CASE("small CSV - ignore it has header", "[IndexedCsvModel]") {
    auto prefs = standardPreferences();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");
    MemoryMapPtr map = std::make_shared<MemoryMap>(prefs, meta);

    MemoryMapModel model(map);
    model.loadFile(testDataPath("small.csv"), false);

    size64 columns = model.columnCount();
    size64 rows = model.rowCount();
    REQUIRE(columns == expectedColumns);
    REQUIRE(rows == 4);
}

TEST_CASE("small CSV - process header", "[IndexedCsvModel]") {
    auto prefs = standardPreferences();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");
    MemoryMapPtr map = std::make_shared<MemoryMap>(prefs, meta);

    MemoryMapModel model(map);
    model.loadFile(testDataPath("small.csv"));

    size64 columns = model.columnCount();
    size64 rows = model.rowCount();
    std::vector<std::string> columnsNames = model.columnNames();
    REQUIRE(columns == expectedColumns);
    REQUIRE(rows == 3);
    REQUIRE(columnsNames.size() == 3);

    // "name","age","value"
    REQUIRE(columnsNames[0] == "name");
    REQUIRE(columnsNames[1] == "age");
    REQUIRE(columnsNames[2] == "value");
}

// Regression test for MemoryMapModel::data() swapping row/column when calling
// MemoryMap::at2(colIdx, rowIdx) - uses a non-square (4 rows x 2 columns) fixture so a
// swapped index either returns the wrong cell's value or, once one axis runs out of range,
// an out-of-bounds empty string, rather than accidentally reading a valid-but-wrong cell.
TEST_CASE("data() returns the cell at (row, column), not (column, row)", "[IndexedCsvModel]") {
    auto prefs = standardPreferences();

    size32 expectedColumns = 2;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");
    MemoryMapPtr map = std::make_shared<MemoryMap>(prefs, meta);

    MemoryMapModel model(map);
    model.loadFile(testDataPath("rectangular.csv"));

    REQUIRE(model.columnCount() == 2);
    REQUIRE(model.rowCount() == 4);

    // each cell's value is named "r<row>c<col>"
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 2; col++) {
            QModelIndex idx = model.index(row, col);
            QString expected = QString("r%1c%2").arg(row).arg(col);
            REQUIRE(model.data(idx, Qt::DisplayRole).toString() == expected);
        }
    }
}
