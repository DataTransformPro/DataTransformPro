#include "TestSubscriber.h"

#include "core/PubSub.h"
#include "model/dataframe/DataFrameMessage.h"

namespace dtp {

TestSubscriber::TestSubscriber() {
    PubSub::instance()->subscribe(DataFrameLoadedMessage::typeID, this);
}

TestSubscriber::~TestSubscriber() {
    PubSub::instance()->unsubscribe(DataFrameLoadedMessage::typeID, this);
}

void TestSubscriber::handleMessage(Message& msg) {
    switch (msg.id()) {
        case DataFrameLoadedMessage::typeID: {
            const DataFrameLoadedMessage& mm = dynamic_cast<const DataFrameLoadedMessage&>(msg);
            _columns = mm.dataFrame()->columnCount();
            _rows = mm.dataFrame()->rowCount();
            break;
        }
    }
}

}  // namespace dtp
