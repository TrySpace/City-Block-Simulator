#include "sim/simulation.h"

#include <algorithm>
#include <array>

#include "sim/routes.h"

namespace sim {
namespace {

constexpr std::uint64_t kHashStart = 0xCBF29CE484222325ULL;

// FNV-1a style mixing of one 32-bit value into a hash.
inline std::uint64_t mix(std::uint64_t hash, std::uint32_t value) {
    return (hash ^ value) * 0x100000001B3ULL;
}

}  // namespace

SimConfig clamped(SimConfig config) {
    config.entityCount = std::clamp(config.entityCount, kMinEntities, kMaxEntities);
    config.loopSeconds = std::clamp(config.loopSeconds, kMinLoopSeconds, kMaxLoopSeconds);
    config.mapSizeMetres = std::clamp(config.mapSizeMetres, kMinMapMetres, kMaxMapMetres);
    return config;
}

std::string entityName(std::uint32_t id) {
    static constexpr std::array<const char*, 16> kNames = {
        "Ada", "Bram", "Cleo", "Dov", "Esme", "Finn", "Gita", "Hugo",
        "Ines", "Jonas", "Kaya", "Lior", "Mina", "Noor", "Otto", "Pia"};
    return std::string(kNames[id % kNames.size()]) + " " + std::to_string(id);
}

Simulation::Simulation(const SimConfig& config)
    : config_(clamped(config)), loopTicks_(config_.loopSeconds * kTicksPerSecond) {
    entities_.resize(config_.entityCount);
    cursors_.resize(config_.entityCount);
    positions_.resize(config_.entityCount);
    for (std::uint32_t id = 0; id < config_.entityCount; ++id) {
        const auto first = static_cast<std::uint32_t>(waypoints_.size());
        appendRoute(config_, id, waypoints_);
        entities_[id] = {id, first, static_cast<std::uint32_t>(waypoints_.size()) - first, EntityState::Neutral};
    }
    trace_ = kHashStart;
    placeAll();
}

std::span<const Waypoint> Simulation::routeOf(std::size_t index) const {
    const Entity& entity = entities_[index];
    return std::span<const Waypoint>(waypoints_).subspan(entity.firstWaypoint, entity.waypointCount);
}

void Simulation::placeAll() {
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        const auto route = routeOf(i);
        cursors_[i] = segmentAt(route, tick_);
        positions_[i] = tween(route[cursors_[i]], route[cursors_[i] + 1], tick_);
    }
}

void Simulation::step() {
    ++tick_;
    std::uint64_t hash = mix(trace_, tick_);
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        const Waypoint* route = waypoints_.data() + entities_[i].firstWaypoint;
        std::uint32_t cursor = cursors_[i];
        // Move on to the next segment once its end tick is reached (never past the last one).
        if (tick_ >= route[cursor + 1].tick && cursor + 2 < entities_[i].waypointCount) {
            cursors_[i] = ++cursor;
        }
        const Vec3i position = tween(route[cursor], route[cursor + 1], tick_);
        positions_[i] = position;
        hash = mix(hash, static_cast<std::uint32_t>(position.x));
        hash = mix(hash, static_cast<std::uint32_t>(position.y));
        hash = mix(hash, static_cast<std::uint32_t>(position.z));
        hash = mix(hash, static_cast<std::uint32_t>(entities_[i].state));
    }
    trace_ = hash;

    if (tick_ < loopTicks_) return;

    // End of the loop: close the checksum and start over.
    if (traceComplete_) {
        lastLoop_ = trace_;
        if (!firstLoop_) firstLoop_ = trace_;
        else if (*firstLoop_ != trace_) ++mismatched_;
    }
    ++loopsCompleted_;
    tick_ = 0;
    trace_ = kHashStart;
    traceComplete_ = true;
    placeAll();
}

void Simulation::seek(std::uint32_t tick) {
    tick_ = tick % loopTicks_;
    trace_ = kHashStart;
    traceComplete_ = tick_ == 0;
    placeAll();
}

std::uint64_t Simulation::stateChecksum() const {
    std::uint64_t hash = mix(kHashStart, tick_);
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        hash = mix(hash, static_cast<std::uint32_t>(positions_[i].x));
        hash = mix(hash, static_cast<std::uint32_t>(positions_[i].y));
        hash = mix(hash, static_cast<std::uint32_t>(positions_[i].z));
        hash = mix(hash, static_cast<std::uint32_t>(entities_[i].state));
    }
    return hash;
}

}  // namespace sim
