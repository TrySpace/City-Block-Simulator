// Time rifts: noticing that something an Echo did no longer comes out as it did.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace sim {

class Simulation;

enum class RiftWhy : std::uint8_t {
    NotDone = 0,  // the Echo can no longer do it
    Differs = 1,  // it does it, with another result
};

// One action of an Echo that did not come out as it did when it was first played.
struct Rift {
    std::uint32_t track = 0;    // which Echo, oldest first
    std::uint32_t command = 0;  // number in its track
    std::uint32_t tick = 0;
    RiftWhy why = RiftWhy::NotDone;
    std::uint32_t subject = 0xFFFFFFFF;  // the entity it was done to; kNobody for a blast
    friend bool operator==(const Rift&, const Rift&) = default;
};

// Follows the live player's doings and says whether they open a time rift. Something that can
// still be undone (a hold) warns first and opens when it takes effect; anything else opens at once.
class RiftWatch {
public:
    enum class Stage : std::uint8_t { Calm, Coming, Open };
    struct State {
        Stage stage = Stage::Calm;
        Rift rift;                // the earliest one
        std::uint32_t cause = 0;  // the tick of the live action that did it
    };
    // Call after every step, seek or take-back.
    const State& update(const Simulation& sim);
    const State& state() const { return state_; }
    void reset() { *this = {}; }

private:
    State state_;
    std::vector<Rift> seen_;  // the last forecast
    std::size_t actions_ = 0;  // live actions played when it was made
    std::uint32_t latest_ = 0;  // tick of the last of them
    std::uint32_t loop_ = 0;
};

}  // namespace sim
