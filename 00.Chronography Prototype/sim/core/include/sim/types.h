// Basic data types of the simulation. Byte sizes are tracked in IMPLEMENTATION.md;
// the static_asserts below make a size change fail the build until both are updated.
#pragma once

#include <cstdint>

namespace sim {

// Simulation steps per real second. Every duration inside the core is counted in ticks.
inline constexpr std::uint32_t kTicksPerSecond = 30;

// Limits applied to any configuration before a simulation is built from it.
inline constexpr std::uint32_t kMinEntities = 1, kMaxEntities = 200'000;
inline constexpr std::uint32_t kMinLoopSeconds = 1, kMaxLoopSeconds = 3600;
inline constexpr std::int32_t kMinMapMetres = 10, kMaxMapMetres = 10'000;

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

// What sort of thing an entity is. Decides how its route is generated and how it reacts.
enum class EntityKind : std::uint8_t {
    Npc = 0,
    Creature = 1,
    StaticObject = 2,   // stays where it is
    RollingObject = 3,  // rolls back and forth along a straight line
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
};

// The health of a living entity. Kept apart from EntityState, which is what it is doing.
enum class Condition : std::uint8_t { Healthy = 0, Injured = 1, Dead = 2 };

// A place in the world that entities can go to for help. Homes are not listed here:
// an entity's home is where its route starts.
enum class PlaceKind : std::uint8_t { Hospital = 0, Clinic = 1 };

// One simulated entity. Its route is a slice of the simulation's shared waypoint array.
struct Entity {
    std::uint32_t id = 0;
    std::uint32_t firstWaypoint = 0;
    std::uint32_t waypointCount = 0;
    EntityState state = EntityState::Neutral;
    EntityKind kind = EntityKind::Npc;
    Condition condition = Condition::Healthy;
};
static_assert(sizeof(Entity) == 16);

struct Place {
    PlaceKind kind = PlaceKind::Hospital;
    Vec3i position;
};
static_assert(sizeof(Place) == 16);

// The movement that replaces the plan while an entity is not Neutral.
struct Motion {
    Waypoint from, to;
};
static_assert(sizeof(Motion) == 32);

// Something a version of the player did. Commands are the only outside influence on the
// world, so the config plus all commands reproduce every tick exactly.
enum class CommandType : std::uint8_t { Move = 0, Hold = 1, Release = 2, Explode = 3 };

struct Command {
    std::uint32_t tick = 0;  // the tick it takes effect on; set by the simulation
    CommandType type = CommandType::Move;
    std::int8_t moveX = 0, moveY = 0;  // Move: -1, 0 or 1 per axis
    // Move: a = speed in mm per tick (0 = default). Hold/Release: a = entity id.
    // Explode: x, y, radius (mm).
    std::int32_t a = 0, b = 0, c = 0;

    static Command move(int x, int y, std::int32_t speed = 0) {
        return {0, CommandType::Move, static_cast<std::int8_t>(x), static_cast<std::int8_t>(y), speed, 0, 0};
    }
    static Command hold(std::uint32_t id) { return {0, CommandType::Hold, 0, 0, static_cast<std::int32_t>(id), 0, 0}; }
    static Command release(std::uint32_t id) {
        return {0, CommandType::Release, 0, 0, static_cast<std::int32_t>(id), 0, 0};
    }
    static Command explode(std::int32_t x, std::int32_t y, std::int32_t radius) {
        return {0, CommandType::Explode, 0, 0, x, y, radius};
    }
    // True if the command can change entities (moving the ethereal player cannot).
    bool touchesWorld() const { return type != CommandType::Move; }
};
static_assert(sizeof(Command) == 20);

// Everything that decides how the planned world plays out. Equal configs give identical results.
struct SimConfig {
    std::uint32_t entityCount = 1000;
    std::uint32_t loopSeconds = 60;
    std::uint64_t seed = 1;
    std::int32_t mapSizeMetres = 200;
    friend bool operator==(const SimConfig&, const SimConfig&) = default;
};

// Returns the config with every value forced into its allowed range.
SimConfig clamped(SimConfig config);

}  // namespace sim
