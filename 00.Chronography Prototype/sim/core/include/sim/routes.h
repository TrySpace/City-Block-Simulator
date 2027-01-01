// Route generation, route sampling and integer geometry.
#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "sim/types.h"

namespace sim {

// Appends the planned route of entity `id` to `out` and returns what kind of entity it is.
// The route starts at tick 0, ends at tick loopSeconds * kTicksPerSecond on the same
// position (so the loop closes without a jump), and has strictly increasing ticks.
// It depends only on the seed, map size, loop length and id, not on how many entities exist.
EntityKind appendRoute(const SimConfig& config, std::uint32_t id, std::vector<Waypoint>& out);

// Index of the waypoint that starts the segment containing `tick` (binary search).
// `route` must be a complete route with at least two waypoints.
std::uint32_t segmentAt(std::span<const Waypoint> route, std::uint32_t tick);

// Integer square root, rounded down.
std::uint64_t isqrt(std::uint64_t value);

// Straight-line distance in millimetres on the map plane, rounded down.
std::int64_t distance(const Vec3i& a, const Vec3i& b);

// Position on the straight line from `from` to `to` at `tick`, in integer maths.
// `tick` must lie within [from.tick, to.tick] and from.tick < to.tick.
inline Vec3i tween(const Waypoint& from, const Waypoint& to, std::uint32_t tick) {
    const std::int64_t done = tick - from.tick;
    const std::int64_t total = to.tick - from.tick;
    const auto axis = [&](std::int32_t a, std::int32_t b) {
        return static_cast<std::int32_t>(a + (static_cast<std::int64_t>(b) - a) * done / total);
    };
    return {axis(from.position.x, to.position.x), axis(from.position.y, to.position.y),
            axis(from.position.z, to.position.z)};
}

}  // namespace sim
