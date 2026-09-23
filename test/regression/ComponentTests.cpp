#include "AppTests.h"

#include "app/TestTree.h"
#include "component/TestDataFrameTab.h"
#include "component/TestRowFilter.h"
#include "helper/TestResultCollector.h"

int runComponentTests(int status, int argc, char* argv[]) {
    cout << "\n++++++++++++++++++++ COMPONENT TESTS ++++++++++++++++++++" << endl;
    QApplication* app = new QApplication(argc, argv);
    TestDataFrameTab dataframeTests(app);
    status |= TestResultCollector::runTest(&dataframeTests, argc, argv, "TestDataFrameTab");

    TestRowFilter rowFilter(app);
    status |= TestResultCollector::runTest(&rowFilter, argc, argv, "TestRowFilter");
    app->deleteLater();

    cout << "\n+++++++++++++++ DONE: COMPONENT TESTS +++++++++++++++++" << endl;
    return status;
}