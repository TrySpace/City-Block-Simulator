// A predefined map: what stands where. Read from data/maps/*.json; coordinates there are in
// metres from the top left corner. A world without a map is open ground with random places.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "sim/types.h"

namespace sim {

enum class Shape : std::uint8_t { Box, Circle, Line };

struct MapThing {
    std::uint8_t type = 0;  // number in the Taxonomy
    Shape shape = Shape::Box;
    Vec3i at;               // centre of a box or circle
    Vec3i half;             // box: half width and half height
    std::int32_t radius = 0;  // circle: radius; line: half its width
    std::vector<Vec3i> points;  // line
    std::uint32_t residents = 0;  // homes: how many people live here, relative to other homes
};

struct MapData {
    std::string name;
    std::int32_t sizeMetres = 100;
    std::uint32_t entities = 200;  // how many the map was laid out for
    std::vector<MapThing> things;
};

}  // namespace sim
