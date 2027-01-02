// Time rifts: what an Echo's actions came to, what they would come to, and taking back.
#include "sim/rifts.h"

#include <algorithm>

#include "sim/simulation.h"

namespace sim {
namespace {

bool same(const ActionResult& a, const ActionResult& b) {
    return a.done == b.done && a.condition == b.condition && a.struck == b.struck && distance(a.at, b.at) <= kSameSpot;
}

}  // namespace

// The first time an action is played says what it does; from then on an Echo's is held to it.
void Simulation::judge(std::size_t track, std::uint32_t command, ActionResult result) {
    const bool echo = track < echoes_.size();
    auto& results = (echo ? echoes_[track] : live_).results;
    const auto at = std::lower_bound(results.begin(), results.end(), command,
                                     [](const ActionResult& r, std::uint32_t n) { return r.command < n; });
    result.command = command;
    if (at == results.end() || at->command != command) {
        results.insert(at, result);
    } else if (!echo) {
        *at = result;
    } else if (!same(*at, result)) {
        const Command& action = echoes_[track].commands[command];
        const Rift rift{static_cast<std::uint32_t>(track), command, tick_,
                        at->done && !result.done ? RiftWhy::NotDone : RiftWhy::Differs,
                        action.type == CommandType::Explode ? kNobody : static_cast<std::uint32_t>(action.a)};
        const auto known = [&](const Rift& r) { return r.track == rift.track && r.command == command; };
        if (std::none_of(rifts_.begin(), rifts_.end(), known)) rifts_.push_back(rift);
    }
}

std::vector<Rift> Simulation::foresee() const {
    std::uint32_t last = 0;  // the last tick on which an Echo still does something
    for (const Track& track : echoes_) {
        for (const Command& c : track.commands) {
            if (c.touchesWorld() && c.tick > tick_) last = std::max(last, std::min(c.tick, loopTicks_));
        }
    }
    if (last == 0) return {};
    Simulation ahead = *this;
    ahead.forecasting_ = true;
    ahead.pending_.clear();
    ahead.rifts_.clear();
    while (ahead.tick_ < last) ahead.step();
    return std::move(ahead.rifts_);
}

void Simulation::takeBack(std::uint32_t from) {
    if (from == 0 || from > loopTicks_) return;
    auto& log = live_.commands;
    while (!log.empty() && log.back().tick >= from) log.pop_back();
    forgetFuture(from);
    seekTo(std::min(from - 1, tick_));
}

// Whatever was worked out for `from` and later belongs to a future that no longer happens.
void Simulation::forgetFuture(std::uint32_t from) {
    const std::size_t commands = live_.commands.size();
    next_.back() = std::min(next_.back(), commands);
    while (!live_.results.empty() && live_.results.back().command >= commands) live_.results.pop_back();
    while (!snapshots_.empty() && snapshots_.back()->tick >= from) snapshots_.pop_back();
    forgetRecords(from);
}

const RiftWatch::State& RiftWatch::update(const Simulation& sim) {
    const std::uint32_t now = sim.tick();
    std::size_t actions = 0;
    std::uint32_t latest = 0;
    CommandType kind = CommandType::Move;
    for (const Command& c : sim.liveTrack().commands) {
        if (c.tick > now || !c.touchesWorld()) continue;
        ++actions;
        latest = c.tick;
        kind = c.type;
    }
    if (actions == 0 || sim.loopsCompleted() != loop_) {
        reset();
        loop_ = sim.loopsCompleted();
        if (actions == 0) return state_;
    }
    if (actions != actions_ || latest != latest_) {
        const std::vector<Rift> coming = sim.foresee();
        const bool fresh = std::any_of(coming.begin(), coming.end(), [&](const Rift& r) {
            return std::find(seen_.begin(), seen_.end(), r) == seen_.end();
        });
        if (coming.empty()) {
            state_ = {};
        } else {
            if (state_.stage == Stage::Calm) state_.cause = latest;
            // Only a hold can be undone again, by letting go.
            if (fresh && kind != CommandType::Hold && kind != CommandType::Release) {
                state_.stage = Stage::Open;
                state_.cause = latest;
            } else if (state_.stage != Stage::Open) {
                state_.stage = Stage::Coming;
            }
            state_.rift = coming.front();
        }
        seen_ = coming;
        actions_ = actions;
        latest_ = latest;
    }
    // What has taken effect is a rift, whatever the forecast said.
    for (const Rift& rift : sim.rifts()) {
        if (rift.tick > now) continue;
        if (state_.stage == Stage::Calm) state_.cause = latest;
        state_.stage = Stage::Open;
        state_.rift = rift;
        break;
    }
    return state_;
}

}  // namespace sim
