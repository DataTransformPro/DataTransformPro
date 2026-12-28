#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>

#include "helper/ApplicationHelper.h"
#include "qt/DataFrameTab.h"
#include "qt/PlatformStyle.h"

using namespace dtp;

namespace {

// Qt keeps the application stylesheet in a static, so it would leak into the next test's QApplication
struct StyledApplication {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    ~StyledApplication() {
        app->setStyleSheet(QString());
    }
};

}  // namespace

TEST_CASE("applyStyleSheet - applies the theme", "[PlatformStyle]") {
    const StyledApplication styled;

    REQUIRE(applyStyleSheet(*styled.app, ":/image/light.qss"));
    REQUIRE(styled.app->styleSheet().contains("QLineEdit"));
}

TEST_CASE("applyStyleSheet - a missing theme changes nothing", "[PlatformStyle]") {
    const StyledApplication styled;

    REQUIRE_FALSE(applyStyleSheet(*styled.app, ":/image/does_not_exist.qss"));
    REQUIRE(styled.app->styleSheet().isEmpty());
}

#ifdef DTP_WINDOWS
TEST_CASE("applyStyleSheet - input controls are 24px high on Windows", "[PlatformStyle]") {
    const StyledApplication styled;

    for (const char* theme : {":/image/light.qss", ":/image/dark.qss"}) {
        INFO(theme);
        REQUIRE(applyStyleSheet(*styled.app, theme));
        QLineEdit lineEdit;
        QComboBox combo;
        QComboBox editableCombo;
        editableCombo.setEditable(true);
        QSpinBox spinBox;
        for (QWidget* widget : std::initializer_list<QWidget*>{&lineEdit, &combo, &editableCombo, &spinBox}) {
            widget->ensurePolished();
            widget->adjustSize();
            REQUIRE(widget->height() == 24);
        }
    }
}

TEST_CASE("applyStyleSheet - buttons are compact on Windows", "[PlatformStyle]") {
    const StyledApplication styled;

    for (const char* theme : {":/image/light.qss", ":/image/dark.qss"}) {
        INFO(theme);
        REQUIRE(applyStyleSheet(*styled.app, theme));
        QPushButton button("Up");
        QPushButton defaultButton("Clear Filter");
        defaultButton.setDefault(true);
        for (QPushButton* widget : {&button, &defaultButton}) {
            widget->ensurePolished();
            widget->adjustSize();
            REQUIRE(widget->width() == 75);
            REQUIRE(widget->height() == 24);
        }
    }
}

TEST_CASE("applyStyleSheet - value boxes are 24px high on Windows", "[PlatformStyle]") {
    const StyledApplication styled;

    for (const char* theme : {":/image/light.qss", ":/image/dark.qss"}) {
        INFO(theme);
        REQUIRE(applyStyleSheet(*styled.app, theme));
        const DataFrameTab tab("values");
        for (QLabel* label : {tab.rowLabel(), tab.columnLabel(), tab.sumLabel(), tab.minLabel(), tab.maxLabel(), tab.meanLabel(), tab.medianLabel()}) {
            label->ensurePolished();
            REQUIRE(label->minimumHeight() == 24);
            REQUIRE(label->maximumHeight() == 24);
        }
    }
}
#endif
