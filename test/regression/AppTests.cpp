#include "AppTests.h"

#include "app/TestTree.h"
#include "app/TestTree2.h"
#include "helper/TestResultCollector.h"

int runAppTests(int status, int argc, char* argv[]) {
    cout << "\n++++++++++++++++++++ APP TESTS ++++++++++++++++++++" << endl;
    // full window tests
    TestTree treeTests;
    status |= TestResultCollector::runTest(&treeTests, argc, argv, "TestTree");

    // TestTree2 treeTests2;
    // status |= TestResultCollector::runTest(&treeTests2, argc, argv, "TestTree 2");

    cout << "\n+++++++++++++++ DONE: APP TESTS +++++++++++++++++" << endl;
    return status;
}