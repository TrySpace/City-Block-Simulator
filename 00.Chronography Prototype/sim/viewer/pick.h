// Finding the entity under the mouse. Kept free of SDL so it can be tested.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "sim/types.h"

namespace viewer {

// Index of the entity nearest to (x, y) in millimetres, if any is within `radius`.
inline std::optional<std::size_t> pickEntity(std::span<const sim::Vec3i> positions,
                                             std::int64_t x, std::int64_t y, std::int64_t radius) {
    std::optional<std::size_t> best;
    std::int64_t bestSquared = radius * radius;
    for (std::size_t i = 0; i < positions.size(); ++i) {
        const std::int64_t dx = positions[i].x - x, dy = positions[i].y - y;
        const std::int64_t squared = dx * dx + dy * dy;
        if (squared <= bestSquared) {
            best = i;
            bestSquared = squared;
        }
    }
    return best;
}

}  // namespace viewer
