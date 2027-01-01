// The looping simulation: owns all entities and advances them one fixed tick at a time.
#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "sim/types.h"

namespace sim {

// Display name of an entity. Derived from the id, so no name storage is needed yet.
std::string entityName(std::uint32_t id);

class Simulation {
public:
    // Generates all routes and places every entity at tick 0. The config is clamped first.
    explicit Simulation(const SimConfig& config);

    // Advances one tick. On reaching the end of the loop the loop checksum is closed
    // and the simulation is back at tick 0 when this returns.
    void step();

    // Jumps directly to a tick (wrapped into the loop). The loop in progress is then
    // incomplete and gets no checksum, unless the target is tick 0.
    void seek(std::uint32_t tick);

    const SimConfig& config() const { return config_; }
    std::uint32_t tick() const { return tick_; }
    std::uint32_t loopTicks() const { return loopTicks_; }
    std::uint32_t loopsCompleted() const { return loopsCompleted_; }

    std::span<const Entity> entities() const { return entities_; }
    // Current positions, same order as entities().
    std::span<const Vec3i> positions() const { return positions_; }
    std::span<const Waypoint> routeOf(std::size_t index) const;

    // Hash of the state at the current tick (tick, positions, entity states).
    std::uint64_t stateChecksum() const;
    // Hash over the state of every tick of a complete loop: first and most recent one.
    std::optional<std::uint64_t> firstLoopChecksum() const { return firstLoop_; }
    std::optional<std::uint64_t> lastLoopChecksum() const { return lastLoop_; }
    // Complete loops whose checksum differed from the first. Anything above 0 is a bug.
    std::uint32_t mismatchedLoops() const { return mismatched_; }

private:
    void placeAll();  // positions and segment cursors for tick_, by binary search

    SimConfig config_;
    std::uint32_t loopTicks_ = 0;
    std::uint32_t tick_ = 0;
    std::uint32_t loopsCompleted_ = 0;
    std::uint32_t mismatched_ = 0;

    // All arrays are indexed by entity, except waypoints_ which is shared.
    std::vector<Entity> entities_;
    std::vector<Waypoint> waypoints_;
    std::vector<std::uint32_t> cursors_;  // current segment, relative to the route start
    std::vector<Vec3i> positions_;

    std::uint64_t trace_ = 0;  // running hash of the loop in progress
    bool traceComplete_ = true;
    std::optional<std::uint64_t> firstLoop_, lastLoop_;
};

}  // namespace sim
