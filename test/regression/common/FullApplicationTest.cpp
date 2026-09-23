#include "FullApplicationTest.h"

#include <iostream>

#include "../../helper/ApplicationHelper.h"

FullApplicationTest::FullApplicationTest() : _app(createTestApplicationShared()) {
    _pro = new DataTransformPro(_app);
    _pro->loadConfig("./");  // tests need to run where repo dir as executing directory
    _pro->show();
    QApplication::processEvents();
    _ui = _pro->getUi();
}

FullApplicationTest::~FullApplicationTest() {
    std::cout << "FullApplicationTest _app shutting down" << endl;
    _app->quit();
}