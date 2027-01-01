#include <algorithm>

#include "sim/map.h"
#include "sim/random.h"
#include "sim/taxonomy.h"

namespace sim {

MapData randomMap(const Taxonomy& types, std::uint64_t seed, std::int32_t sizeMetres) {
    Random random(seed ^ 0x4D4150ULL);
    MapData map;
    map.name = "Random layout";
    map.sizeMetres = std::clamp(sizeMetres, 20, 500);
    const std::int32_t edge = map.sizeMetres * 1000;
    const auto place = [&] {
        const std::int32_t x = random.between(0, edge);
        const std::int32_t y = random.between(0, edge);
        return Vec3i{x, y, 0};
    };
    // How many of a sort, by the area of the map.
    const auto many = [&](std::int32_t squareMetresEach) {
        return std::min(600, std::max(1, map.sizeMetres * map.sizeMetres / squareMetresEach));
    };
    const auto add = [&](const char* type, Shape shape, int count, auto&& shapeIt) {
        const std::uint8_t number = types.find(type);
        if (number == kNoType) return;  // these types do not have it
        for (int n = 0; n < count; ++n) {
            MapThing thing;
            thing.type = number;
            thing.shape = shape;
            thing.at = place();
            shapeIt(thing);
            map.things.push_back(std::move(thing));
        }
    };
    const auto box = [&](std::int32_t least, std::int32_t most) {
        return [&random, least, most](MapThing& thing) {
            const std::int32_t w = random.between(least, most);
            const std::int32_t h = random.between(least, most);
            thing.half = {w / 2, h / 2, 0};
        };
    };
    const auto circle = [&](std::int32_t least, std::int32_t most) {
        return [&random, least, most](MapThing& thing) { thing.radius = random.between(least, most); };
    };
    const auto line = [&](std::int32_t reach, std::int32_t width) {
        return [&random, reach, width, edge](MapThing& thing) {
            const std::int32_t dx = random.between(-reach, reach);
            const std::int32_t dy = random.between(-reach, reach);
            thing.points = {thing.at, {std::clamp(thing.at.x + dx, 0, edge), std::clamp(thing.at.y + dy, 0, edge), 0}};
            thing.radius = width / 2;
        };
    };

    add("road", Shape::Line, many(3000), line(edge, 5000));
    add("house", Shape::Box, many(350), [&](MapThing& thing) {
        box(3'000, 8'000)(thing);
        thing.residents = static_cast<std::uint32_t>(random.between(1, 8));
    });
    add("skyscraper", Shape::Box, many(20000), [&](MapThing& thing) {
        box(6'000, 10'000)(thing);
        thing.residents = static_cast<std::uint32_t>(random.between(50, 200));
    });
    for (const char* type : {"hospital", "clinic", "shop", "supermarket", "cafe", "office", "factory", "school"}) {
        add(type, Shape::Box, many(8000), box(5'000, 14'000));
    }
    add("park", Shape::Box, many(6000), box(6'000, 16'000));
    add("fence", Shape::Line, many(300), line(9'000, 300));
    add("water", Shape::Circle, many(5000), circle(1'500, 5'000));
    add("hill", Shape::Circle, many(1800), circle(1'500, 5'000));
    add("tree", Shape::Circle, many(150), circle(300, 900));
    add("lamppost", Shape::Circle, many(600), circle(150, 250));
    return map;
}

}  // namespace sim
