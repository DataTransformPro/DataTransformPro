#include "PubSub.h"

#include <cassert>
#include <spdlog/sinks/basic_file_sink.h>
#include "io/Directory.h"
#include "math/Rand.h"

#include <ranges>

namespace dtp {

static auto logger = spdlog::basic_logger_mt("PubSub", LOG_FILE());

// exclusive upper bound of the random id given to a PubSub instance - it only tells instances apart in the log
constexpr size32 MAX_PUBSUB_ID = 2100000;

PubSub::PubSub() : _creatorThreadId(std::this_thread::get_id()) {
    _id = randomSize32(MAX_PUBSUB_ID);
    logger->info("Global PubSub instance {} created.", _id);
}

PubSub::~PubSub() {
    // we don't own them but clean up collection
    clearSubscribers();
}

void PubSub::assertUiThread() const {
    assert(std::this_thread::get_id() == _creatorThreadId && "PubSub is UI-thread-only - called from a different thread which violates Qt rules");
}

// create a new list entry the first time something subscribes to an id
void PubSub::subscribe(MessageId id, ISubscriber* h) {
    assertUiThread();
    _subscribers[id].push_back(h);
}

void PubSub::unsubscribe(MessageId id, ISubscriber* h) {
    assertUiThread();
    auto it = _subscribers.find(id);
    if (it == _subscribers.end()) return;
    it->second.remove(h);
}

void PubSub::unsubscribeAll(ISubscriber* h) {
    assertUiThread();
    for (auto& subs : _subscribers | std::views::values) {
        subs.remove(h);
    }
}

size32 PubSub::id() const {
    return _id;
}

size32 PubSub::subscriberCount(MessageId id) const {
    assertUiThread();
    const auto it = _subscribers.find(id);
    if (it == _subscribers.end()) return 0;
    return it->second.size();
}

PubSubPtr PubSub::instance() {
    // function-local static: the standard guarantees this initialization is thread-safe (only
    // one thread runs the initializer, others block until it completes), unlike the previous
    // manual "if (s_instance == nullptr) s_instance = ..." pattern this replaced.
    static PubSubPtr s_instance = std::make_shared<PubSub>();
    return s_instance;
}

void PubSub::clearSubscribers(MessageId id) {
    assertUiThread();
    auto it = _subscribers.find(id);
    if (it == _subscribers.end()) return;
    it->second.clear();
}

void PubSub::clearSubscribers() {
    assertUiThread();
    for (auto& subs : _subscribers | std::views::values) {
        subs.clear();
    }
}

// the caller gives us the message, which will be automatically destroyed on completion
// we just pass it through here
void PubSub::publish(Message& msg) {
    assertUiThread();
    auto it = _subscribers.find(msg.id());
    if (it == _subscribers.end()) return;
    // copy list - if a subscriber unsubscribes itself (or another list entry) during
    // handleMessage, std::list::remove erases the node the range-for's iterator is
    // pointing at, invalidating it and causing undefined behaviour.
    // This copy only protects the list itself from that mutation - it does NOT protect
    // against a subscriber pointer going dangling: if an earlier handler in this same
    // publish() destroys another subscriber synchronously, the later call through this
    // copy is a use-after-free. Subscribers must defer their own destruction (e.g. Qt's
    // deleteLater()) rather than deleting themselves/each other directly from handleMessage.
    auto subscriberCopy = it->second;
    for (auto* h : subscriberCopy) h->handleMessage(msg);
}

}  // namespace dtp
