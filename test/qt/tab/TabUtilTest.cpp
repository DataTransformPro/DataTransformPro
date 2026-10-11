#include <catch2/catch_test_macros.hpp>

#include <QTabWidget>

#include "helper/ApplicationHelper.h"
#include "qt/DataFrameTab.h"
#include "qt/tab/TabUtil.h"

using namespace dtp;

TEST_CASE("findTabByName finds the DataFrameTab whose name matches", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;
    auto* customers = new DataFrameTab("customers");
    auto* orders = new DataFrameTab("orders");
    tabs.addTab(customers, "customers");
    tabs.addTab(orders, "orders");

    DataFrameTab* found = findTabByName(&tabs, "orders");

    REQUIRE(found == orders);
}

TEST_CASE("findTabByName returns nullptr when no tab has that name", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;
    tabs.addTab(new DataFrameTab("customers"), "customers");

    REQUIRE(findTabByName(&tabs, "does not exist") == nullptr);
}

TEST_CASE("findTabByName ignores tab widgets that are not a DataFrameTab", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;
    tabs.addTab(new QWidget(), "customers");  // same tab label, but not a DataFrameTab

    REQUIRE(findTabByName(&tabs, "customers") == nullptr);
}

TEST_CASE("findTabByName returns nullptr for an empty QTabWidget", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;

    REQUIRE(findTabByName(&tabs, "anything") == nullptr);
}

TEST_CASE("findTabById defaults to matching the tab name", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;
    auto* customers = new DataFrameTab("customers");
    tabs.addTab(customers, "customers");

    REQUIRE(findTabById(&tabs, "customers") == customers);
}

TEST_CASE("findTabById matches an id set via setId, not the name", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;
    auto* customers = new DataFrameTab("customers");
    auto* report = new DataFrameTab("customers");
    report->setId("customers_report_abc123");
    tabs.addTab(customers, "customers");
    tabs.addTab(report, "customers");

    REQUIRE(findTabById(&tabs, "customers_report_abc123") == report);
    REQUIRE(findTabById(&tabs, "customers") == customers);
}

TEST_CASE("findTabById returns nullptr when no tab has that id", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;
    tabs.addTab(new DataFrameTab("customers"), "customers");

    REQUIRE(findTabById(&tabs, "does not exist") == nullptr);
}

TEST_CASE("findTabById ignores tab widgets that are not a DataFrameTab", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;
    tabs.addTab(new QWidget(), "customers");

    REQUIRE(findTabById(&tabs, "customers") == nullptr);
}

TEST_CASE("findTabById returns nullptr for an empty or null QTabWidget", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;

    REQUIRE(findTabById(&tabs, "anything") == nullptr);
    REQUIRE(findTabById(nullptr, "anything") == nullptr);
}

TEST_CASE("selectTabById makes the matching tab current", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;
    tabs.addTab(new DataFrameTab("customers"), "customers");
    auto* report = new DataFrameTab("customers");
    report->setId("customers_report_abc123");
    tabs.addTab(report, "customers");
    REQUIRE(tabs.currentIndex() == 0);

    selectTabById(&tabs, "customers_report_abc123");

    REQUIRE(tabs.currentIndex() == 1);
    REQUIRE(tabs.currentWidget() == report);
}

TEST_CASE("selectTabById leaves the current tab unchanged when no id matches", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;
    tabs.addTab(new DataFrameTab("customers"), "customers");
    tabs.addTab(new DataFrameTab("orders"), "orders");
    tabs.setCurrentIndex(1);

    selectTabById(&tabs, "does not exist");

    REQUIRE(tabs.currentIndex() == 1);
}

TEST_CASE("selectTabById skips tab widgets that are not a DataFrameTab", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTabWidget tabs;
    tabs.addTab(new DataFrameTab("orders"), "orders");
    tabs.addTab(new QWidget(), "customers");

    selectTabById(&tabs, "customers");

    REQUIRE(tabs.currentIndex() == 0);
}

TEST_CASE("selectTabById does nothing for a null QTabWidget", "[TabUtil]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    REQUIRE_NOTHROW(selectTabById(nullptr, "anything"));
}
