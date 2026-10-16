#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "helper/ApplicationHelper.h"
#include "model/ReportMessage.h"

using namespace dtp;

TEST_CASE("SaveReportMessage holds the report and its type id", "[ReportMessage]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    TextDocumentPtr report = std::make_shared<QTextDocument>("report body");

    SaveReportMessage msg(report);

    REQUIRE(msg.id() == SaveReportMessage::typeID);
    REQUIRE(msg.report() == report);
}

TEST_CASE("DeleteReportMessage holds the report and its type id", "[ReportMessage]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    TextDocumentPtr report = std::make_shared<QTextDocument>("report body");

    DeleteReportMessage msg(report);

    REQUIRE(msg.id() == DeleteReportMessage::typeID);
    REQUIRE(msg.report() == report);
}

TEST_CASE("Report messages reject a null report", "[ReportMessage]") {
    REQUIRE_THROWS_AS(SaveReportMessage(nullptr), std::invalid_argument);
    REQUIRE_THROWS_AS(DeleteReportMessage(nullptr), std::invalid_argument);
}
