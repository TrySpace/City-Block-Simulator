// A predefined map: what stands where. Read from data/maps/*.json; coordinates there are in
// metres from the top left corner. A world without a map is open ground with random places.
#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>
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
    // The floor it is on, below the ground if negative; stairs and lifts: that of the first point.
    std::int8_t level = 0;
    std::string name;         // a given name (of a company); made up if empty
    std::string id;           // what a level's people and events call it by
};

// One leg of a written day: when to set off, and where to.
struct ScriptStep {
    std::uint16_t leave = 0;  // thousandths of the loop
    int thing = -1;           // index into things; -1: home
};

// A person, creature or object of a level, written out instead of drawn from the seed.
struct CastMember {
    std::string name;  // made up if empty
    std::uint8_t type = 0;
    std::optional<Vec3i> at;  // where a creature or object starts
    int home = -1, work = -1, school = -1;  // indices into things
    std::optional<Position> position;       // at work
    std::vector<ScriptStep> day;            // empty: a day drawn from the occupation
    std::vector<std::vector<ScriptStep>> later;  // the days after it; one not written is like the first
    std::vector<int> friends;               // indices into the cast
    std::int32_t low = 0, high = 0;         // how far off the floor it keeps, mm (birds and climbers)
};

// Something a level has happen in its loop.
struct LevelEvent {
    std::uint8_t kind = 0;    // an IncidentKind
    std::uint16_t at = 0;     // thousandths of its day
    std::uint8_t day = 0;     // 0 the first; one beyond the days played does not happen
    int who = -1;             // index into the cast: a car, or the one it is about
    int thing = -1;           // index into things: where
};

inline constexpr std::int32_t kFloorHeight = 3'000;  // mm
inline constexpr std::uint8_t kMaxFloors = 6;
inline constexpr std::uint8_t kMaxBelow = 2;  // floors below the ground
inline constexpr std::int32_t kWall = 400;       // thickness of an enterable building's walls, mm
inline constexpr std::int32_t kDoorWidth = 2'400;  // gaps in the middle of its north and south walls

// The floor a height is on: 0 the ground, negative below it.
constexpr int floorOf(const Vec3i& p) {
    const int up = p.z + kFloorHeight / 2;
    return up >= 0 ? up / kFloorHeight : -((kFloorHeight - 1 - up) / kFloorHeight);
}

// What a level you play has on top of its cast: what opens what, what is carried where, the way
// out, and what to tell the player. Things are numbers into MapData::things, people into the cast.
struct Gate {
    int thing = -1;           // the door
    std::vector<int> plates;  // all pressed at once opens it
    bool stays = false;       // and then it stays open
    int body = -1;            // or: open while someone is in this one, near it
};
struct Goal {
    enum class Kind : std::uint8_t { Pressed, EchoOn, Open, Delivered, InBody, Near, Completed, Placed, Resolving, Mended };
    Kind kind = Kind::Completed;
    int target = -1;         // a thing, or for InBody one of the cast
    std::int32_t reach = 0;  // Near: how close, mm
};
// A message that stays until its goal, or a later one's, is reached.
struct Hint {
    std::string say;
    Goal until;
    std::string calm;  // said instead while no rift is coming: the moment for one has passed
};
// A step of the way a level is meant to be solved, for playing it by itself.
struct SolutionStep {
    // walk there, end the loop, borrow a body, wait for a time of day, the block, resolve the rift
    // and come back from it
    enum class Kind : std::uint8_t { Go, Loop, Take, Wait, PickUp, PutDown, Resolve, Return };
    Kind kind = Kind::Go;
    Vec3i to;
    int who = -1;  // one of the cast
    bool sprint = false;      // Go: hurrying
    std::uint32_t tick = 0;   // Wait: until this tick of the loop
};
struct Play {
    std::vector<Gate> gates;
    int core = -1;    // one of the cast: a block that can be picked up and put down
    int socket = -1;  // where it has to go before the exit counts
    int exit = -1;
    bool mend = false;   // the exit counts only once a time rift has been resolved
    int mendOn = -1;     // a plate the Echo has to stand on again for a blocked way to be resolved
    int carryFrom = 1;   // the loop from which the block can be picked up
    int snaps = -1;      // a plate the block settles in the middle of, and covers whole
    int never = -1;      // and one it cannot be put on
    bool strict = false;  // the hints come one at a time, and the loop is ended where they say
    int sprintFrom = 1;  // the loop from which you can hurry
    std::vector<Hint> hints;
    std::vector<SolutionStep> solution;
};

struct MapData {
    std::string name;
    std::int32_t sizeMetres = 100;
    std::uint32_t entities = 200;  // how many the map was laid out for
    std::vector<MapThing> things;
    // A level: who is there and what happens, written out. Empty for a plain map.
    std::vector<CastMember> cast;
    // Whether who is there is written out: a played level is, even with nobody in it.
    bool written() const { return play.has_value() || !cast.empty(); }
    std::vector<LevelEvent> events;
    std::optional<Play> play;  // walls stop the player, and there is a way to finish
    std::string button;        // the label of its button for picking it; none if empty
    std::optional<Vec3i> start;  // where players begin; the middle of the map if not said
    // A level may say how long its day lasts, and what the clock shows over it.
    std::uint32_t daySeconds = 0;  // 0: as long as is set
    int clockStart = -1;           // minutes after midnight at the start of a day; -1: no clock
    int clockMinutes = 0;          // how much of the clock a day covers
    // A day that begins in the afternoon begins in the living room, not in bed.
    bool evening() const { return clockStart >= 15 * 60; }
    std::uint64_t seed = 1;  // of a level: what is not written out is drawn from this, not from the world's

    int lowest() const {  // 0, or how far it goes below the ground
        int least = 0;
        for (const MapThing& thing : things) least = std::min<int>(least, thing.level);
        return least;
    }
    int floors() const {  // how many there are to look at, from the lowest up
        int top = 0;
        for (const MapThing& thing : things) top = std::max({top, thing.floors - 1, static_cast<int>(thing.level)});
        return top - lowest() + 1;
    }
};

class Taxonomy;
// A map thrown together from the seed, without rhyme or reason, to try the path finding on.
inline constexpr std::uint32_t kRandomMap = 1000;  // SimConfig::map for it
MapData randomMap(const Taxonomy& types, std::uint64_t seed, std::int32_t sizeMetres);

}  // namespace sim
