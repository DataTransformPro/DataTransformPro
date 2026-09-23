#ifndef TESTTREE2_H
#define TESTTREE2_H

#include "../common/FullApplicationTest.h"
#include "../../../src/app/DataTransformPro.h"

class TestTree2 : public FullApplicationTest {
   public:
    TestTree2();

   private slots:

    void initTestCase();

    void cleanupTestCase() const;

    void checkRowFilterSingle() const;

   private:
    TestTree2(const TestTree2&) = delete;

    TestTree2(const TestTree2&&) = delete;

    TestTree2& operator=(const TestTree2&) = delete;

    TestTree2& operator=(const TestTree2&&) = delete;
};

#endif