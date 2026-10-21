#include "FullApplicationTest.h"

#include <QApplication>

FullApplicationTest::FullApplicationTest(const std::shared_ptr<QApplication>& app) : _app(app) {
    _pro = new dtp::DataTransformPro(_app);
    _pro->loadConfig(REPO_DIR);  // repo's .DataTransformPro test config, independent of the working directory
    _pro->show();
    QApplication::processEvents();
    _ui = _pro->getUi();
}

// _app is owned by the test runner's main(), which outlives every test
FullApplicationTest::~FullApplicationTest() = default;