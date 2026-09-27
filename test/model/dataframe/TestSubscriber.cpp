#include "TestSubscriber.h"

#include "core/PubSub.h"
#include "model/dataframe/DataFrameMessage.h"

#include <iostream>

namespace dtp {

TestSubscriber::TestSubscriber() {
    PubSub::instance()->subscribe(DataFrameLoadedMessage::typeID, this);
}

TestSubscriber::~TestSubscriber() {
    PubSub::instance()->unsubscribe(DataFrameLoadedMessage::typeID, this);
}

void TestSubscriber::handleMessage(Message* msg) {
    if (msg == nullptr) {
        std::cerr << "PubSubMessage was null\n";
        return;
    }
    switch (msg->id()) {
        case DataFrameLoadedMessage::typeID: {
            DataFrameLoadedMessage* mm = dynamic_cast<DataFrameLoadedMessage*>(msg);
            if (mm == nullptr) return;
            _columns = mm->dataFrame()->columnCount();
            _rows = mm->dataFrame()->rowCount();
            break;
        }
    }
}

}  // namespace dtp
