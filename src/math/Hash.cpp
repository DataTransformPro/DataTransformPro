#include "Hash.h"

#include <string_view>
#include <boost/crc.hpp>

namespace dtp {

size32 generateHash(std::string_view s) {
    size32 hash = static_cast<size32>(s.size());
    for (const char c : s) {
        // unsigned char so the hash does not depend on whether plain char is signed on this platform
        hash = hash * 31 + static_cast<unsigned char>(c);
    }
    return hash;
}

size32 crc32(std::string_view bytes) {
    boost::crc_32_type crc;
    crc.process_bytes(bytes.data(), bytes.size());
    return crc.checksum();
}

size64 crc64(std::string_view bytes) {
    boost::crc_optimal<64,                     // Bits
                       0x42F0E1EBA9EA3693ULL,  // Truncated Polynomial
                       0xFFFFFFFFFFFFFFFFULL,  // Initial Remainder
                       0xFFFFFFFFFFFFFFFFULL,  // Final XOR Value
                       true,                   // Reflect Input
                       true                    // Reflect Remainder
                       >
        crc;
    crc.process_bytes(bytes.data(), bytes.size());
    return crc.checksum();
}

}  // namespace dtp
