#include "AppTests.h"

#include "app/TestTree.h"
#include "helper/TestResultCollector.h"

int runAppTests(const std::shared_ptr<QApplication>& app, int status, int argc, char* argv[]) {
    std::cout << "\n++++++++++++++++++++ APP TESTS ++++++++++++++++++++" << std::endl;
    // full window tests
    TestTree treeTests(app);
    status |= TestResultCollector::runTest(&treeTests, argc, argv, "TestTree");

    std::cout << "\n+++++++++++++++ DONE: APP TESTS +++++++++++++++++" << std::endl;
    return status;
}