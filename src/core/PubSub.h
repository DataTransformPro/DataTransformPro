#ifndef DTP_PUBSUB_H
#define DTP_PUBSUB_H
#include <map>
#include <list>
#include <memory>
#include <thread>

#include "Global.h"
#include "ISubscriber.h"
#include "Message.h"

namespace dtp {

class PubSub;

using PubSubPtr = std::shared_ptr<PubSub>;

/**
 * This class is only used within Qt UI thread, so does not need synchronization. Cross-thread synchronization always use Qt
 * methods. Every accessor below asserts it's running on the thread that first called instance() - a debug-build tripwire
 * for that invariant, not a substitute for real locking, since it would still race in a release build.
 */
class PubSub {
    size32 _id = 0;
    std::thread::id _creatorThreadId;
    std::map<MessageId, std::list<ISubscriber*> > _subscribers;

    void assertUiThread() const;

   public:
    PubSub();

    ~PubSub();

    void subscribe(MessageId id, ISubscriber* h);

    void unsubscribe(MessageId id, ISubscriber* h);

    // removes h from every message id it is subscribed to (all duplicate entries included)
    void unsubscribeAll(ISubscriber* h);

    void publish(Message& msg);

    size32 id() const;

    size32 subscriberCount(MessageId id) const;

    void clearSubscribers(MessageId id);

    void clearSubscribers();

    static PubSubPtr instance();

    PubSub(const PubSub&) = delete;

    PubSub(PubSub&&) = delete;

    PubSub& operator=(const PubSub&) = delete;

    PubSub& operator=(PubSub&&) = delete;
};

}  // namespace dtp

#endif
