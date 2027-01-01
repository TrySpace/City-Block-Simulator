// The looping simulation: the planned world, the interferences, and every version of the
// player, advanced one fixed tick at a time.
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "sim/player.h"
#include "sim/types.h"

namespace sim {

// The version of the rules. A saved session replays its inputs, so raise this whenever the
// same inputs can give a different result (the reference checksum test shows when).
inline constexpr std::uint32_t kRulesVersion = 2;

inline constexpr std::uint32_t kSnapshotInterval = 5 * kTicksPerSecond;
inline constexpr std::uint32_t kKnockTicks = kTicksPerSecond / 2;  // flight after an explosion
inline constexpr std::uint32_t kStunTicks = 2 * kTicksPerSecond;   // lying still after landing
inline constexpr std::uint32_t kCallTicks = 5 * kTicksPerSecond;   // on the phone
inline constexpr std::int32_t kWitnessReach = 15'000;  // how far outside a blast a death is seen, mm
inline constexpr std::uint32_t kNoFriend = 0xFFFFFFFF;

// Display name of an entity. Derived from the id and kind, so no name storage is needed.
std::string entityName(std::uint32_t id, EntityKind kind);

class Simulation {
public:
    // Generates all routes and places every entity at tick 0. The config is clamped first.
    explicit Simulation(const SimConfig& config);

    // Records a command of the live player. It takes effect on the next step(). If the
    // loop was rewound, the live player's previously recorded later commands are dropped.
    void queue(const Command& command);

    // Advances one tick: commands, entities, players. On reaching the end of the loop the
    // live input log becomes an Echo and the simulation is back at tick 0.
    void step();

    // Replaces every version of the player with recorded ones and goes to tick 0 of the
    // loop after `loopsCompleted`. Stepping then replays them. A track with no path hash
    // gets one from its inputs.
    void load(std::vector<Track> echoes, Track live, std::uint32_t loopsCompleted);

    struct Disturbed {
        std::uint32_t id;
        EntityState state;
        Condition condition;
        Motion motion;
    };
    // The state after a tick. Entities that follow their plan are not stored: their state
    // follows from the route and the tick, so only disturbed entities take space.
    struct Snapshot {
        std::uint32_t tick;
        std::uint64_t trace;
        std::vector<Disturbed> disturbed;
        std::vector<Avatar> avatars;
    };

    // Goes to another tick of the current loop: from the nearest snapshot, then by replaying
    // the input log. Queued commands are discarded. Ticks at or past the loop end are ignored.
    void seekTo(std::uint32_t tick);
    // The first half of seekTo, for a caller that steps the rest itself: lands at or before
    // `tick`, jumping forward or back over snapshots. Afterwards tick() <= `tick`.
    void jumpTowards(std::uint32_t tick);
    // Snapshots read from a saved session, made by the same inputs as are loaded now. Call
    // after load(). Returns false, keeping none, if they do not fit this world.
    bool adoptSnapshots(std::vector<Snapshot> snapshots);
    // Commands are queued that the next step will record, changing what comes after.
    bool hasQueuedCommands() const { return !pending_.empty(); }

    const SimConfig& config() const { return config_; }
    std::uint32_t tick() const { return tick_; }
    std::uint32_t loopTicks() const { return loopTicks_; }
    std::uint32_t loopsCompleted() const { return loopsCompleted_; }

    std::span<const Entity> entities() const { return entities_; }
    // Current positions, same order as entities().
    std::span<const Vec3i> positions() const { return positions_; }
    std::span<const Waypoint> routeOf(std::size_t index) const;
    const Motion& motionOf(std::size_t index) const { return motions_[index]; }

    // Hospitals and clinics.
    std::span<const Place> places() const { return places_; }
    // The up to two friends of an NPC (kNoFriend where there is none).
    const std::array<std::uint32_t, 2>& friendsOf(std::size_t index) const { return friends_[index]; }

    // one avatar per Echo (same order as echoTracks()), then the live player last.
    std::span<const Avatar> avatars() const { return avatars_; }
    std::span<const Track> echoTracks() const { return echoes_; }
    const Track& liveTrack() const { return live_; }

    // Hash of the current state (tick, entities, players).
    std::uint64_t stateChecksum() const;
    // Hash over the entities on every tick of the last complete loop.
    std::optional<std::uint64_t> lastLoopChecksum() const { return lastLoop_; }
    // Loops that should have repeated the previous one but did not, plus replayed
    // Echoes that left their recorded path. Anything above 0 is a bug.
    std::uint32_t mismatches() const { return mismatches_; }

    // Of the current loop, in tick order: every 5 s that has been played, also past the
    // current tick after a seek back, until new input changes that future. A snapshot is
    // never changed once made, so another thread may keep reading one.
    std::span<const std::shared_ptr<const Snapshot>> snapshots() const { return snapshots_; }
    std::size_t snapshotCount() const { return snapshots_.size(); }
    std::size_t snapshotBytes() const;

private:
    void resetToStart();             // tick 0, everyone on plan, players at spawn
    void restore(const Snapshot&);
    void takeSnapshot();
    void finishLoop();
    void apply(const Command&, std::size_t track);
    void startReturn(std::size_t index);  // plan the way back from where it is now
    void explode(const Command&);
    void makePlaces();               // hospital and clinics, from the seed
    void makeFriends();              // friend circles of three NPCs, from the seed
    void seekCare(std::size_t index);
    // Walks to a target in a straight line; on arrival the entity rests.
    void walkTo(std::size_t index, const Vec3i& target, std::int64_t speed, EntityState state);
    void reactToDeaths(const Vec3i& centre, std::int64_t radius, const std::vector<std::size_t>& dead);
    void updateEntity(std::size_t index);
    Vec3i plannedPosition(std::size_t index, std::uint32_t tick) const;

    SimConfig config_;
    std::uint32_t loopTicks_ = 0;
    std::uint32_t tick_ = 0;
    std::uint32_t loopsCompleted_ = 0;
    std::uint32_t mismatches_ = 0;

    // All arrays are indexed by entity, except waypoints_ which is shared.
    std::vector<Entity> entities_;
    std::vector<Waypoint> waypoints_;
    std::vector<std::uint32_t> cursors_;  // current route segment, only used while Neutral
    std::vector<Vec3i> positions_;
    std::vector<Motion> motions_;         // only meaningful while not Neutral
    std::vector<std::array<std::uint32_t, 2>> friends_;
    std::vector<Place> places_;

    std::vector<Track> echoes_;
    Track live_;
    std::vector<Avatar> avatars_;         // echoes_.size() + 1
    std::vector<std::size_t> next_;       // per track, the next command to replay
    std::vector<Command> pending_;        // queued live commands
    std::vector<std::shared_ptr<const Snapshot>> snapshots_;  // of the current loop, in tick order

    std::uint64_t trace_ = 0;             // running hash of the loop in progress
    std::optional<std::uint64_t> lastLoop_;
};

}  // namespace sim
