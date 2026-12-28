#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <QComboBox>
#include <QLineEdit>

#include "helper/ApplicationHelper.h"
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
TEST_CASE("applyStyleSheet - input controls are 30px high on Windows", "[PlatformStyle]") {
    const StyledApplication styled;

    for (const char* theme : {":/image/light.qss", ":/image/dark.qss"}) {
        INFO(theme);
        REQUIRE(applyStyleSheet(*styled.app, theme));
        QLineEdit lineEdit;
        QComboBox combo;
        QComboBox editableCombo;
        editableCombo.setEditable(true);
        for (QWidget* widget : std::initializer_list<QWidget*>{&lineEdit, &combo, &editableCombo}) {
            widget->ensurePolished();
            widget->adjustSize();
            REQUIRE(widget->height() == 30);
        }
    }
}
#endif
