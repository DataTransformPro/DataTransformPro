#include <catch2/catch_test_macros.hpp>

#include <QTreeWidget>
#include <QTreeWidgetItem>

#include "helper/ApplicationHelper.h"
#include "qt/tree/TreeHelper.h"

using namespace dtp;

TEST_CASE("tree::itemText returns column 0's text", "[TreeHelper]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTreeWidgetItem item;
    item.setText(0, "Customers");
    item.setText(1, "ignored");

    REQUIRE(tree::itemText(&item) == "Customers");
}

TEST_CASE("tree::findItem(std::string) finds a nested item by exact text", "[TreeHelper]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTreeWidget widget;
    auto* root = new QTreeWidgetItem(&widget);
    root->setText(0, "Files");
    auto* child = new QTreeWidgetItem(root);
    child->setText(0, "customers");

    QTreeWidgetItem* found = tree::findItem(&widget, std::string("customers"));

    REQUIRE(found == child);
}

TEST_CASE("tree::findItem(const char*) finds a top-level item by exact text", "[TreeHelper]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTreeWidget widget;
    auto* root = new QTreeWidgetItem(&widget);
    root->setText(0, "Files");

    QTreeWidgetItem* found = tree::findItem(&widget, "Files");

    REQUIRE(found == root);
}

TEST_CASE("tree::findItem returns nullptr when no item matches", "[TreeHelper]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTreeWidget widget;
    auto* root = new QTreeWidgetItem(&widget);
    root->setText(0, "Files");

    REQUIRE(tree::findItem(&widget, "does not exist") == nullptr);
}

TEST_CASE("tree::findItem requires an exact match, not a partial one", "[TreeHelper]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTreeWidget widget;
    auto* root = new QTreeWidgetItem(&widget);
    root->setText(0, "customers_full");

    REQUIRE(tree::findItem(&widget, "customers") == nullptr);
}
