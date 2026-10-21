#include "ComponentTests.h"

#include "component/TestDataFrameTab.h"
#include "component/TestRowFilter.h"
#include "helper/TestResultCollector.h"

int runComponentTests(QApplication* app, int status, int argc, char* argv[]) {
    std::cout << "\n++++++++++++++++++++ COMPONENT TESTS ++++++++++++++++++++" << std::endl;
    TestDataFrameTab dataframeTests(app);
    status |= TestResultCollector::runTest(&dataframeTests, argc, argv, "TestDataFrameTab");

    TestRowFilter rowFilter(app);
    status |= TestResultCollector::runTest(&rowFilter, argc, argv, "TestRowFilter");

    std::cout << "\n+++++++++++++++ DONE: COMPONENT TESTS +++++++++++++++++" << std::endl;
    return status;
}