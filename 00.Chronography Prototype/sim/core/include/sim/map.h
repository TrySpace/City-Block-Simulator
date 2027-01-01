// A predefined map: what stands where. Read from data/maps/*.json; coordinates there are in
// metres from the top left corner. A world without a map is open ground with random places.
#pragma once

#include <algorithm>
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
    std::uint8_t floors = 0;  // a building that can be entered, with this many floors
    std::uint8_t level = 0;   // stairs and lifts: the floor the first point is on
    std::string name;         // a given name (of a company); made up if empty
};

inline constexpr std::int32_t kFloorHeight = 3'000;  // mm
inline constexpr std::uint8_t kMaxFloors = 6;
inline constexpr std::int32_t kWall = 400;       // thickness of an enterable building's walls, mm
inline constexpr std::int32_t kDoorWidth = 2'400;  // gaps in the middle of its north and south walls

// The floor a height is on.
constexpr int floorOf(const Vec3i& p) { return (p.z + kFloorHeight / 2) / kFloorHeight; }

struct MapData {
    std::string name;
    std::int32_t sizeMetres = 100;
    std::uint32_t entities = 200;  // how many the map was laid out for
    std::vector<MapThing> things;

    int floors() const {  // how many there are to look at
        int most = 1;
        for (const MapThing& thing : things) most = std::max<int>(most, thing.floors);
        return most;
    }
};

class Taxonomy;
// A map thrown together from the seed, without rhyme or reason, to try the path finding on.
inline constexpr std::uint32_t kRandomMap = 1000;  // SimConfig::map for it
MapData randomMap(const Taxonomy& types, std::uint64_t seed, std::int32_t sizeMetres);

}  // namespace sim
