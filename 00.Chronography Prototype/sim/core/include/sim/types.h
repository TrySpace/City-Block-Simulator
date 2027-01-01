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

// A position in millimetres. x and y span the map from 0; z is height and stays 0 in stage 1.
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

// What an entity is currently doing. Neutral = following its planned route.
enum class EntityState : std::uint8_t { Neutral = 0 };

// One simulated entity. Its route is a slice of the simulation's shared waypoint array.
struct Entity {
    std::uint32_t id = 0;
    std::uint32_t firstWaypoint = 0;
    std::uint32_t waypointCount = 0;
    EntityState state = EntityState::Neutral;
};
static_assert(sizeof(Entity) == 16);

// Everything that decides how a simulation plays out. Equal configs give identical results.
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
