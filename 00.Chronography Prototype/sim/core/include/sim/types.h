// Basic data types of the simulation. Byte sizes are tracked in IMPLEMENTATION.md;
// the static_asserts below make a size change fail the build until both are updated.
#pragma once

#include <cstdint>

namespace sim {

// Simulation steps per real second. Every duration inside the core is counted in ticks.
inline constexpr std::uint32_t kTicksPerSecond = 30;

// Limits applied to any configuration before a simulation is built from it.
inline constexpr std::uint32_t kMinEntities = 1, kMaxEntities = 200'000;
inline constexpr std::uint32_t kMinLoopSeconds = 1, kMaxLoopSeconds = 3600;  // of one in-game day
inline constexpr std::uint32_t kMaxDays = 3;  // in one loop
inline constexpr std::int32_t kMinMapMetres = 10, kMaxMapMetres = 10'000;
// Paths searched on one tick before whoever else is getting going waits for a later one.
inline constexpr std::uint32_t kDefaultSearchesPerTick = 12, kMaxSearchesPerTick = 10'000;
// How far off an Echo's action or walk may be and still count as the same, mm.
inline constexpr std::int32_t kDefaultSameSpot = 2'000, kMinSameSpot = 500, kMaxSameSpot = 10'000;
// How close a player has to be to someone to take them over, mm.
inline constexpr std::int32_t kDefaultPossessReach = 3'000, kMinPossessReach = 500, kMaxPossessReach = 20'000;

// A position in millimetres. x and y span the map from 0; z is height and stays 0 for now.
struct Vec3i {
    std::int32_t x = 0, y = 0, z = 0;
    friend bool operator==(const Vec3i&, const Vec3i&) = default;
};
static_assert(sizeof(Vec3i) == 12);

// "Be at this position on this tick". Between two waypoints an entity moves in a straight line.
struct Waypoint {
    std::uint32_t tick = 0;
    Vec3i position;
};
static_assert(sizeof(Waypoint) == 16);

// How an entity is simulated: the broad top of its type (sim/taxonomy.h says which type).
enum class EntityKind : std::uint8_t {
    Npc = 0,
    Creature = 1,
    StaticObject = 2,  // stays where it is
    MovingObject = 3,  // moves by itself in a fixed pattern
};

// Things, as against whoever is alive: thrown, they stay where they land.
constexpr bool isObject(EntityKind kind) { return kind == EntityKind::StaticObject || kind == EntityKind::MovingObject; }

// What someone is about according to their plan, whatever is happening to them right now.
enum class Activity : std::uint8_t { AtHome = 0, Working = 1, Studying = 2, Shopping = 3, FreeTime = 4 };
inline constexpr int kActivityCount = 5;

// How someone feels. Several can be true at once; they last until the loop restarts.
enum Mood : std::uint8_t {
    kShaken = 1,      // caught in a blast and survived
    kDistressed = 2,  // saw a death
    kGrieving = 4,    // a friend died, or some other bad news
    kSick = 8,        // something they ate, or they collapsed
};

// What an entity is doing right now.
enum class EntityState : std::uint8_t {
    Neutral = 0,    // following its planned route
    Held = 1,       // stopped by an interference until released
    Knocked = 2,    // thrown by an explosion, then stunned
    Returning = 3,  // on a straight line back to where its plan will be
    Displaced = 4,  // left where an explosion threw it: an object, or someone dead
    SeekingCare = 5,        // injured, on the way to a hospital, clinic or home
    Resting = 6,            // arrived there, stays until the loop restarts
    CallingAmbulance = 7,   // saw a death, stands still phoning for help
    CallingFriend = 8,      // saw a death, stands still phoning a friend
    GoingHome = 9,          // heard a friend died, heading home
    Possessed = 10,         // you are in it: it goes where you take it
    Confused = 11,          // just left: stands a moment, then picks its day up again
};

// The health of a living entity. Kept apart from EntityState, which is what it is doing.
enum class Condition : std::uint8_t { Healthy = 0, Injured = 1, Dead = 2 };

// One simulated entity. Its route is a slice of the simulation's shared waypoint array.
struct Entity {
    std::uint32_t id = 0;
    std::uint32_t firstWaypoint = 0;
    std::uint32_t waypointCount = 0;
    EntityState state = EntityState::Neutral;
    EntityKind kind = EntityKind::Npc;
    Condition condition = Condition::Healthy;
    std::uint8_t type = 0;  // number in the Taxonomy
};
static_assert(sizeof(Entity) == 16);

// A building or other fixed spot in the world. Homes are not listed: an entity's home is
// where its route starts.
struct Place {
    std::uint8_t type = 0;  // number in the Taxonomy
    Vec3i position;
};
static_assert(sizeof(Place) == 16);

// The movement that replaces the plan while an entity is not Neutral.
struct Motion {
    Waypoint from, to;
};
static_assert(sizeof(Motion) == 32);

// What someone is where they work, and what that pays.
enum class Position : std::uint8_t { Ceo = 0, Manager = 1, Specialist = 2, Staff = 3, Assistant = 4 };
enum class PayLevel : std::uint8_t { Low = 0, Middle = 1, High = 2 };
struct Job {
    Position position = Position::Staff;
    int company = -1;  // the workplace: a thing of the map, or a place on open ground; -1: their own
};
PayLevel payOf(Position);

// Something a version of the player did. Commands are the only outside influence on the
// world, so the config plus all commands reproduce every tick exactly.
enum class CommandType : std::uint8_t { Move = 0, Hold = 1, Release = 2, Explode = 3, Place = 4, Drop = 5, Lift = 6, Possess = 7, Leave = 8, EndLoop = 9, PickUp = 10, PutDown = 11 };

struct Command {
    std::uint32_t tick = 0;  // the tick it takes effect on; set by the simulation
    CommandType type = CommandType::Move;
    std::int8_t moveX = 0, moveY = 0;  // Move: -1, 0 or 1 per axis
    // Move: a = speed in mm per tick (0 = default). Hold/Release: a = entity id.
    // Explode: x, y, radius (mm). Place: x, y, where a redone Echo is put back on its way.
    // Drop: x, y, radius of a rock. Lift: x, y on the one to take away. Both: floor in moveX.
    // Possess: a = entity id. Leave: nothing. Move: b = 1 while hurrying.
    // EndLoop: nothing; notes that the rest of the loop was let go by, and does nothing else.
    std::int32_t a = 0, b = 0, c = 0;

