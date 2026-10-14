#include <catch2/catch_test_macros.hpp>

#include "qt/KernelDataMessage.h"

using namespace dtp;

TEST_CASE("KernelDataMessage - stores constructor values", "[KernelDataMessage]") {
    const DensityVectorPtr kde = std::make_shared<const DensityVector>(DensityVector{KdePoint{1.0, 2.0}});

    KernelDataMessage msg("df1", 3, "age", kde);

    REQUIRE(msg.dataframe() == "df1");
    REQUIRE(msg.column() == 3);
    REQUIRE(msg.columnName() == "age");
    REQUIRE(msg.curve() == kde);
}

TEST_CASE("KernelDataMessage - sets message type id", "[KernelDataMessage]") {
    DensityVectorPtr kde = std::make_shared<DensityVector>();

    KernelDataMessage msg("df2", 0, "col", kde);

    REQUIRE(msg.id() == KernelDataMessage::typeID);
}
