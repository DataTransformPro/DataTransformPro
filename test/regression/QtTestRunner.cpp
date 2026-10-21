#include <QApplication>
#include <iostream>
#include <memory>

#include "../src/system/CrashHelper.h"
#include "helper/TestResultCollector.h"
#include "AppTests.h"
#include "ComponentTests.h"

int TestResultCollector::totalPassed = 0;
int TestResultCollector::totalFailed = 0;

int main(int argc, char* argv[]) {
    // Install crash handler
    dtp::installCrashHandler();
    int status = 0;

    // one QApplication for the whole run - constructing a second one after the first is destroyed
    // can crash on Windows (Qt's platform plugin leaves stale window-class state behind)
    const std::shared_ptr<QApplication> app = std::make_shared<QApplication>(argc, argv);

    status = runComponentTests(app.get(), status, argc, argv);
    status = runAppTests(app, status, argc, argv);

    std::cout << "\n========= FINAL TEST SUMMARY =========" << std::endl;
    std::cout << "Total tests passed: " << TestResultCollector::totalPassed << std::endl;
    std::cout << "Total tests failed: " << TestResultCollector::totalFailed << std::endl;
    std::cout << "Total tests run: " << (TestResultCollector::totalPassed + TestResultCollector::totalFailed) << std::endl;
    std::cout << "Overall result: " << (status == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << std::endl;
    std::cout << "======================================" << std::endl;

    QApplication::processEvents();

    return status;
}