#include <catch2/catch_test_macros.hpp>

#include "qt/StringStatisticsMessage.h"
#include "qt/NumericStatisticsMessage.h"
#include "qt/DateStatisticsMessage.h"
#include "qt/CategoryStatisticsMessage.h"

using namespace dtp;

TEST_CASE("StringStatisticsMessage - stores constructor values", "[StringStatisticsMessage]") {
    StringStatisticsPtr stats = std::make_shared<StringStatistics>();
    stats->shortest = 2;

    StringStatisticsMessage msg("df1", 4, stats);

    REQUIRE(msg.statistics() == stats);
    REQUIRE(msg.statistics()->shortest == 2);
}

TEST_CASE("StringStatisticsMessage - sets message type id", "[StringStatisticsMessage]") {
    StringStatisticsPtr stats = std::make_shared<StringStatistics>();

    StringStatisticsMessage msg("df1", 0, stats);

    REQUIRE(msg.id() == StringStatisticsMessage::typeID);
}

TEST_CASE("NumericStatisticsMessage - stores constructor values", "[NumericStatisticsMessage]") {
    NumericStatisticsPtr stats = std::make_shared<NumericStatistics>();
    stats->mean = 3.5;

    NumericStatisticsMessage msg("df2", 1, stats);

    REQUIRE(msg.statistics() == stats);
    REQUIRE(msg.statistics()->mean == 3.5);
}

TEST_CASE("NumericStatisticsMessage - sets message type id", "[NumericStatisticsMessage]") {
    NumericStatisticsPtr stats = std::make_shared<NumericStatistics>();

    NumericStatisticsMessage msg("df2", 0, stats);

    REQUIRE(msg.id() == NumericStatisticsMessage::typeID);
}

TEST_CASE("DateStatisticsMessage - stores constructor values", "[DateStatisticsMessage]") {
    DateStatisticsPtr stats = std::make_shared<DateStatistics>();
    stats->rows = 10;

    DateStatisticsMessage msg("df3", 2, stats);

    REQUIRE(msg.statistics() == stats);
    REQUIRE(msg.statistics()->rows == 10);
}

TEST_CASE("DateStatisticsMessage - sets message type id", "[DateStatisticsMessage]") {
    DateStatisticsPtr stats = std::make_shared<DateStatistics>();

    DateStatisticsMessage msg("df3", 0, stats);

    REQUIRE(msg.id() == DateStatisticsMessage::typeID);
}

TEST_CASE("CategoryStatisticsMessage - stores constructor values", "[CategoryStatisticsMessage]") {
    CategoryStatisticsPtr stats = std::make_shared<CategoryStatistics>();
    stats->rows = 20;

    CategoryStatisticsMessage msg("df4", 5, stats);

    REQUIRE(msg.statistics() == stats);
    REQUIRE(msg.statistics()->rows == 20);
}

TEST_CASE("CategoryStatisticsMessage - sets message type id", "[CategoryStatisticsMessage]") {
    CategoryStatisticsPtr stats = std::make_shared<CategoryStatistics>();

    CategoryStatisticsMessage msg("df4", 0, stats);

    REQUIRE(msg.id() == CategoryStatisticsMessage::typeID);
}
