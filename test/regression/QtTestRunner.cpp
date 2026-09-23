#include <QCoreApplication>
#include <iostream>

#include "component/TestRowFilter.h"
#include "../src/system/CrashHelper.h"
#include "helper/TestResultCollector.h"
#include "AppTests.h"
#include "ComponentTests.h"

int TestResultCollector::totalPassed = 0;
int TestResultCollector::totalFailed = 0;

int main(int argc, char* argv[]) {
    // Install crash handler
    installCrashHandler();
    int status = 0;

    // status = runComponentTests(status, argc, argv);
    status = runAppTests(status, argc, argv);

    std::cout << "\n========= FINAL TEST SUMMARY =========" << std::endl;
    std::cout << "Total tests passed: " << TestResultCollector::totalPassed << std::endl;
    std::cout << "Total tests failed: " << TestResultCollector::totalFailed << std::endl;
    std::cout << "Total tests run: " << (TestResultCollector::totalPassed + TestResultCollector::totalFailed) << std::endl;
    std::cout << "Overall result: " << (status == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << std::endl;
    std::cout << "======================================" << std::endl;

    QApplication::processEvents();

    return status;
}