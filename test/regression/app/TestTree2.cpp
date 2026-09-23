#include "TestTree2.h"

#include <iostream>
#include <qtestsupport_widgets.h>

#include "../helper/DataFrameTabHelper.h"
#include "../../../src/app/DataTransformPro.h"

TestTree2::TestTree2() {
}

void TestTree2::initTestCase() {
    bool showing = QTest::qWaitForWindowExposed(_pro);
    // dummy code to silence warning in qWaitForWindowExposed about nodiscard - seems to return false but tests work...
    if (!showing) cout << endl;
}

void TestTree2::cleanupTestCase() const {
}

void TestTree2::checkRowFilterSingle() const {
}