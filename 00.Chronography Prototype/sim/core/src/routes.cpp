#include "sim/routes.h"

#include <algorithm>

#include "sim/random.h"

namespace sim {
namespace {

// Integer square root, rounded down (bit-by-bit method; no floating point).
std::uint64_t isqrt(std::uint64_t value) {
    std::uint64_t result = 0;
    std::uint64_t bit = 1ULL << 62;
    while (bit > value) bit >>= 2;
    while (bit != 0) {
        if (value >= result + bit) {
            value -= result + bit;
            result = (result >> 1) + bit;
        } else {
            result >>= 1;
        }
        bit >>= 2;
    }
    return result;
}

// Ticks needed to walk from a to b at the given speed, rounded up, at least 1.
std::uint32_t travelTicks(const Vec3i& a, const Vec3i& b, std::int32_t millimetresPerTick) {
    const std::int64_t dx = static_cast<std::int64_t>(b.x) - a.x;
    const std::int64_t dy = static_cast<std::int64_t>(b.y) - a.y;
    const std::uint64_t distance = isqrt(static_cast<std::uint64_t>(dx * dx + dy * dy));
    const auto speed = static_cast<std::uint64_t>(millimetresPerTick);
    return static_cast<std::uint32_t>(std::max<std::uint64_t>(1, (distance + speed - 1) / speed));
}

}  // namespace

void appendRoute(const SimConfig& config, std::uint32_t id, std::vector<Waypoint>& out) {
    // Each entity gets its own random stream, so changing the entity count keeps routes.
    Random random(Random(config.seed).next() ^ (static_cast<std::uint64_t>(id) + 1) * 0xD1342543DE82EF95ULL);

    const std::uint32_t loopTicks = config.loopSeconds * kTicksPerSecond;
    const std::int32_t mapSize = config.mapSizeMetres * 1000;
    const Vec3i home{random.between(0, mapSize), random.between(0, mapSize), 0};
    const std::int32_t speed = random.between(27, 66);  // 0.8 to 2.0 metres per second
    const bool staysPut = random.between(0, 99) < 15;

    out.push_back({0, home});
    std::uint32_t tick = 0;
    Vec3i here = home;

    // Wander from point to point while there is still time to walk back home afterwards.
    while (!staysPut && tick < loopTicks) {
        // Longest step per axis: 25 m, shortened for short loops so that walks still fit.
        const auto reach = static_cast<std::int32_t>(
            std::min<std::int64_t>(25'000, static_cast<std::int64_t>(speed) * loopTicks / 3));
        const Vec3i next{std::clamp(here.x + random.between(-reach, reach), 0, mapSize),
                         std::clamp(here.y + random.between(-reach, reach), 0, mapSize), 0};
        const std::uint32_t arrive = tick + travelTicks(here, next, speed);
        if (arrive + travelTicks(next, home, speed) > loopTicks) break;
        out.push_back({arrive, next});
        tick = arrive;
        here = next;

        // Sometimes stand still for up to five seconds (two waypoints on one spot).
        const auto pause = static_cast<std::uint32_t>(random.between(0, 5 * kTicksPerSecond));
        if (random.between(0, 1) == 1 && pause > 0 && tick + pause + travelTicks(here, home, speed) <= loopTicks) {
            tick += pause;
            out.push_back({tick, here});
        }
    }

    if (here != home) {
        tick += travelTicks(here, home, speed);
        out.push_back({tick, home});
    }
    if (tick < loopTicks) out.push_back({loopTicks, home});
}

std::uint32_t segmentAt(std::span<const Waypoint> route, std::uint32_t tick) {
    const auto after = std::upper_bound(route.begin(), route.end(), tick,
        [](std::uint32_t value, const Waypoint& waypoint) { return value < waypoint.tick; });
    const auto index = static_cast<std::uint32_t>(after - route.begin());
    // The last tick belongs to the final segment.
    return std::min(index - 1, static_cast<std::uint32_t>(route.size()) - 2);
}

}  // namespace sim
