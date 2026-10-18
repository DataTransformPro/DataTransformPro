#ifndef TESTRESULTCOLLECTOR_H
#define TESTRESULTCOLLECTOR_H

#include <QTest>
#include <iostream>

class TestResultCollector {
   public:
    static int totalPassed;
    static int totalFailed;

    static int runTest(QObject* testObject, int argc, char* argv[], const char* testName) {
        std::cout << "\n";
        int result = QTest::qExec(testObject, argc, argv);

        if (result == 0) {
            std::cout << testName << ": ALL TESTS PASSED" << std::endl;
            // You'll need to manually count test methods or use reflection
            totalPassed += getTestMethodCount(testObject);
        } else {
            std::cout << testName << ": " << result << " TESTS FAILED" << std::endl;
            totalFailed += result;
            // Estimate passed tests (this is approximate)
            totalPassed += (getTestMethodCount(testObject) - result);
        }

        return result;
    }

   private:
    static int getTestMethodCount(QObject* testObject) {
        // Count methods that start with "test" or are test slots
        const QMetaObject* metaObject = testObject->metaObject();
        int count = 0;

        for (int i = 0; i < metaObject->methodCount(); ++i) {
            QMetaMethod method = metaObject->method(i);
            if (method.methodType() == QMetaMethod::Slot) {
                QString methodName = method.name();
                // Count slots that are likely test methods (exclude initTestCase, cleanupTestCase)
                if (!methodName.contains("initTestCase") && !methodName.contains("cleanupTestCase") && !methodName.contains("init") &&
                    !methodName.contains("deleteLater") && !methodName.contains("cleanup")) {
                    count++;
                }
            }
        }
        return count;
    }

    TestResultCollector(const TestResultCollector&) = delete;

    TestResultCollector(const TestResultCollector&&) = delete;

    TestResultCollector& operator=(const TestResultCollector&) = delete;

    TestResultCollector& operator=(const TestResultCollector&&) = delete;
};

#endif