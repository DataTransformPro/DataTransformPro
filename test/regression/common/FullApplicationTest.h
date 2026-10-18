#ifndef FULLAPPLICATIONTEST_H
#define FULLAPPLICATIONTEST_H
#include "../../../src/app/DataTransformPro.h"

// test which creates it own full Application  - DataTransformPro
class FullApplicationTest : public QObject {
    Q_OBJECT

    std::shared_ptr<QApplication> _app;

   protected:
    dtp::DataTransformPro* _pro;
    Ui::DataTransformPro* _ui;

   public:
    FullApplicationTest();

    ~FullApplicationTest() override;

   private:
    FullApplicationTest(const FullApplicationTest&) = delete;

    FullApplicationTest(const FullApplicationTest&&) = delete;

    FullApplicationTest& operator=(const FullApplicationTest&) = delete;

    FullApplicationTest& operator=(const FullApplicationTest&&) = delete;
};

#endif