    static Command move(int x, int y, std::int32_t speed = 0, bool sprint = false) {
        return {0, CommandType::Move, static_cast<std::int8_t>(x), static_cast<std::int8_t>(y), speed, sprint, 0};
    }
    static Command hold(std::uint32_t id) { return {0, CommandType::Hold, 0, 0, static_cast<std::int32_t>(id), 0, 0}; }
    static Command release(std::uint32_t id) {
        return {0, CommandType::Release, 0, 0, static_cast<std::int32_t>(id), 0, 0};
    }
    // An explosion stays on its floor, which travels in moveX.
    static Command explode(std::int32_t x, std::int32_t y, std::int32_t radius, int floor = 0) {
        return {0, CommandType::Explode, static_cast<std::int8_t>(floor), 0, x, y, radius};
    }
    static Command possess(std::uint32_t id) {
        return {0, CommandType::Possess, 0, 0, static_cast<std::int32_t>(id), 0, 0};
    }
    // A level's block: taken up when you are at it, put down where you stand.
    static Command pickUp() { return {0, CommandType::PickUp, 0, 0, 0, 0, 0}; }
    static Command putDown() { return {0, CommandType::PutDown, 0, 0, 0, 0, 0}; }
    static Command endLoop() { return {0, CommandType::EndLoop, 0, 0, 0, 0, 0}; }
    static Command leave() { return {0, CommandType::Leave, 0, 0, 0, 0, 0}; }
    static Command place(std::int32_t x, std::int32_t y) { return {0, CommandType::Place, 0, 0, x, y, 0}; }
    static Command drop(std::int32_t x, std::int32_t y, std::int32_t radius, int floor = 0) {
        return {0, CommandType::Drop, static_cast<std::int8_t>(floor), 0, x, y, radius};
    }
    static Command lift(std::int32_t x, std::int32_t y, int floor = 0) {
        return {0, CommandType::Lift, static_cast<std::int8_t>(floor), 0, x, y, 0};
    }
    // Done to one entity, whose number is in `a`.
    bool onEntity() const {
        return type == CommandType::Hold || type == CommandType::Release || type == CommandType::Possess;
    }
    // True if the command can change entities (moving the ethereal player cannot).
    bool touchesWorld() const { return type != CommandType::Move && type != CommandType::Place && type != CommandType::EndLoop; }
};
static_assert(sizeof(Command) == 20);

// How people spend a loop: one day with its comings and goings scaled to the loop's length,
// or (to stress the simulation) off and back again every minute.
inline constexpr std::uint32_t kDailyRoutine = 0, kStressRoutine = 1;

// Everything that decides how the planned world plays out. Equal configs give identical results.
struct SimConfig {
    std::uint32_t entityCount = 1000;
    std::uint32_t loopSeconds = 60;  // of one in-game day; a loop is `days` of them
    std::uint64_t seed = 1;
    std::int32_t mapSizeMetres = 200;  // a predefined map brings its own
    std::uint32_t map = 0;             // 0: open ground with random places, else Taxonomy::maps()[map - 1]
    std::uint32_t routine = kDailyRoutine;
    std::uint32_t events = 0;          // 1: things happen during a daily routine (incidents.cpp)
    std::int32_t startX = -1, startY = -1;  // where players begin, mm; set from the map, -1: the middle
    std::uint32_t days = 1;  // in-game days before the loop starts again
    // A count and not a time, so that every run and every machine waits the same.
    std::uint32_t searchesPerTick = kDefaultSearchesPerTick;
    // Rules of play. They leave the planned world as it is, so a running one takes new values.
    std::int32_t sameSpot = kDefaultSameSpot;
    std::int32_t possessReach = kDefaultPossessReach;
    friend bool operator==(const SimConfig&, const SimConfig&) = default;
};

// Returns the config with every value forced into its allowed range.
SimConfig clamped(SimConfig config);

}  // namespace sim
