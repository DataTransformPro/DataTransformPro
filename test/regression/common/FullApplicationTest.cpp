#include "FullApplicationTest.h"

#include <iostream>

#include "../../helper/ApplicationHelper.h"

FullApplicationTest::FullApplicationTest() : _app(dtp::createTestApplicationShared()) {
    _pro = new dtp::DataTransformPro(_app);
    _pro->loadConfig(REPO_DIR);  // repo's .DataTransformPro test config, independent of the working directory
    _pro->show();
    QApplication::processEvents();
    _ui = _pro->getUi();
}

FullApplicationTest::~FullApplicationTest() {
    std::cout << "FullApplicationTest _app shutting down" << std::endl;
    _app->quit();
}