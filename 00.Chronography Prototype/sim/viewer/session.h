// Saving a session to disk and reading it back. A session is the config, the planned
// world (the baseline) and every version of the player's inputs, each on its exact tick.
// Everything else follows by replaying. Kept free of SDL so that it can be tested.
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "sim/simulation.h"

namespace viewer {

struct Session {
    std::string version;  // of the build that saved it
    sim::SimConfig config;
    std::uint32_t loopsCompleted = 0;
    std::uint32_t tick = 0;
    std::vector<sim::Track> echoes;
    sim::Track live;
    std::vector<sim::Simulation::Resolved> resolved;  // rifts resolved in this loop
    std::uint32_t hint = 0;                           // the step of a level's messages
    // The current loop's snapshots, so that any point of it can be skipped to at once.
    std::vector<sim::Simulation::Snapshot> snapshots;
    // Per entity the tick a player first affected it, 0 for never (kept for the viewer).
    std::vector<std::uint32_t> affected;
    std::uint64_t checksum = 0;  // of the state at `tick`, to check the replay against
};

// What a save needs, taken from the running simulation. Cheap: snapshots are shared, not
// copied, so that it can be written on another thread while the simulation goes on.
struct SaveData {
    std::shared_ptr<const sim::Taxonomy> types;
    sim::SimConfig config;
    std::uint32_t loopsCompleted = 0;
    std::uint32_t tick = 0;
    std::vector<sim::Track> echoes;
    sim::Track live;
    std::vector<sim::Simulation::Resolved> resolved;
    std::uint32_t hint = 0;
    std::vector<std::shared_ptr<const sim::Simulation::Snapshot>> snapshots;
    std::vector<std::uint32_t> affected;
    std::uint64_t checksum = 0;
};

SaveData capture(const sim::Simulation& sim, const std::vector<std::uint32_t>& affected, std::uint32_t hint = 0);

// The parts of a session file, as bytes. Separate so that their sizes can be measured.
std::vector<std::uint8_t> encodeInputs(const std::vector<sim::Track>& echoes, const sim::Track& live);
std::vector<std::uint8_t> encodeBaseline(const sim::Simulation& sim);
std::vector<std::uint8_t> encodeSnapshots(const std::vector<std::shared_ptr<const sim::Simulation::Snapshot>>& all);

// Writes a captured session. It builds its own copy of the world for the baseline, so it
// touches nothing that is running. Returns the file size, or nothing if it could not write.
std::optional<std::size_t> writeSession(const std::filesystem::path& file, const SaveData& data);

// Reads a session file. On failure returns nothing and says why in `error`. The file must
// have been saved with the same rules and types, and its baseline must equal the one this
// build generates from the config.
std::optional<Session> loadSession(const std::filesystem::path& file, std::string& error,
                                   const std::shared_ptr<const sim::Taxonomy>& types = sim::Taxonomy::builtin());

}  // namespace viewer
