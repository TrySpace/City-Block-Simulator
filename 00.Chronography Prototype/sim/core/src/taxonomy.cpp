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

// A share of the loop, 0 to 1, in thousandths.
std::uint16_t share(const json& value) {
    return static_cast<std::uint16_t>(std::llround(std::clamp(value.get<double>(), 0.0, 1.0) * 1000.0));
}

// The people, creatures, objects and events of a level.
bool readCast(const json& file, const Taxonomy& types, MapData& map, std::string& error) {
    const auto fail = [&](const std::string& what) {
        error = "map \"" + map.name + "\": " + what;
        return false;
    };
    const auto thing = [&](const std::string& id) {
        for (std::size_t t = 0; t < map.things.size(); ++t) {
            if (map.things[t].id == id) return static_cast<int>(t);
        }
        return -1;
    };
    // Where someone lives, works or goes has to be a building with a use.
    const auto place = [&](const json& entry, const char* key, int& out) {
        if (!entry.contains(key)) return true;
        const std::string id = entry.at(key).get<std::string>();
        out = thing(id);
        return (out >= 0 && types[map.things[static_cast<std::size_t>(out)].type].role != Role::None) ||
               fail("no building \"" + id + "\"");
    };
    static constexpr const char* kPositions[] = {"ceo", "manager", "specialist", "staff", "assistant"};
    std::vector<const json*> entries;
    for (const char* list : {"people", "creatures", "objects"}) {
        if (!file.contains(list)) continue;
        for (const json& entry : file.at(list)) {
            CastMember member;
            member.name = entry.value("name", std::string());
            const std::string type = entry.at("type").get<std::string>();
            member.type = types.find(type);
            if (member.type == kNoType || !types[member.type].simulated) return fail("no type \"" + type + "\"");
            if (entry.contains("at")) {
                member.at = point(entry.at("at"));
                member.at->z = std::clamp(entry.value("level", 0), -int{kMaxBelow}, kMaxFloors - 2) * kFloorHeight;
            }
            if (!place(entry, "home", member.home) || !place(entry, "work", member.work) ||
                !place(entry, "school", member.school)) {
                return false;
            }
            const bool person = types[member.type].kind == EntityKind::Npc;
            if (person && (member.home < 0 || types[map.things[static_cast<std::size_t>(member.home)].type].role != Role::Home)) {
                return fail(member.name + " needs a home");
            }
            if (!person && !member.at) return fail("a creature or object needs \"at\"");
            if (entry.contains("height")) {  // [lowest, highest] in metres
                member.low = std::clamp(millimetres(entry.at("height").at(0)), 0, 20'000);
                member.high = std::clamp(millimetres(entry.at("height").at(1)), member.low, 20'000);
            }
            if (entry.contains("position")) {
                const std::string word = entry.at("position").get<std::string>();
                const auto found = std::find(std::begin(kPositions), std::end(kPositions), word);
                if (found == std::end(kPositions)) return fail("no position \"" + word + "\"");
                member.position = static_cast<Position>(found - std::begin(kPositions));
            }
            // "day" is the first; "day2" and "day3" may say how the later ones differ.
            for (std::uint32_t d = 0; d < kMaxDays; ++d) {
                const std::string key = d == 0 ? std::string("day") : "day" + std::to_string(d + 1);
                if (!entry.contains(key)) continue;
                if (d > 0 && member.later.size() < d) member.later.resize(d);
                std::vector<ScriptStep>& steps = d == 0 ? member.day : member.later[d - 1];
                std::uint16_t last = 0;
                for (const json& step : entry.at(key)) {
                    ScriptStep leg;
                    leg.leave = share(step.at("at"));
                    if (leg.leave < last) return fail(member.name + ": a day's times go up");
                    last = leg.leave;
                    if (step.at("to").get<std::string>() != "home" && !place(step, "to", leg.thing)) return false;
                    steps.push_back(leg);
                }
            }
            map.cast.push_back(std::move(member));
            entries.push_back(&entry);
        }
    }
    const auto someone = [&](const std::string& name) {
        for (std::size_t i = 0; i < map.cast.size(); ++i) {
            if (map.cast[i].name == name) return static_cast<int>(i);
        }
        return -1;
    };
    for (std::size_t i = 0; i < map.cast.size(); ++i) {
        if (!entries[i]->contains("friends")) continue;
        for (const json& name : entries[i]->at("friends")) {
            const int other = someone(name.get<std::string>());
            if (other < 0) return fail("no friend \"" + name.get<std::string>() + "\"");
            map.cast[i].friends.push_back(other);
        }
    }
    static constexpr const char* kEvents[] = {"crash", "gas", "poisoning", "collapse", "badNews"};
    if (file.contains("events")) {
        for (const json& entry : file.at("events")) {
            LevelEvent event;
            const std::string kind = entry.at("kind").get<std::string>();
            const auto found = std::find(std::begin(kEvents), std::end(kEvents), kind);
            if (found == std::end(kEvents)) return fail("no event \"" + kind + "\"");
            event.kind = static_cast<std::uint8_t>(found - std::begin(kEvents));
            event.at = share(entry.at("at"));
            event.day = static_cast<std::uint8_t>(std::clamp(entry.value("day", 1u), 1u, kMaxDays) - 1);
            if (entry.contains("who")) {
                event.who = someone(entry.at("who").get<std::string>());
                if (event.who < 0) return fail(kind + ": no such one");
            }
            if (!place(entry, "where", event.thing)) return false;
            const bool aboutSomeone = kind == "crash" || kind == "collapse" || kind == "badNews";
            if (aboutSomeone ? event.who < 0 : event.thing < 0) return fail(kind + " needs \"who\" or \"where\"");
            map.events.push_back(event);
        }
    }
    map.seed = file.value("seed", std::uint64_t{1});
    if (map.written()) map.entities = static_cast<std::uint32_t>(map.cast.size());
    return true;
}

// How a level is played: its doors, what is carried, the way out and the messages.
bool readPlay(const json& file, MapData& map, std::string& error) {
    map.button = file.value("button", std::string());
    if (!file.contains("play")) return true;
    const json& said = file.at("play");
    bool good = true;
    const auto fail = [&](const std::string& what) {
        error = "map \"" + map.name + "\": " + what;
        good = false;
        return -1;
    };
    const auto thing = [&](const json& id) {
        const std::string name = id.get<std::string>();
        for (std::size_t t = 0; t < map.things.size(); ++t) {
            if (map.things[t].id == name) return static_cast<int>(t);
        }
        return fail("no thing \"" + name + "\"");
    };
    const auto one = [&](const json& id) {
        const std::string name = id.get<std::string>();
        for (std::size_t i = 0; i < map.cast.size(); ++i) {
            if (map.cast[i].name == name) return static_cast<int>(i);
        }
        return fail("no one called \"" + name + "\"");
    };
    Play play;
    for (const json& entry : said.value("doors", json::array())) {
        Gate gate;
        gate.thing = thing(entry.at("id"));
        for (const json& plate : entry.value("plates", json::array())) gate.plates.push_back(thing(plate));
        gate.stays = entry.value("stays", false);
        if (entry.contains("body")) gate.body = one(entry.at("body"));
        if (good && map.things[static_cast<std::size_t>(gate.thing)].points.size() < 2) fail("a door is a line");
        play.gates.push_back(std::move(gate));
    }
    if (play.gates.size() > 32) fail("more than 32 doors");
    if (said.contains("carry")) {
        play.core = one(said.at("carry").at("object"));
        if (said.at("carry").contains("to")) play.socket = thing(said.at("carry").at("to"));
        play.carryFrom = said.at("carry").value("from", 1);
        if (said.at("carry").contains("snaps")) play.snaps = thing(said.at("carry").at("snaps"));
        if (said.at("carry").contains("never")) play.never = thing(said.at("carry").at("never"));
    }
    if (said.contains("exit")) play.exit = thing(said.at("exit"));
    play.mend = said.value("mend", false);
    if (said.contains("mendOn")) play.mendOn = thing(said.at("mendOn"));
    play.strict = said.value("strict", false);
    play.sprintFrom = said.value("sprintFrom", 1);
    static constexpr const char* kGoals[] = {"pressed", "echoOn", "open", "delivered", "inBody", "near", "completed",
                                             "placed", "resolving", "mended"};
    for (const json& entry : said.value("hints", json::array())) {
        Hint hint;
        hint.say = entry.at("say").get<std::string>();
        bool known = false;
        for (std::size_t k = 0; k < std::size(kGoals) && !known; ++k) {
            const json& until = entry.at("until");
            if (!until.contains(kGoals[k])) continue;
            known = true;
            hint.until.kind = static_cast<Goal::Kind>(k);
            if (hint.until.kind == Goal::Kind::InBody) {
                hint.until.target = one(until.at(kGoals[k]));
            } else if (hint.until.kind != Goal::Kind::Delivered && hint.until.kind != Goal::Kind::Completed && hint.until.kind != Goal::Kind::Resolving &&
                       hint.until.kind != Goal::Kind::Mended) {
                hint.until.target = thing(until.at(kGoals[k]));
            }
            if (until.contains("metres")) hint.until.reach = millimetres(until.at("metres"));
        }
        if (!known) fail("a hint waits for nothing known");
        hint.calm = entry.value("calm", std::string());
        play.hints.push_back(std::move(hint));
    }
    for (const json& entry : said.value("solution", json::array())) {
        SolutionStep step;
        if (entry.contains("go")) {
            step.to = point(entry.at("go"));
            step.sprint = entry.value("sprint", false);
        } else if (entry.contains("wait")) {  // a part of the day
            step.kind = SolutionStep::Kind::Wait;
            step.tick = static_cast<std::uint32_t>(entry.at("wait").get<double>() * file.value("daySeconds", 60) * kTicksPerSecond);
        } else if (entry.contains("pickUp")) {
            step.kind = SolutionStep::Kind::PickUp;
        } else if (entry.contains("putDown")) {
            step.kind = SolutionStep::Kind::PutDown;
        } else if (entry.contains("resolve")) {
            step.kind = SolutionStep::Kind::Resolve;
        } else if (entry.contains("return")) {
            step.kind = SolutionStep::Kind::Return;
        } else if (entry.contains("take")) {
            step.kind = SolutionStep::Kind::Take;
            step.who = one(entry.at("take"));
        } else if (entry.contains("loop")) {
            step.kind = SolutionStep::Kind::Loop;
        } else {
            fail("a step of the solution does nothing known");
        }
        play.solution.push_back(step);
    }
    if (good) {
        map.play = std::move(play);
        map.entities = static_cast<std::uint32_t>(map.cast.size());
    }
    return good;
}

}  // namespace

std::shared_ptr<const Taxonomy> Taxonomy::withLevels(const Taxonomy& base, const std::vector<std::string>& levels,
                                                     std::string& error) {
    auto result = std::make_shared<Taxonomy>(base);
    for (const std::string& level : levels) result->addMap(level, error, false);
    return result;
}

bool Taxonomy::addMap(std::string_view text, std::string& error, bool hashed) {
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
            thing.id = entry.value("id", std::string());
            thing.floors = static_cast<std::uint8_t>(std::min(entry.value("floors", 0u), std::uint32_t{kMaxFloors}));
            thing.level = static_cast<std::int8_t>(std::clamp(entry.value("level", 0), -int{kMaxBelow}, kMaxFloors - 2));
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
            // Its height goes with it, to places, rooms and whoever is put there.
            const std::int32_t height = thing.level * kFloorHeight;
            thing.at.z = height;
            for (Vec3i& p : thing.points) p.z = height;
            map.things.push_back(std::move(thing));
        }
        if (file.contains("start")) map.start = point(file.at("start"));
        map.daySeconds = std::min(file.value("daySeconds", 0u), kMaxLoopSeconds);
        if (file.contains("clock")) {  // "17:00", and "hours" for how many a day covers
            const std::string clock = file.at("clock").get<std::string>();
            const auto colon = clock.find(':');
            if (colon == std::string::npos) {
                error = "map \"" + map.name + "\": a clock reads like 17:00";
                return false;
            }
            map.clockStart = std::clamp(std::atoi(clock.c_str()) * 60 + std::atoi(clock.c_str() + colon + 1), 0, 24 * 60 - 1);
            map.clockMinutes = std::clamp(static_cast<int>(file.value("hours", 24.0) * 60), 1, 24 * 60);
        }
        if (!readCast(file, *this, map, error) || !readPlay(file, map, error)) return false;
        maps_.push_back(std::move(map));
    } catch (const json::exception& problem) {
        error = problem.what();
        return false;
    }
    if (hashed) mixIn(hash_, text);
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
            flag("footway", type.footway);
            flag("over", type.over);
            type.layer = static_cast<std::uint8_t>(std::min(entry.value("layer", std::uint32_t{type.layer}), 3u));
            flag("fixed", type.fixed);
            flag("climb", type.climb);
            flag("possessable", type.possessable);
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
