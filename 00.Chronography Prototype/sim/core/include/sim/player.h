// The player and the record of what each version of the player did.
#pragma once

#include <cstdint>
#include <vector>

#include "sim/types.h"

namespace sim {

inline constexpr std::int32_t kPlayerStep = 133;     // default speed, mm per tick (4 m/s)
inline constexpr std::int32_t kMaxPlayerStep = 1000; // fastest accepted speed (30 m/s, sprinting)

// What an action on the world came to, to hold an Echo to it in later loops.
struct ActionResult {
    std::uint32_t command = 0;  // number in its track
    bool done = false;          // it changed something
    std::uint8_t condition = 0;  // of the one held or let go
    Vec3i at;                    // where that one was
    std::uint64_t struck = 0;    // of a blast: who it caught and how badly
};

// Something dropped in the way: nobody walks through it.
struct Obstacle {
    Vec3i at;
    std::int32_t radius = 0;
};
inline constexpr std::int32_t kRockRadius = 2'000;  // mm
inline constexpr std::size_t kMaxObstacles = 64;
inline constexpr std::uint32_t kWaitTicks = 3 * 30;  // before looking again for a way that was not there
inline constexpr std::uint32_t kMeetHorizon = 90 * 30;  // how far ahead a way round rocks is looked for
inline constexpr std::uint32_t kWalkSample = 5;  // ticks between the noted spots of a walk

// The input log of one loop of play: the source of truth for one version of the player.
// A finished track is never edited, so that a later redo of part of it can always be
// compared with, and rejoin, the original.
struct Track {
    std::uint32_t loop = 0;          // loop number it was recorded in
    std::vector<Command> commands;   // in tick order
    std::uint64_t pathHash = 0;      // hash of the positions walked, to verify each replay
    std::uint32_t length = 0;        // ticks recorded; 0 while still being recorded
    std::vector<ActionResult> results;  // of its actions, as first played; by command number
    std::vector<Vec3i> walked;          // where it got to, every kWalkSample ticks, as first played
    std::uint32_t took = 0;             // in a level: when it picked up what is carried, 0 if never
};

inline constexpr std::uint32_t kNoBody = 0xFFFFFFFF;

// The body of one version of the player while a loop runs.
struct Avatar {
    Vec3i position;
    std::int8_t moveX = 0, moveY = 0;
    std::uint16_t speed = kPlayerStep;  // mm per tick, set by the Move command
    std::uint64_t pathHash = 0;
    std::uint32_t body = kNoBody;  // the entity it is in
    bool sprint = false;
};

// Where every version of the player starts: the middle of the map.
Vec3i spawnPoint(const SimConfig& config);

// Where a step gets to where only some spots are `free`: along a wall, whichever way is open.
template <typename Free>
Vec3i slide(const Vec3i& from, const Vec3i& to, Free free) {
    if (free(to)) return to;
    const Vec3i alongX{to.x, from.y, to.z}, alongY{from.x, to.y, to.z};
    if (free(alongX)) return alongX;
    return free(alongY) ? alongY : from;
}

// Takes over direction and speed from a Move command, or the spot from a Place command.
void steer(Avatar& avatar, const Command& command);

// Moves an avatar one tick in its current direction, staying on the map.
void walk(const SimConfig& config, Avatar& avatar);

// The positions a track walks from tick 0 to `lastTick`, one every `every` ticks and the
// last one. For drawing the path.
std::vector<Vec3i> trackPath(const SimConfig& config, const Track& track, std::uint32_t lastTick, std::uint32_t every);

// Where a track got to by `tick`, from what was noted as it was first played; the spawn
// point and the inputs alone where nothing was.
Vec3i walkedAt(const SimConfig& config, const Track& track, std::uint32_t tick);

// Where the player of a track is at the end of `tick`, computed from the inputs alone.
// Used to check whether a redone track is back in sync with its original.
Vec3i avatarPositionAt(const SimConfig& config, const Track& track, std::uint32_t tick);

}  // namespace sim
