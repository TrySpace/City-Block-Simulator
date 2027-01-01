#include "sim/taxonomy.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include <nlohmann/json.hpp>

#include "builtin_maps.h"   // generated from data/maps by CMake
#include "builtin_types.h"  // generated from data/types.json by CMake

namespace sim {
namespace {

using nlohmann::json;

template <std::size_t Size>
int indexIn(const char* const (&names)[Size], const std::string& name) {
    for (std::size_t i = 0; i < Size; ++i) {
        if (name == names[i]) return static_cast<int>(i);
    }
    return -1;
}

// FNV-1a over a text, ignoring carriage returns so that line endings do not matter.
void mixIn(std::uint64_t& hash, std::string_view text) {
    for (const char c : text) {
        if (c != '\r') hash = (hash ^ static_cast<unsigned char>(c)) * 0x100000001B3ULL;
    }
}

// Metres in a file to millimetres.
std::int32_t millimetres(const json& metres) {
    return static_cast<std::int32_t>(std::llround(std::clamp(metres.get<double>(), -1.0, 100'000.0) * 1000.0));
}
Vec3i point(const json& pair) { return {millimetres(pair.at(0)), millimetres(pair.at(1)), 0}; }

}  // namespace

bool Taxonomy::addMap(std::string_view text, std::string& error) {
    try {
        const json file = json::parse(text);
        MapData map;
        map.name = file.at("name").get<std::string>();
        map.sizeMetres = std::clamp(file.at("size").get<std::int32_t>(), kMinMapMetres, 2000);
        map.entities = std::clamp(file.value("entities", 200u), kMinEntities, kMaxEntities);
        for (const json& entry : file.at("things")) {
            MapThing thing;
            const std::string id = entry.at("type").get<std::string>();
            thing.type = find(id);
            if (thing.type == kNoType) {
                error = "map \"" + map.name + "\": no type \"" + id + "\"";
                return false;
            }
            thing.residents = std::min(entry.value("residents", 0u), 100'000u);
            thing.name = entry.value("name", std::string());
            thing.floors = static_cast<std::uint8_t>(std::min(entry.value("floors", 0u), std::uint32_t{kMaxFloors}));
            thing.level = static_cast<std::uint8_t>(std::min(entry.value("level", 0u), std::uint32_t{kMaxFloors - 2}));
            if (entry.contains("line")) {
                thing.shape = Shape::Line;
                for (const json& pair : entry.at("line")) thing.points.push_back(point(pair));
                if (thing.points.size() < 2) {
                    error = "map \"" + map.name + "\": a line needs two points";
                    return false;
                }
                thing.at = thing.points.front();
                thing.radius = entry.contains("width") ? millimetres(entry.at("width")) / 2 : 200;
            } else {
                thing.at = point(entry.at("at"));
                if (entry.contains("radius")) {
                    thing.shape = Shape::Circle;
                    thing.radius = millimetres(entry.at("radius"));
                } else {
                    const Vec3i size = point(entry.at("box"));
                    thing.half = {size.x / 2, size.y / 2, 0};
                }
            }
            map.things.push_back(std::move(thing));
        }
        maps_.push_back(std::move(map));
    } catch (const json::exception& problem) {
        error = problem.what();
        return false;
    }
    mixIn(hash_, text);
    return true;
}

std::shared_ptr<const Taxonomy> Taxonomy::parse(std::string_view text, std::string& error) {
    static constexpr const char* kKinds[] = {"npc", "creature", "static", "moving"};
    static constexpr const char* kMovements[] = {"none", "wander", "roll", "drive", "lift"};
    static constexpr const char* kRoles[] = {"none", "home", "work", "study", "shop", "leisure", "hospital", "clinic"};
    static constexpr const char* kDay[] = {"home", "work", "study", "shop", "free"};
    auto result = std::make_shared<Taxonomy>();
    result->hash_ = 0xCBF29CE484222325ULL;
    mixIn(result->hash_, text);
    try {
        const json file = json::parse(text);
        for (const json& entry : file.at("types")) {
            TypeInfo type;
            const std::string id = entry.at("id").get<std::string>();
            if (result->find(id) != kNoType) {
                error = "type \"" + id + "\" is listed twice";
                return nullptr;
            }
            if (entry.contains("parent")) {
                const std::uint8_t parent = result->find(entry.at("parent").get<std::string>());
                if (parent == kNoType) {
                    error = "type \"" + id + "\" comes before its parent, or the parent does not exist";
                    return nullptr;
                }
                type = result->types_[parent];  // inherit, then override
                type.parent = parent;
                type.children.clear();
            } else if (!result->types_.empty()) {
                error = "only the first type may be without a parent";
                return nullptr;
            }
            if (result->types_.size() >= kNoType) {
                error = "more than 255 types";
                return nullptr;
            }
            type.id = id;
            type.name = entry.value("name", id);
            type.weight = entry.value("weight", 0u);
            type.count = std::min(entry.value("count", 0u), 1000u);
            const auto flag = [&](const char* key, bool& value) { value = entry.value(key, value); };
            flag("living", type.living);
            flag("phones", type.phones);
            flag("grieves", type.grieves);
            flag("medical", type.medical);
            flag("atHome", type.atHome);
            flag("solid", type.solid);
            flag("paved", type.paved);
            flag("fixed", type.fixed);
            flag("climb", type.climb);
            const auto named = [&](const char* key, const auto& names, auto& value) {
                if (!entry.contains(key)) return true;
                const int index = indexIn(names, entry.at(key).get<std::string>());
                if (index < 0) {
                    error = "type \"" + id + "\": unknown " + key;
                    return false;
                }
                value = static_cast<std::remove_reference_t<decltype(value)>>(index);
                return true;
            };
            if (entry.contains("kind")) type.simulated = true;
            if (!named("kind", kKinds, type.kind) || !named("movement", kMovements, type.movement) ||
                !named("role", kRoles, type.role)) {
                return nullptr;
            }
            if (entry.contains("colour")) {
                for (std::size_t c = 0; c < 3; ++c) type.colour[c] = entry.at("colour").at(c).get<std::uint8_t>();
            }
            if (entry.contains("speed")) {
                type.slowest = std::clamp(entry.at("speed").at(0).get<std::int32_t>(), 1, 2000);
                type.fastest = std::clamp(entry.at("speed").at(1).get<std::int32_t>(), type.slowest, 2000);
            }
            type.catchUp = std::clamp(entry.value("catchUp", type.catchUp), 1, 2000);
            if (entry.contains("day")) {
                type.day = {};
                for (const auto& [activity, share] : entry.at("day").items()) {
                    const int index = indexIn(kDay, activity);
                    if (index < 0) {
                        error = "type \"" + id + "\": unknown activity " + activity;
                        return nullptr;
                    }
                    type.day[static_cast<std::size_t>(index)] = share.get<std::uint32_t>();
                }
            }
            if (entry.contains("variants")) type.variants = entry.at("variants").get<std::vector<std::string>>();
            const auto number = static_cast<std::uint8_t>(result->types_.size());
            if (type.parent != kNoType) result->types_[type.parent].children.push_back(number);
            result->types_.push_back(std::move(type));
        }
    } catch (const json::exception& problem) {
        error = problem.what();
        return nullptr;
    }
    if (result->types_.empty()) {
        error = "no types";
        return nullptr;
    }
    // A map that names a type these do not have is left out, with the reason kept.
    for (const char* at = reinterpret_cast<const char*>(kBuiltinMaps); *at; at += std::strlen(at) + 1) {
        result->addMap(at, error);
    }
    return result;
}

std::shared_ptr<const Taxonomy> Taxonomy::builtin() {
    static const std::shared_ptr<const Taxonomy> types = [] {
        std::string error;
        auto parsed = parse({reinterpret_cast<const char*>(kBuiltinTypes), sizeof kBuiltinTypes}, error);
        if (!parsed) std::abort();  // the file in the source tree is broken; the tests catch this
        return parsed;
    }();
    return types;
}

std::uint8_t Taxonomy::find(std::string_view id) const {
    for (std::size_t i = 0; i < types_.size(); ++i) {
        if (types_[i].id == id) return static_cast<std::uint8_t>(i);
    }
    return kNoType;
}

bool Taxonomy::isA(std::uint8_t type, std::uint8_t ancestor) const {
    for (; type != kNoType; type = types_[type].parent) {
        if (type == ancestor) return true;
    }
    return false;
}

std::string_view Taxonomy::variantOf(std::uint8_t type, std::uint32_t id) const {
    const auto& variants = types_[type].variants;
    if (variants.empty()) return {};
    return variants[(id * 0x9E3779B9u >> 16) % variants.size()];
}

}  // namespace sim
