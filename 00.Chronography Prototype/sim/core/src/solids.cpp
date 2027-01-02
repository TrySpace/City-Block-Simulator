#include "sim/solids.h"

#include <algorithm>
#include <cstdlib>

namespace sim {
namespace {

constexpr std::int32_t kBucket = 8'000;    // mm along the edge of one
constexpr std::int32_t kWidest = 1'000;    // the largest margin asked about
constexpr std::int32_t kShell = 300;       // thickness of a building's walls
constexpr std::int32_t kDoorway = 2'000;   // and the width of its doorways

}  // namespace

bool Solids::Solid::reaches(const Vec3i& p, std::int32_t margin) const {
    if (box) return std::abs(p.x - a.x) <= b.x + margin && std::abs(p.y - a.y) <= b.y + margin;
    const std::int64_t dx = b.x - a.x, dy = b.y - a.y, px = p.x - a.x, py = p.y - a.y;
    const std::int64_t length = dx * dx + dy * dy;
    const std::int64_t along = length ? std::clamp<std::int64_t>(px * dx + py * dy, 0, length) : 0;
    const std::int64_t x = length ? px - dx * along / length : px, y = length ? py - dy * along / length : py;
    const std::int64_t reach = half + margin;
    return x * x + y * y <= reach * reach;
}

Solids::Solids(const MapData& map, const Taxonomy& types) {
    side_ = map.sizeMetres * 1000 / kBucket + 1;
    buckets_.resize(static_cast<std::size_t>(side_) * side_);
    for (const MapThing& thing : map.things) {
        const TypeInfo& type = types[thing.type];
        const auto floor = static_cast<std::int8_t>(thing.level);
        if (thing.floors > 0) {  // a building to go into: its walls, with doorways north and south
            const std::int32_t x = thing.at.x, y = thing.at.y, hx = thing.half.x, hy = thing.half.y;
            const auto wall = [&](int level, std::int32_t x0, std::int32_t y0, std::int32_t x1, std::int32_t y1) {
                add({{x0, y0, 0}, {x1, y1, 0}, kShell / 2, static_cast<std::int8_t>(level)});
            };
            for (int level = 0; level < thing.floors; ++level) {
                wall(level, x - hx, y - hy, x - hx, y + hy);
                wall(level, x + hx, y - hy, x + hx, y + hy);
                for (const std::int32_t side : {y - hy, y + hy}) {
                    if (level > 0) {
                        wall(level, x - hx, side, x + hx, side);
                    } else {
                        wall(level, x - hx, side, x - kDoorway / 2, side);
                        wall(level, x + kDoorway / 2, side, x + hx, side);
                    }
                }
            }
            continue;
        }
        if (!type.solid && !type.over) continue;
        Solid solid;
        solid.floor = floor;
        solid.water = type.layer == 1;  // layer 1 is water
        solid.bridge = type.over;
        if (thing.shape == Shape::Box) {
            solid.box = true;
            solid.a = thing.at;
            solid.b = thing.half;
            add(solid);
        } else if (thing.shape == Shape::Circle) {
            solid.a = solid.b = thing.at;
            solid.half = thing.radius;
            add(solid);
        } else {
            solid.half = thing.radius;
            for (std::size_t n = 1; n < thing.points.size(); ++n) {
                solid.a = thing.points[n - 1];
                solid.b = thing.points[n];
                add(solid);
            }
        }
    }
}

// Into every bucket it could be near a point of.
void Solids::add(const Solid& solid) {
    const std::int32_t reach = solid.half + kWidest;
    const Vec3i low = solid.box ? Vec3i{solid.a.x - solid.b.x, solid.a.y - solid.b.y, 0}
                                : Vec3i{std::min(solid.a.x, solid.b.x), std::min(solid.a.y, solid.b.y), 0};
    const Vec3i high = solid.box ? Vec3i{solid.a.x + solid.b.x, solid.a.y + solid.b.y, 0}
                                 : Vec3i{std::max(solid.a.x, solid.b.x), std::max(solid.a.y, solid.b.y), 0};
    const auto bucket = [&](std::int32_t v) { return std::clamp(v / kBucket, 0, side_ - 1); };
    for (std::int32_t y = bucket(low.y - reach); y <= bucket(high.y + reach); ++y) {
        for (std::int32_t x = bucket(low.x - reach); x <= bucket(high.x + reach); ++x) {
            buckets_[static_cast<std::size_t>(y) * side_ + x].push_back(solid);
        }
    }
}

bool Solids::at(const Vec3i& p, std::int32_t margin) const {
    const auto bucket = [&](std::int32_t v) { return std::clamp(v / kBucket, 0, side_ - 1); };
    const int floor = floorOf(p);
    bool wet = false, bridged = false;
    for (const Solid& solid : buckets_[static_cast<std::size_t>(bucket(p.y)) * side_ + bucket(p.x)]) {
        if (solid.floor != floor) continue;
        if (solid.bridge) {
            bridged = bridged || solid.reaches(p, 0);
        } else if (solid.reaches(p, margin)) {
            if (!solid.water) return true;
            wet = true;
        }
    }
    return wet && !bridged;
}

}  // namespace sim
