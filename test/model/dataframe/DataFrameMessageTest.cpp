#include <catch2/catch_test_macros.hpp>

#include "model/dataframe/DataFrameMessage.h"

using namespace dtp;

TEST_CASE("DataFrameMessage - stores dataframe and sets type id", "[DataFrameMessage]") {
    DataFramePtr df = std::make_shared<DataFrame>(std::string("df1"), nullptr);

    DataFrameMessage msg(df);

    REQUIRE(msg.dataFrame() == df);
    REQUIRE(msg.id() == DataFrameMessage::typeID);
}

TEST_CASE("DataFrameDeletedMessage - stores dataframe id and sets type id", "[DataFrameMessage]") {
    DataFrameDeletedMessage msg(std::string("df1"));

    REQUIRE(msg.dataFrame() == "df1");
    REQUIRE(msg.id() == DataFrameDeletedMessage::typeID);
}

TEST_CASE("DataFramePrepareDeleteMessage - stores dataframe id and sets type id", "[DataFrameMessage]") {
    DataFramePrepareDeleteMessage msg(std::string("df1"));

    REQUIRE(msg.dataFrame() == "df1");
    REQUIRE(msg.id() == DataFramePrepareDeleteMessage::typeID);
}

TEST_CASE("LoadNewDataFrameMessage - sets type id", "[DataFrameMessage]") {
    LoadNewDataFrameMessage msg;

    REQUIRE(msg.id() == LoadNewDataFrameMessage::typeID);
}

TEST_CASE("LoadDataFrameMessage - stores dataframe and sets type id", "[DataFrameMessage]") {
    DataFramePtr df = std::make_shared<DataFrame>(std::string("df1"), nullptr);

    LoadDataFrameMessage msg(df);

    REQUIRE(msg.dataFrame() == df);
    REQUIRE(msg.id() == LoadDataFrameMessage::typeID);
}

TEST_CASE("DataFrameLoadedMessage - stores dataframe and sets type id", "[DataFrameMessage]") {
    DataFramePtr df = std::make_shared<DataFrame>(std::string("df1"), nullptr);

    DataFrameLoadedMessage msg(df);

    REQUIRE(msg.dataFrame() == df);
    REQUIRE(msg.id() == DataFrameLoadedMessage::typeID);
}

TEST_CASE("ColumnSelectedMessage - stores dataframe/column and sets type id", "[DataFrameMessage]") {
    DataFramePtr df = std::make_shared<DataFrame>(std::string("df1"), nullptr);

    ColumnSelectedMessage msg(df, 4);

    REQUIRE(msg.dataFrame() == df);
    REQUIRE(msg.column() == 4);
    REQUIRE(msg.id() == ColumnSelectedMessage::typeID);
}
