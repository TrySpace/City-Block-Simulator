// What a player, or the body you are in, cannot walk through: the walls, fences, water, trees and
// buildings of a map, kept by where they are. Way-finding has its own, coarser, grid (nav.h); this
// is the exact shape, for those who are steered step by step. Integer maths throughout.
#pragma once

#include <cstdint>
#include <vector>

#include "sim/map.h"
#include "sim/taxonomy.h"

namespace sim {

class Solids {
public:
    Solids(const MapData& map, const Taxonomy& types);

    // Whether `p` is within `margin` of something solid. Water is not, where a bridge crosses it.
    bool at(const Vec3i& p, std::int32_t margin) const;

private:
    struct Solid {
        Vec3i a, b;             // a line from a to b (a disc: both its centre); a box: centre and half size
        std::int32_t half = 0;  // line: half its width; disc: its radius
        std::int8_t floor = 0;
        bool box = false, water = false, bridge = false;

        bool reaches(const Vec3i& p, std::int32_t margin) const;
    };

    void add(const Solid& solid);

    std::int32_t side_ = 1;  // buckets along an edge
    std::vector<std::vector<Solid>> buckets_;
};

}  // namespace sim
