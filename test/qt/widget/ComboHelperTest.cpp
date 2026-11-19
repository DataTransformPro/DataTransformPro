#include <catch2/catch_test_macros.hpp>

#include <QComboBox>

#include "helper/ApplicationHelper.h"
#include "qt/widget/ComboHelper.h"

using namespace dtp;

namespace {
void addItems(QComboBox& combo) {
    combo.addItem("Capitalize");
    combo.addItem("IsEmpty");
    combo.addItem("Length");
}
}  // namespace

TEST_CASE("selectItem selects the item with matching text", "[ComboHelper]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    QComboBox combo;
    addItems(combo);

    combo::selectItem(&combo, "Length");
    REQUIRE(combo.currentIndex() == 2);
    REQUIRE(combo.currentText() == "Length");

    combo::selectItem(&combo, "Capitalize");
    REQUIRE(combo.currentIndex() == 0);
}

TEST_CASE("selectItem keeps the current item when no text matches", "[ComboHelper]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    QComboBox combo;
    addItems(combo);
    combo.setCurrentIndex(1);

    combo::selectItem(&combo, "Unknown");
    REQUIRE(combo.currentIndex() == 1);

    combo::selectItem(&combo, "");
    REQUIRE(combo.currentIndex() == 1);
}

TEST_CASE("selectItem does not select on a partial text match", "[ComboHelper]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    QComboBox combo;
    addItems(combo);
    combo.setCurrentIndex(0);

    combo::selectItem(&combo, "Len");
    REQUIRE(combo.currentIndex() == 0);

    combo::selectItem(&combo, "Lengths");
    REQUIRE(combo.currentIndex() == 0);
}

// Qt::MatchFixedString without Qt::MatchCaseSensitive compares case-insensitively
TEST_CASE("selectItem matches text case-insensitively", "[ComboHelper]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    QComboBox combo;
    addItems(combo);

    combo::selectItem(&combo, "isempty");
    REQUIRE(combo.currentIndex() == 1);

    combo::selectItem(&combo, "LENGTH");
    REQUIRE(combo.currentIndex() == 2);
}

TEST_CASE("selectItem selects the first of several matching items", "[ComboHelper]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    QComboBox combo;
    addItems(combo);
    combo.addItem("Length");

    combo::selectItem(&combo, "Length");
    REQUIRE(combo.currentIndex() == 2);
}

TEST_CASE("selectItem on an empty combo leaves nothing selected", "[ComboHelper]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    QComboBox combo;

    combo::selectItem(&combo, "Length");
    REQUIRE(combo.currentIndex() == -1);
}
