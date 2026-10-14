#ifndef DTP_ID_H
#define DTP_ID_H

#include <string>

#include "Global.h"

namespace dtp {

typedef std::string Id;

inline constexpr Id BAD_ID = "BAD_ID";

inline constexpr Id NO_ID = "_";

// Random "<prefix>-<32-bit number>" id (or just the number if prefix is empty). Not
// guaranteed unique - collisions are unlikely but possible across ~4 billion values.
// randseed > 0 reseeds the calling thread's shared random engine (see math/Rand.h
// seedRandom()) before generating the id - this also affects any later randomSize32()/
// randomProbability() calls made on that thread. Only pass a nonzero randseed for
// deterministic output (e.g. in tests); leave it 0 for normal id generation.
Id generateId(const char* prefix, unsigned randseed = 0);

// Deterministic crc32 of value: same input always gives the same id, but distinct inputs
// may collide. Use for debugging/diagnostics only, never as an identity.
size32 generateSimpleId(const std::string& value);

// Random RFC 4122 UUID string - effectively unique. Falls back to a random 64-bit number
// (logged as an error) if the system generator fails.
std::string generateUuid();

}  // namespace dtp

#endif
