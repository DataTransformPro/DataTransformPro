#include <iostream>
#include <catch2/catch_test_macros.hpp>

#include "core/PubSub.h"
#include "helper/SubscriptionGuard.h"
#include "pubsub/ClassSubscriber.h"
#include "pubsub/NumberMessage.h"
#include "pubsub/TextMessage.h"

using namespace dtp;

TEST_CASE("multisub check", "[PubSub]") {
    size32 TEST_MSG_ID = 23;
    ClassSubscriber sub = ClassSubscriber();
    std::shared_ptr<PubSub> ps = PubSub::instance();
    const SubscriptionGuard guard(ps, {TEST_MSG_ID}, &sub);
    ps->subscribe(TEST_MSG_ID, &sub);

    REQUIRE(ps->subscriberCount(TEST_MSG_ID) == 2);
}

TEST_CASE("ensure singletons", "[PubSub]") {
    size32 TEST_MSG_ID = 24;
    ClassSubscriber sub = ClassSubscriber();
    std::shared_ptr<PubSub> ps = PubSub::instance();
    const SubscriptionGuard guard(ps, {TEST_MSG_ID}, &sub);
    ps->subscribe(TEST_MSG_ID, &sub);
    std::shared_ptr<PubSub> ps2 = PubSub::instance();

    REQUIRE(ps->id() == ps2->id());
    REQUIRE(ps->subscriberCount(TEST_MSG_ID) == 2);
    REQUIRE(ps2->subscriberCount(TEST_MSG_ID) == 2);
}

TEST_CASE("operations on a MessageId nothing has ever subscribed to do not crash", "[PubSub]") {
    size32 UNSEEN_MSG_ID = 9999;
    ClassSubscriber sub = ClassSubscriber();
    std::shared_ptr<PubSub> ps = PubSub::instance();

    REQUIRE(ps->subscriberCount(UNSEEN_MSG_ID) == 0);

    ps->unsubscribe(UNSEEN_MSG_ID, &sub);
    REQUIRE(ps->subscriberCount(UNSEEN_MSG_ID) == 0);

    ps->clearSubscribers(UNSEEN_MSG_ID);
    REQUIRE(ps->subscriberCount(UNSEEN_MSG_ID) == 0);

    Message msg(UNSEEN_MSG_ID);
    ps->publish(msg);
    REQUIRE(ps->subscriberCount(UNSEEN_MSG_ID) == 0);
}

TEST_CASE("class method subscriber", "[PubSub]") {
    std::shared_ptr<PubSub> ps = PubSub::instance();
    ClassSubscriber sub;
    const SubscriptionGuard guard(ps, {TextMessage::typeId, NumberMessage::typeId}, &sub);

    TextMessage h("hello");
    ps->publish(h);

    NumberMessage n(42);
    ps->publish(n);

    REQUIRE(sub.textMessagesReceived == 1);
    REQUIRE(sub.numberMessagesReceived == 1);
    REQUIRE(sub.lastText == "hello");
    REQUIRE(sub.lastNumber == 42);
}

TEST_CASE("unsubscribeAll removes a subscriber from every message id", "[PubSub]") {
    const size32 ID_A = 7001;
    const size32 ID_B = 7002;
    std::shared_ptr<PubSub> ps = PubSub::instance();

    ClassSubscriber sub;
    ClassSubscriber other;
    const SubscriptionGuard guardA(ps, {ID_A}, &other);
    const SubscriptionGuard guardB(ps, {ID_B}, &sub);
    ps->subscribe(ID_A, &sub);
    ps->subscribe(ID_A, &sub);  // duplicate entries must all go

    ps->unsubscribeAll(&sub);

    REQUIRE(ps->subscriberCount(ID_A) == 1);  // only 'other' remains
    REQUIRE(ps->subscriberCount(ID_B) == 0);

    // subscriber that was never registered is a no-op
    ClassSubscriber stranger;
    ps->unsubscribeAll(&stranger);
    REQUIRE(ps->subscriberCount(ID_A) == 1);
}
