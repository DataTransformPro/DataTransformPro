#include "ComponentTests.h"

#include <memory>

#include "app/TestTree.h"
#include "component/TestDataFrameTab.h"
#include "component/TestRowFilter.h"
#include "helper/TestResultCollector.h"

int runComponentTests(int status, int argc, char* argv[]) {
    std::cout << "\n++++++++++++++++++++ COMPONENT TESTS ++++++++++++++++++++" << std::endl;
    // destroyed on return, after the tests - the app tests create their own QApplication and only one may exist
    const std::unique_ptr<QApplication> app = std::make_unique<QApplication>(argc, argv);
    TestDataFrameTab dataframeTests(app.get());
    status |= TestResultCollector::runTest(&dataframeTests, argc, argv, "TestDataFrameTab");

    TestRowFilter rowFilter(app.get());
    status |= TestResultCollector::runTest(&rowFilter, argc, argv, "TestRowFilter");

    std::cout << "\n+++++++++++++++ DONE: COMPONENT TESTS +++++++++++++++++" << std::endl;
    return status;
}