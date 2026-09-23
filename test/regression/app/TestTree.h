#ifndef TESTTREE_H
#define TESTTREE_H

#include "../common/FullApplicationTest.h"
#include "../../../src/app/DataTransformPro.h"

class TestTree : public FullApplicationTest {
   Q_OBJECT  // need this in every test class

       public : TestTree();

   private slots:

    void initTestCase();

    void cleanupTestCase() const;

    void dataFramesLoaded() const;

    void groupsLoaded() const;

    void selectedDataFrameTabShown() const;

    void addDataFrameToGroup() const;

    void removeDataFrameFromGroup() const;

   private:
    TestTree(const TestTree&) = delete;

    TestTree(const TestTree&&) = delete;

    TestTree& operator=(const TestTree&) = delete;

    TestTree& operator=(const TestTree&&) = delete;
};

#endif