#include "sim/routes.h"

#include <algorithm>

#include "sim/random.h"

namespace sim {
namespace {

// Ticks needed to travel from a to b at the given speed, rounded up, at least 1.
std::uint32_t travelTicks(const Vec3i& a, const Vec3i& b, std::int32_t millimetresPerTick) {
    const std::int64_t speed = millimetresPerTick;
    return static_cast<std::uint32_t>(std::max<std::int64_t>(1, (distance(a, b) + speed - 1) / speed));
}

// How a kind of walker moves about.
struct Gait {
    std::int32_t slowest, fastest;  // mm per tick
    std::int32_t reach;             // longest step per axis, mm
    std::int32_t longestPause;      // ticks
};

// NPCs walk 0.8 to 2.0 m/s; creatures dart 0.5 to 3.0 m/s in short hops.
constexpr Gait kNpcGait{27, 66, 25'000, 5 * kTicksPerSecond};
// Most NPCs travel: 1.2 to 2.4 m/s between places anywhere on the map, with short stops.
// The top speed stays below the 3 m/s they run at to catch up with their plan.
constexpr Gait kTravellerGait{40, 80, 0, 2 * kTicksPerSecond};
constexpr Gait kCreatureGait{17, 100, 10'000, 2 * kTicksPerSecond};

// Walkers live their loop in chapters of this length, each starting and ending at home. A
// longer loop adds chapters and leaves the earlier ones as they were.
constexpr std::uint32_t kChapterTicks = 60 * kTicksPerSecond;

// Wander from point to point while there is still time to walk back home afterwards.
void wander(Random& random, const Gait& gait, std::int32_t mapSize, std::uint32_t loopTicks,
            const Vec3i& home, std::vector<Waypoint>& out) {
    const std::int32_t speed = random.between(gait.slowest, gait.fastest);
    // Shorter steps for short loops, so that walks still fit.
    const auto reach = static_cast<std::int32_t>(
        std::min<std::int64_t>(gait.reach, static_cast<std::int64_t>(speed) * loopTicks / 3));
    std::uint32_t tick = 0;
    Vec3i here = home;
    while (tick < loopTicks) {
        const Vec3i next{std::clamp(here.x + random.between(-reach, reach), 0, mapSize),
                         std::clamp(here.y + random.between(-reach, reach), 0, mapSize), 0};
        const std::uint32_t arrive = tick + travelTicks(here, next, speed);
        if (arrive + travelTicks(next, home, speed) > loopTicks) break;
        out.push_back({arrive, next});
        tick = arrive;
        here = next;

        // Sometimes stand still (two waypoints on one spot).
        const auto pause = static_cast<std::uint32_t>(random.between(0, gait.longestPause));
        if (random.between(0, 1) == 1 && pause > 0 && tick + pause + travelTicks(here, home, speed) <= loopTicks) {
            tick += pause;
            out.push_back({tick, here});
        }
    }
    if (here != home) out.push_back({tick + travelTicks(here, home, speed), home});
}

// Walk from place to place across the whole map, getting home by the end of the loop.
void travel(Random& random, const Gait& gait, std::int32_t mapSize, std::uint32_t loopTicks,
            const Vec3i& home, std::vector<Waypoint>& out) {
    const std::int32_t speed = random.between(gait.slowest, gait.fastest);
    std::uint32_t tick = 0;
    Vec3i here = home;
    while (tick < loopTicks) {
        Vec3i next{random.between(0, mapSize), random.between(0, mapSize), 0};
        // Too far to get home from: head that way, but not so far.
        std::uint32_t arrive = 0;
        bool fits = false;
        for (int attempt = 0; attempt < 5 && !fits; ++attempt) {
            arrive = tick + travelTicks(here, next, speed);
            fits = next != here && arrive + travelTicks(next, home, speed) <= loopTicks;
            if (!fits) next = {(next.x + home.x) / 2, (next.y + home.y) / 2, 0};
        }
        if (!fits) break;
        out.push_back({arrive, next});
        tick = arrive;
        here = next;

        const auto pause = static_cast<std::uint32_t>(random.between(0, gait.longestPause));
        if (random.between(0, 1) == 1 && pause > 0 && tick + pause + travelTicks(here, home, speed) <= loopTicks) {
            tick += pause;
            out.push_back({tick, here});
        }
    }
    if (here != home) out.push_back({tick + travelTicks(here, home, speed), home});
}

// Roll to a far end and back along one axis, as often as whole round trips fit.
void roll(Random& random, std::int32_t mapSize, std::uint32_t loopTicks, const Vec3i& home,
          std::vector<Waypoint>& out) {
    const std::int32_t speed = random.between(33, 100);  // 1 to 3 m/s
    const std::int32_t length = random.between(3'000, 12'000);
    Vec3i end = home;
    std::int32_t& axis = random.between(0, 1) == 0 ? end.x : end.y;
    axis = axis + length <= mapSize ? axis + length : std::max(0, axis - length);
    const std::uint32_t oneWay = travelTicks(home, end, speed);
    for (std::uint32_t tick = 0; tick + 2 * oneWay <= loopTicks; tick += 2 * oneWay) {
        out.push_back({tick + oneWay, end});
        out.push_back({tick + 2 * oneWay, home});
    }
}

// Fills the loop with chapters of walking.
template <typename Walk>
void chapters(Walk walk, Random& random, const Gait& gait, std::int32_t mapSize, std::uint32_t loopTicks,
              const Vec3i& home, std::vector<Waypoint>& out) {
    std::vector<Waypoint> part;
    for (std::uint32_t start = 0; start < loopTicks; start += kChapterTicks) {
        const std::uint32_t length = std::min(kChapterTicks, loopTicks - start);
        part.clear();
        walk(random, gait, mapSize, length, home, part);
        for (const Waypoint& w : part) out.push_back({start + w.tick, w.position});
        // Wait at home for the next chapter to begin.
        if (start + length < loopTicks && out.back().tick < start + length) out.push_back({start + length, home});
    }
}

}  // namespace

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

std::int64_t distance(const Vec3i& a, const Vec3i& b) {
    const std::int64_t dx = static_cast<std::int64_t>(b.x) - a.x;
    const std::int64_t dy = static_cast<std::int64_t>(b.y) - a.y;
    return static_cast<std::int64_t>(isqrt(static_cast<std::uint64_t>(dx * dx + dy * dy)));
}

EntityKind appendRoute(const SimConfig& config, std::uint32_t id, std::vector<Waypoint>& out) {
    // Each entity gets its own random stream, so changing the entity count keeps routes.
    Random random(Random(config.seed).next() ^ (static_cast<std::uint64_t>(id) + 1) * 0xD1342543DE82EF95ULL);

    const std::uint32_t loopTicks = config.loopSeconds * kTicksPerSecond;
    const std::int32_t mapSize = config.mapSizeMetres * 1000;
    const Vec3i home{random.between(0, mapSize), random.between(0, mapSize), 0};

    const std::int32_t roll100 = random.between(0, 99);
    const EntityKind kind = roll100 < 60   ? EntityKind::Npc
                            : roll100 < 80 ? EntityKind::Creature
                            : roll100 < 95 ? EntityKind::StaticObject
                                           : EntityKind::RollingObject;

    out.push_back({0, home});
    switch (kind) {
        case EntityKind::Npc: {
            // One in ten stays in one place all loop, one in ten potters about near home.
            const std::int32_t habit = random.between(0, 99);
            if (habit >= 20) chapters(travel, random, kTravellerGait, mapSize, loopTicks, home, out);
            else if (habit >= 10) chapters(wander, random, kNpcGait, mapSize, loopTicks, home, out);
            break;
        }
        case EntityKind::Creature: chapters(wander, random, kCreatureGait, mapSize, loopTicks, home, out); break;
        case EntityKind::RollingObject: roll(random, mapSize, loopTicks, home, out); break;
        case EntityKind::StaticObject: break;
    }
    if (out.back().tick < loopTicks) out.push_back({loopTicks, home});
    return kind;
}

std::uint32_t segmentAt(std::span<const Waypoint> route, std::uint32_t tick) {
    const auto after = std::upper_bound(route.begin(), route.end(), tick,
        [](std::uint32_t value, const Waypoint& waypoint) { return value < waypoint.tick; });
    const auto index = static_cast<std::uint32_t>(after - route.begin());
    // The last tick belongs to the final segment.
    return std::min(index - 1, static_cast<std::uint32_t>(route.size()) - 2);
}

}  // namespace sim
