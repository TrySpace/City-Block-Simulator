// Saving a session to disk and reading it back. A session is the config, the planned
// world (the baseline), every version of the player's inputs, and the state of the world
// once a second for the current loop. Kept free of SDL so that it can be tested.
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "sim/simulation.h"

namespace viewer {

struct EntityFrame {
    std::int32_t x = 0, y = 0;  // mm
    std::uint8_t state = 0, condition = 0;
    friend bool operator==(const EntityFrame&, const EntityFrame&) = default;
};

// Everything's state at one whole second of the loop.
struct Frame {
    std::vector<EntityFrame> entities;
    std::vector<sim::Vec3i> players;  // Echoes, then the live player
    friend bool operator==(const Frame&, const Frame&) = default;
};

// Collects one frame per second of the current loop. Call record() on every tick.
class StateRecorder {
public:
    static constexpr std::size_t kMaxBytes = 256u << 20;  // larger loops are not recorded

    void record(const sim::Simulation& sim);
    void clear() { frames_.clear(); }
    // Drops the frames after `tick`, for use after a rewind.
    void trim(std::uint32_t tick) {
        const std::size_t keep = tick / sim::kTicksPerSecond + 1;
        if (frames_.size() > keep) frames_.resize(keep);
    }
    const std::vector<Frame>& frames() const { return frames_; }
    static bool fits(const sim::SimConfig& config);

private:
    std::vector<Frame> frames_;  // index = second of the loop
};

struct Session {
    sim::SimConfig config;
    std::uint32_t loopsCompleted = 0;
    std::uint32_t tick = 0;
    std::vector<sim::Track> echoes;
    sim::Track live;
    std::vector<Frame> frames;
};

// The parts of a session file, as bytes. Separate so that their sizes can be measured.
std::vector<std::uint8_t> encodeInputs(const std::vector<sim::Track>& echoes, const sim::Track& live);
std::vector<std::uint8_t> encodeBaseline(const sim::Simulation& sim);
// Every entity in full on every second: the simplest form, 10 bytes per entity.
std::vector<std::uint8_t> encodeFramesFull(const std::vector<Frame>& frames);
// The first second in full, then only what changed, as small differences.
std::vector<std::uint8_t> encodeFramesDelta(const std::vector<Frame>& frames);
// The 5 s snapshots. Not part of the file (a load rebuilds them); for measuring only.
std::vector<std::uint8_t> encodeSnapshots(const sim::Simulation& sim);

// Writes the simulation as it is, with the recorded frames. Returns the file size, or
// nothing if the file could not be written.
std::optional<std::size_t> saveSession(const std::filesystem::path& file, const sim::Simulation& sim,
                                       const StateRecorder& recorder);

// Reads a session file. On failure returns nothing and says why in `error`. The saved
// baseline must equal the one this build generates from the config.
std::optional<Session> loadSession(const std::filesystem::path& file, std::string& error);

}  // namespace viewer
