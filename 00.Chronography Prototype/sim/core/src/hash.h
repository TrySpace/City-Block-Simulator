// FNV-1a style hashing, for checksums and for comparing what happened.
#pragma once

#include <cstdint>

#include "sim/types.h"

namespace sim {

inline constexpr std::uint64_t kHashStart = 0xCBF29CE484222325ULL;

// Mixes one 32-bit value into a hash.
inline std::uint64_t mix(std::uint64_t hash, std::uint32_t value) {
    return (hash ^ value) * 0x100000001B3ULL;
}

inline std::uint64_t mix(std::uint64_t hash, const Vec3i& p) {
    hash = mix(hash, static_cast<std::uint32_t>(p.x));
    hash = mix(hash, static_cast<std::uint32_t>(p.y));
    return mix(hash, static_cast<std::uint32_t>(p.z));
}

}  // namespace sim
