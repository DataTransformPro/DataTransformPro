#include "Rand.h"

#include <random>

namespace dtp {

// thread_local local variables are only constructed once per thread, not once per call.
// The engine is shared between randomProbability()/randomSize32()/randomSize64() (rather than
// each having its own) so a single seedRandom() call on a given thread reseeds all three.
// mt19937_64 explicitly: default_random_engine is implementation-defined, so seeded output would differ per platform
static thread_local std::mt19937_64 re{std::random_device{}()};

double randomProbability() {
    thread_local std::uniform_real_distribution<double> unif(0.0, 1.0);
    return unif(re);
}

size32 randomSize32(size32 max) {
    // unif is constructed once per thread (see comment above), so its [0, max] bound must be
    // reset via param() on every call - otherwise it would silently keep using whatever max
    // was passed on that thread's first-ever call, ignoring max on every later call.
    thread_local std::uniform_int_distribution<size32> unif;
    unif.param(std::uniform_int_distribution<size32>::param_type(0, max));
    return unif(re);
}

size64 randomSize64(size64 max) {
    // unif is constructed once per thread (see comment above), so its [0, max] bound must be
    // reset via param() on every call - otherwise it would silently keep using whatever max
    // was passed on that thread's first-ever call, ignoring max on every later call.
    thread_local std::uniform_int_distribution<size64> unif;
    unif.param(std::uniform_int_distribution<size64>::param_type(0, max));
    return unif(re);
}

void seedRandom(unsigned seed) {
    re.seed(seed);
}

}  // namespace dtp
