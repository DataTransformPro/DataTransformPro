#ifndef DTP_SUBSCRIPTIONGUARD_H
#define DTP_SUBSCRIPTIONGUARD_H
#include <memory>
#include <utility>
#include <vector>

#include "core/ISubscriber.h"
#include "core/PubSub.h"

namespace dtp {

// RAII guard for a test subscriber's PubSub registration - guarantees clearSubscribers()
// runs even when a REQUIRE fails and unwinds the TEST_CASE, so a dangling pointer to the
// (about to be destroyed) stack-allocated subscriber never lingers in the PubSub singleton
// for a later test's publish() to hit.
class SubscriptionGuard {
   public:
    SubscriptionGuard(std::shared_ptr<PubSub> ps, std::vector<MessageId> ids, ISubscriber* subscriber) : _ps(std::move(ps)), _ids(std::move(ids)) {
        for (MessageId id : _ids) {
            _ps->clearSubscribers(id);
            _ps->subscribe(id, subscriber);
        }
    }

    ~SubscriptionGuard() {
        for (MessageId id : _ids) _ps->clearSubscribers(id);
    }

    SubscriptionGuard(const SubscriptionGuard&) = delete;
    SubscriptionGuard& operator=(const SubscriptionGuard&) = delete;
    SubscriptionGuard(SubscriptionGuard&&) = delete;
    SubscriptionGuard& operator=(SubscriptionGuard&&) = delete;

   private:
    std::shared_ptr<PubSub> _ps;
    std::vector<MessageId> _ids;
};

}  // namespace dtp

#endif
