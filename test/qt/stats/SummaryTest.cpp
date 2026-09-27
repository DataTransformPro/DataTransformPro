#include <catch2/catch_test_macros.hpp>
#include <qt/stats/Summary.h>

using namespace dtp;

TEST_CASE("basic stats", "[selectedCellSummary]") {
    NumericStatistics stats;
    std::vector<double> items{10, 20, 30};

    selectedCellSummary(stats, items);

    REQUIRE(3 == stats.n);
    REQUIRE(20 == stats.mean);
    REQUIRE(10 == stats.min);
    REQUIRE(30 == stats.max);
    REQUIRE(20 == stats.median);
}

TEST_CASE("basic stats - even n", "[selectedCellSummary]") {
    NumericStatistics stats;
    std::vector<double> items{10, 20, 30, 40};

    selectedCellSummary(stats, items);

    REQUIRE(4 == stats.n);
    REQUIRE(25 == stats.mean);
    REQUIRE(10 == stats.min);
    REQUIRE(40 == stats.max);
    REQUIRE(25 == stats.median);
    REQUIRE(10 + 20 + 30 + 40 == stats.sum);
}

TEST_CASE("empty selection", "[selectedCellSummary]") {
    NumericStatistics stats;
    std::vector<double> items;

    selectedCellSummary(stats, items);

    REQUIRE(0 == stats.n);
}

TEST_CASE("negative values", "[selectedCellSummary]") {
    NumericStatistics stats;
    std::vector<double> items{-10, -20, -30};

    selectedCellSummary(stats, items);

    REQUIRE(3 == stats.n);
    REQUIRE(-20 == stats.mean);
    REQUIRE(-30 == stats.min);
    REQUIRE(-10 == stats.max);
    REQUIRE(-20 == stats.median);
    REQUIRE(-60 == stats.sum);
}

TEST_CASE("duplicate values", "[selectedCellSummary]") {
    NumericStatistics stats;
    std::vector<double> items{5, 5, 5, 5};

    selectedCellSummary(stats, items);

    REQUIRE(4 == stats.n);
    REQUIRE(5 == stats.mean);
    REQUIRE(5 == stats.min);
    REQUIRE(5 == stats.max);
    REQUIRE(5 == stats.median);
    REQUIRE(20 == stats.sum);
}

TEST_CASE("single item", "[selectedCellSummary]") {
    NumericStatistics stats;
    std::vector<double> items{42.5};

    selectedCellSummary(stats, items);

    REQUIRE(1 == stats.n);
    REQUIRE(42.5 == stats.mean);
    REQUIRE(42.5 == stats.min);
    REQUIRE(42.5 == stats.max);
    REQUIRE(42.5 == stats.median);
    REQUIRE(42.5 == stats.sum);
}
