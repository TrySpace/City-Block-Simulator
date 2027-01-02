// Time rifts: noticing that something an Echo did no longer comes out as it did.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "sim/player.h"

namespace sim {

class Simulation;

enum class RiftWhy : std::uint8_t {
    NotDone = 0,  // the Echo can no longer do it
    Differs = 1,  // it does it, with another result
    Blocked = 2,  // it cannot walk the way it walked
};
inline constexpr std::uint32_t kNoCommand = 0xFFFFFFFF;

// One action of an Echo that did not come out as it did when it was first played.
struct Rift {
    std::uint32_t track = 0;    // which Echo, oldest first
    std::uint32_t command = 0;  // number in its track; kNoCommand for a blocked way
    std::uint32_t tick = 0;
    RiftWhy why = RiftWhy::NotDone;
    std::uint32_t subject = 0xFFFFFFFF;  // the entity it was done to; kNobody for a blast
    friend bool operator==(const Rift&, const Rift&) = default;
};

// A rift being resolved: you are the Echo it concerns until that has done again what it did and
// is back on its way.
struct Resolution {
    struct Action {
        std::uint32_t command = 0;  // number in the original track
        bool met = false;           // done again with the same result
        ActionResult result;        // what it has to come to
    };
    std::uint32_t track = 0;    // the Echo taken over
    std::uint32_t command = 0;  // the action the rift is about; kNoCommand for a blocked way
    std::uint32_t trouble = 0;  // the tick of the rift
    std::uint32_t from = 0;     // the tick you took over on
    std::uint32_t cause = 0;    // of your doing that caused it
    std::uint32_t back = 0;     // where you return to: the tick you were spat out on
    Track original;
    std::vector<Action> actions;  // those of the Echo after `from`
};
inline constexpr std::uint32_t kRunUp = 3 * 30;  // ticks before the trouble that you take over

// Follows the live player's doings and says whether they open a time rift. Something that can
// still be undone (a hold) warns first and opens when it takes effect; anything else opens at once.
class RiftWatch {
public:
    enum class Stage : std::uint8_t { Calm, Coming, Open };
    struct State {
        Stage stage = Stage::Calm;
        Rift rift;                // the earliest one
        std::uint32_t cause = 0;  // the tick of the live action that did it
        std::uint32_t opened = 0;  // the tick on which it opened
        bool earlier = false;     // left from an earlier loop: nothing to take back
    };
    // Call after every step, seek or take-back.
    const State& update(const Simulation& sim);
    const State& state() const { return state_; }
    // Lets a rift left from an earlier loop be, for the rest of this loop.
    void dismiss() {
        dismissed_ = loop_;
        state_ = {};
    }
    // Forgets what it has seen, but not what was dismissed. A new world needs a new watch.
    void reset() {
        const auto dismissed = dismissed_;
        *this = {};
        dismissed_ = dismissed;
    }

private:
    State state_;
    std::vector<Rift> seen_;  // the last forecast
    std::size_t actions_ = 0;  // live actions played when it was made
    std::uint32_t latest_ = 0;  // tick of the last of them
    std::uint32_t loop_ = 0;
    std::optional<std::uint32_t> dismissed_;  // the loop in which one was let be
};

}  // namespace sim
