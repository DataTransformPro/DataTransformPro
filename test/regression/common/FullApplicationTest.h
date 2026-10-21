#ifndef FULLAPPLICATIONTEST_H
#define FULLAPPLICATIONTEST_H
#include "../../../src/app/DataTransformPro.h"

// test which creates its own full Application window - DataTransformPro - on the run's shared QApplication
class FullApplicationTest : public QObject {
    Q_OBJECT

    std::shared_ptr<QApplication> _app;

   protected:
    dtp::DataTransformPro* _pro;
    Ui::DataTransformPro* _ui;

   public:
    explicit FullApplicationTest(const std::shared_ptr<QApplication>& app);

    ~FullApplicationTest() override;

   private:
    FullApplicationTest(const FullApplicationTest&) = delete;

    FullApplicationTest(const FullApplicationTest&&) = delete;

    FullApplicationTest& operator=(const FullApplicationTest&) = delete;

    FullApplicationTest& operator=(const FullApplicationTest&&) = delete;
};

#endif