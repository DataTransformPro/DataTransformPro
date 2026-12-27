// Linux uses stduuid's random generator instead, so it doesn't need libuuid (uuid-dev)
#ifndef DTP_LINUX
#define UUID_SYSTEM_GENERATOR
#endif
#include "Id.h"
#include "math/Hash.h"
#include "math/Math.h"
#include "math/Rand.h"
#include "uuid.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

#ifdef DTP_LINUX
#include <algorithm>
#include <array>
#include <functional>
#include <random>
#endif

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

#ifdef DTP_LINUX
/**
 * Per-thread v4 UUID generator; its engine is seeded with its full state from std::random_device
 */
static uuids::uuid_random_generator& randomUuidGenerator() {
    thread_local std::mt19937 engine = [] {
        std::random_device device;
        std::array<std::mt19937::result_type, std::mt19937::state_size> seedData{};
        std::ranges::generate(seedData, std::ref(device));
        std::seed_seq seq(seedData.begin(), seedData.end());
        return std::mt19937(seq);
    }();
    thread_local uuids::uuid_random_generator generator{engine};
    return generator;
}
#endif

std::string generateUuid() {
#ifdef DTP_LINUX
    const auto id = randomUuidGenerator()();
#else
    const auto id = uuids::uuid_system_generator{}();
#endif
    if (!id.is_nil()) return uuids::to_string(id);
    logger->error("Failed to generate UUID, generating a simpler random id base on 64 bit random integer");
    return std::to_string(randomSize64(DTP_SIZE64_MAX));
}

}  // namespace dtp
