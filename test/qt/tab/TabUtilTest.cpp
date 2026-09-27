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
