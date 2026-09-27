#ifndef DTP_RAND_H
#define DTP_RAND_H
#include "core/Global.h"

namespace dtp {

double randomProbability();

size32 randomSize32(size32 max);

size64 randomSize64(size64 max);

// Reseeds the calling thread's random engine, shared by randomProbability() and
// randomSize32(). The engine is thread_local, so this only affects calls made from the
// same thread afterwards - call it once per thread that needs deterministic output
// (e.g. in a test's setup).
void seedRandom(unsigned seed);

}  // namespace dtp

#endif
