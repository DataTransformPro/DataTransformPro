#ifndef DTP_ID_H
#define DTP_ID_H

#include <string>

#include "Global.h"

namespace dtp {

typedef std::string Id;

inline constexpr Id BAD_ID = "BAD_ID";

inline constexpr Id NO_ID = "_";

// TODO rationalize these ID generation functions

// randseed > 0 reseeds the calling thread's shared random engine (see math/Rand.h
// seedRandom()) before generating the id - this also affects any later randomSize32()/
// randomProbability() calls made on that thread. Only pass a nonzero randseed for
// deterministic output (e.g. in tests); leave it 0 for normal id generation.
Id generateId(const char* prefix, unsigned randseed = 0);

// not super good - but simple
size32 generateSimpleId(const std::string& value);

std::string generateUuid();

}  // namespace dtp

#endif
