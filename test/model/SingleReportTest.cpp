#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>

#include "model/SingleReport.h"

using namespace dtp;

TEST_CASE("basic SingleReport", "[SingleReport]") {
    SingleReport report("report 1");
    report.appendLine("line1");
    report.appendLine("line2");
    report.appendLine("line3");

    report.insertLine("title");

    std::string all = report.content();
    REQUIRE(all == "title\nline1\nline2\nline3\n");
}
