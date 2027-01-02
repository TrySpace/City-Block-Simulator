// The types of everything in the world, as a tree read from data/types.json. A type inherits
// every value from its parent unless it gives its own. The tree is flattened when loaded, so
// the simulation only looks a type up by its number; entities themselves stay plain data.
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "sim/map.h"
#include "sim/types.h"

namespace sim {

inline constexpr std::uint8_t kNoType = 0xFF;  // also the limit: at most 255 types

enum class Movement : std::uint8_t { None = 0, Wander = 1, Roll = 2, Drive = 3, Lift = 4 };

// What a place is for.
enum class Role : std::uint8_t { None = 0, Home, Work, Study, Shop, Leisure, Hospital, Clinic };
inline constexpr int kRoleCount = 8;

struct TypeInfo {
    std::string id, name;
    std::uint8_t parent = kNoType;
    bool simulated = false;  // has a kind: it, or what is under it, can be an entity
    EntityKind kind = EntityKind::StaticObject;
    std::array<std::uint8_t, 3> colour{200, 200, 200};
    bool living = false, phones = false, grieves = false, medical = false, atHome = false;
    bool solid = false, paved = false;
    bool footway = false;  // walkers prefer it, cars keep off
    bool over = false;     // a bridge: carries over what is solid underneath
    std::uint8_t layer = 3;  // of the ground: 0 landscape, 1 water, 2 surfaces, 3 what stands on them
    bool fixed = false;  // an object too heavy or bolted down to be thrown
    bool climb = false;  // stairs or a lift: a way from one floor to the next
    bool possessable = false;  // you can take it over
    std::int32_t slowest = 0, fastest = 0, catchUp = 100;  // mm per tick
    Movement movement = Movement::None;
    Role role = Role::None;
    std::uint32_t weight = 0;  // not inherited
    std::uint32_t count = 0;   // not inherited
    std::array<std::uint32_t, kActivityCount> day{};
    std::vector<std::string> variants;
    std::vector<std::uint8_t> children;
};

class Taxonomy {
public:
    // Reads the text of a types file. Returns nothing and says why if it is not usable.
    static std::shared_ptr<const Taxonomy> parse(std::string_view json, std::string& error);
    // The types built into the program (data/types.json at build time).
    static std::shared_ptr<const Taxonomy> builtin();

    std::size_t size() const { return types_.size(); }
    const TypeInfo& operator[](std::uint8_t type) const { return types_[type]; }
    std::uint8_t find(std::string_view id) const;  // kNoType if there is none
    // True if `type` is `ancestor` or lies under it.
    bool isA(std::uint8_t type, std::uint8_t ancestor) const;
    // Walks down from the entity types, picking by weight. `roll` must return a number in
    // [0, its argument).
    template <typename Roll>
    std::uint8_t pick(Roll roll) const {
        std::uint8_t at = 0;
        for (;;) {
            std::uint32_t total = 0;
            for (const std::uint8_t child : types_[at].children) total += types_[child].weight;
            if (total == 0) return at;
            std::uint32_t left = roll(total);
            for (const std::uint8_t child : types_[at].children) {
                if (left < types_[child].weight) {
                    at = child;
                    break;
                }
                left -= types_[child].weight;
            }
        }
    }
    // The breed or the like of one entity, or empty. Follows from the id, so nothing is stored.
    std::string_view variantOf(std::uint8_t type, std::uint32_t id) const;
    // The maps built into the program, read against these types.
    const std::vector<MapData>& maps() const { return maps_; }
    // The same types with level files read as further maps, after the built-in ones. A file
    // that cannot be used is left out and `error` says why. Levels are no part of hash(): a
    // save is checked against the world its own level makes.
    static std::shared_ptr<const Taxonomy> withLevels(const Taxonomy& base, const std::vector<std::string>& levels,
                                                      std::string& error);
    // Identifies the files these came from, so that a save is not replayed under others.
    std::uint64_t hash() const { return hash_; }

private:
    bool addMap(std::string_view json, std::string& error, bool hashed = true);

    std::vector<TypeInfo> types_;
    std::vector<MapData> maps_;
    std::uint64_t hash_ = 0;
};

}  // namespace sim
