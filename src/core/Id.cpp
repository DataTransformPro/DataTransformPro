#define UUID_SYSTEM_GENERATOR
#include "Id.h"
#include "math/Hash.h"
#include "math/Math.h"
#include "math/Rand.h"
#include "uuid.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("Id", LOG_FILE());

Id generateId(const char* prefix, unsigned randseed) {
    if (randseed > 0) seedRandom(randseed);
    if (prefix == nullptr || *prefix == '\0') return std::to_string(randomSize32(DTP_SIZE32_MAX));

    const auto suffix = randomSize32(DTP_SIZE32_MAX);
    return std::string(prefix) + "-" + std::to_string(suffix);
}

/**
 * May not be unique, but used for debugging only, not as an identity
 * @return crc32 of value - deterministic, collisions possible
 */
size32 generateSimpleId(const std::string& value) {
    return crc32(value);
}

std::string generateUuid() {
    const auto id = uuids::uuid_system_generator{}();
    if (!id.is_nil()) return uuids::to_string(id);
    logger->error("Failed to generate UUID, generating a simpler random id base on 64 bit random integer");
    return std::to_string(randomSize64(DTP_SIZE64_MAX));
}

}  // namespace dtp
