#ifndef TESTSUBSCRIBER_H
#define TESTSUBSCRIBER_H
#include "core/Global.h"
#include "core/ISubscriber.h"

namespace dtp {

class TestSubscriber : public ISubscriber {
   public:
    TestSubscriber();
    ~TestSubscriber() override;

    void handleMessage(Message* msg) override;

    size32 _rows = 0;
    size32 _columns = 0;
};

}  // namespace dtp

#endif
