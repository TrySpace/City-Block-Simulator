// Time rifts: what an Echo's actions came to, what they would come to, and taking back.
#include "sim/rifts.h"

#include <algorithm>

#include "sim/simulation.h"

namespace sim {
namespace {

bool same(const ActionResult& a, const ActionResult& b, std::int32_t within) {
    return a.done == b.done && a.condition == b.condition && a.struck == b.struck && distance(a.at, b.at) <= within;
}

}  // namespace

// The first time an action is played says what it does; from then on an Echo's is held to it.
void Simulation::judge(std::size_t track, std::uint32_t command, ActionResult result) {
    const bool redone = resolution_ && track == resolution_->track;
    const bool echo = track < echoes_.size() && !redone;
    if (redone) {
        const Command& now = echoes_[track].commands[command];
        for (Resolution::Action& action : resolution_->actions) {
            const Command& then = resolution_->original.commands[action.command];
            if (action.met || then.type != now.type || (now.onEntity() && then.a != now.a)) continue;
            if (!same(action.result, result, config_.sameSpot)) continue;
            action.met = true;
            break;
        }
    }
    // The present you, while a recording runs on under something new, is held to it as an Echo is.
    const bool replaying = track == echoes_.size() && tick_ <= replayUntil_;
    auto& results = (echo ? echoes_[track] : live_).results;
    const auto at = std::lower_bound(results.begin(), results.end(), command,
                                     [](const ActionResult& r, std::uint32_t n) { return r.command < n; });
    result.command = command;
    if (at == results.end() || at->command != command) {
        results.insert(at, result);
    } else if (replaying) {
        if (!same(*at, result, config_.sameSpot) && !broke_) broke_ = true, conflict_ = {tick_, false};
    } else if (!echo) {
        *at = result;
    } else if (!same(*at, result, config_.sameSpot)) {
        const Command& action = echoes_[track].commands[command];
        const Rift rift{static_cast<std::uint32_t>(track), command, tick_,
                        at->done && !result.done ? RiftWhy::NotDone : RiftWhy::Differs,
                        action.onEntity() ? static_cast<std::uint32_t>(action.a) : kNobody};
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
    // A rock, there or coming, may stop an Echo anywhere along its walk.
    const auto rocks = [](const Command& c) {
        return c.type == CommandType::Drop || c.type == CommandType::Lift || c.type == CommandType::PickUp ||
               c.type == CommandType::PutDown;
    };
    const auto any = [&](const Track& t) { return std::any_of(t.commands.begin(), t.commands.end(), rocks); };
    if (!echoes_.empty() && (any(live_) || std::any_of(echoes_.begin(), echoes_.end(), any))) last = loopTicks_;
    if (last <= tick_ || resolution_) return {};
    Simulation ahead = *this;
    ahead.forecasting_ = true;
    ahead.pending_.clear();
    ahead.rifts_.clear();
    while (ahead.tick_ < last) ahead.step();
    return std::move(ahead.rifts_);
}

std::uint32_t Simulation::causeOf(const Rift& rift) const {
    if (resolution_ || rift.tick == 0 || rift.tick > tick_) return 0;
    // Plays it again on a copy, standing still from `from`, and says whether the rift is gone.
    const auto avoids = [&](std::uint32_t from) {
        Simulation copy = *this;
        copy.forecasting_ = true;
        copy.pending_.clear();
        copy.takeBack(from);
        copy.queue(Command::move(0, 0));
        while (copy.tick_ < rift.tick) copy.step();
        return std::none_of(copy.rifts_.begin(), copy.rifts_.end(), [&](const Rift& r) {
            return r.track == rift.track && r.command == rift.command;
        });
    };
    if (!avoids(1)) return 0;
    std::uint32_t low = 1, high = std::min(rift.tick + 1, loopTicks_);  // low avoids it, high does not
    while (high - low > 1) {
        const std::uint32_t middle = low + (high - low) / 2;
        (avoids(middle) ? low : high) = middle;
    }
    return low;
}

bool Simulation::endingWouldRift() const {
    if (resolution_) return false;
    Simulation ahead = *this;
    ahead.forecasting_ = true;
    ahead.pending_.clear();
    ahead.queue(Command::move(0, 0));
    while (ahead.tick_ < loopTicks_) ahead.step();
    // Only one that something of yours brought about: there is nothing to do about the others.
    return std::any_of(ahead.rifts_.begin(), ahead.rifts_.end(), [&](const Rift& r) { return ahead.causeOf(r) != 0; });
}

void Simulation::takeBack(std::uint32_t from) {
    if (from == 0 || from > loopTicks_ || resolution_) return;
    auto& log = live_.commands;
    while (!log.empty() && log.back().tick >= from) log.pop_back();
    forgetFuture(from);
    forgetMeddling();
    unresolve(from);
    seekTo(std::min(from - 1, tick_));
}

// Whatever was worked out for `from` and later belongs to a future that no longer happens.
void Simulation::forgetFuture(std::uint32_t from) {
    Track& track = controlledTrack();
    const std::size_t commands = track.commands.size();
    next_[controlled()] = std::min(next_[controlled()], commands);
    while (!track.results.empty() && track.results.back().command >= commands) track.results.pop_back();
    // An Echo being done again keeps its way: each step of yours writes over it.
    if (!resolution_) {
        track.walked.resize(std::min<std::size_t>(track.walked.size(), from > 0 ? (from - 1) / kWalkSample : 0));
    }
    while (!snapshots_.empty() && snapshots_.back()->tick >= from) snapshots_.pop_back();
    forgetRecords(from);
}

bool Simulation::startResolving(const Rift& rift, std::uint32_t cause, std::uint32_t opened) {
    if (resolution_ || rift.track >= echoes_.size() || cause == 0 || rift.tick == 0) return false;
    const std::uint32_t trouble = std::min(cause, rift.tick) - 1;
    Resolution resolution{rift.track, rift.command, rift.tick, trouble > kRunUp ? trouble - kRunUp : 0, cause, opened,
                          echoes_[rift.track], {}};
    for (const ActionResult& result : resolution.original.results) {
        if (resolution.original.commands[result.command].tick > resolution.from) {
            resolution.actions.push_back({result.command, false, result});
        }
    }
    seekTo(resolution.from);
    resolution_ = std::move(resolution);
    auto& log = controlledTrack().commands;
    while (!log.empty() && log.back().tick > resolution_->from) log.pop_back();
    forgetFuture(resolution_->from + 1);
    return true;
}

std::optional<std::uint32_t> Simulation::tryReturn() {
    // Only on a noted tick, where its old way is known to the millimetre; and past a blocked
    // stretch, not before it.
    if (!resolution_ || tick_ <= resolution_->from || tick_ % kWalkSample != 0) return std::nullopt;
    if (resolution_->command == kNoCommand && tick_ <= resolution_->trouble) return std::nullopt;
    const Resolution& r = *resolution_;
    for (const Resolution::Action& action : r.actions) {
        const bool due = action.command == r.command || r.original.commands[action.command].tick <= tick_;
        if (due && !action.met) return std::nullopt;
    }
    const Vec3i there = walkedAt(config_, r.original, tick_);
    std::uint32_t body = kNoBody;  // the one it was in by now
    for (const ActionResult& result : r.original.results) {
        const Command& c = r.original.commands[result.command];
        if (c.tick > tick_ || !result.done) continue;
        if (c.type == CommandType::Possess) body = static_cast<std::uint32_t>(c.a);
        if (c.type == CommandType::Leave) body = kNoBody;
    }
    if (avatars_[r.track].body != body) return std::nullopt;
    // Where a level names a plate, a blocked way is made good by standing on it as before.
    if (r.command == kNoCommand && play() && play()->mendOn >= 0) {
        if (!onMendPlate(avatars_[r.track].position) || !onMendPlate(there)) return std::nullopt;
    } else if (distance(avatars_[r.track].position, there) > config_.sameSpot) {
        return std::nullopt;
    }

    // The redone track: what you did up to now, a step back onto the old way, and the rest of it.
    Track revised = echoes_[r.track];
    const auto add = [&](Command command) {
        command.tick = tick_ + 1;
        revised.commands.push_back(command);
    };
    Command heading = Command::move(0, 0);
    for (const Command& c : r.original.commands) {
        if (c.type == CommandType::Move && c.tick <= tick_) heading = c;
    }
    add(Command::place(there.x, there.y));
    add(heading);
    const auto resultOf = [&](std::uint32_t command) {
        return std::find_if(r.original.results.begin(), r.original.results.end(),
                            [&](const ActionResult& result) { return result.command == command; });
    };
    // An action done again is still held to what it first came to.
    std::vector<bool> taken(revised.results.size(), false);
    for (const Resolution::Action& action : r.actions) {
        if (!action.met) continue;
        const Command& then = r.original.commands[action.command];
        for (std::size_t i = 0; i < revised.results.size(); ++i) {
            const Command& now = revised.commands[revised.results[i].command];
            if (taken[i] || now.tick <= r.from || now.type != then.type ||
                (now.onEntity() && now.a != then.a) || !same(action.result, revised.results[i], config_.sameSpot)) {
                continue;
            }
            const std::uint32_t number = revised.results[i].command;
            revised.results[i] = action.result;
            revised.results[i].command = number;
            taken[i] = true;
            break;
        }
    }
    for (std::uint32_t n = 0; n < r.original.commands.size(); ++n) {
        const Command& c = r.original.commands[n];
        if (c.tick <= tick_) continue;
        const bool early = std::any_of(r.actions.begin(), r.actions.end(),
                                       [&](const Resolution::Action& a) { return a.command == n && a.met; });
        if (early) continue;
        if (const auto result = resultOf(n); result != r.original.results.end()) {
            revised.results.push_back(*result);
            revised.results.back().command = static_cast<std::uint32_t>(revised.commands.size());
        }
        revised.commands.push_back(c);
    }
    // Its way: as redone up to here, then as it was.
    revised.walked.resize(std::min<std::size_t>(revised.walked.size(), tick_ / kWalkSample));
    for (std::size_t i = tick_ / kWalkSample; i < r.original.walked.size(); ++i) {
        revised.walked.push_back(r.original.walked[i]);
    }
    revised.pathHash = 0;  // another way: worked out anew

    const std::uint32_t back = r.back, mismatches = mismatches_;
    std::vector<Resolved> resolved = std::move(resolved_);
    resolved.push_back({r.track, r.cause, r.original});
    echoes_[r.track] = std::move(revised);
    // Your record ends where you go back to. What was noted while the present you stood waiting,
    // and anything recorded later and then rewound past, is no part of it.
    while (!live_.commands.empty() && live_.commands.back().tick > back) live_.commands.pop_back();
    while (!live_.results.empty() && live_.results.back().command >= live_.commands.size()) live_.results.pop_back();
    const std::size_t noted = back > 0 ? (back - 1) / kWalkSample : 0;
    live_.walked.resize(std::min(live_.walked.size(), noted));
    resolution_.reset();
    load(std::move(echoes_), std::move(live_), loopsCompleted_);
    resolved_ = std::move(resolved);
    mismatches_ = mismatches;
    return back > 0 ? back - 1 : 0;
}

void Simulation::unresolve(std::uint32_t from) {
    bool any = false;
    // Newest first, so that an Echo done again twice ends as it was before both.
    for (std::size_t i = resolved_.size(); i-- > 0;) {
        if (resolved_[i].cause < from) continue;
        echoes_[resolved_[i].track] = std::move(resolved_[i].before);
        resolved_.erase(resolved_.begin() + static_cast<std::ptrdiff_t>(i));
        any = true;
    }
    if (!any) return;
    ++putBack_;
    // What has been played so far was played with them: play it again.
    const std::uint32_t at = std::min(tick_, from - 1);
    std::vector<Command> queued = std::move(pending_);
    pending_.clear();
    snapshots_.clear();
    forgetRecords(0);
    resetToStart();
    seekTo(at);
    pending_ = std::move(queued);
}

void Simulation::giveUp() {
    if (!resolution_) return;
    const std::uint32_t cause = resolution_->cause;
    echoes_[resolution_->track] = std::move(resolution_->original);
    resolution_.reset();
    snapshots_.clear();
    forgetRecords(0);
    resetToStart();
    while (!live_.commands.empty() && live_.commands.back().tick >= cause) live_.commands.pop_back();
    forgetFuture(cause);
    seekTo(cause - 1);
}

const RiftWatch::State& RiftWatch::update(const Simulation& sim) {
    if (sim.resolving()) {
        reset();
        return state_;
    }
    const std::uint32_t now = sim.tick();
    // Gone back to before it opened: it is still to come, and the clock is free. What only your
    // walking did is not foreseen: it is gone until it happens again.
    if (state_.stage == Stage::Open && now < state_.opened) {
        if (state_.walked) state_ = {};
        else state_.stage = Stage::Coming;
    }
    std::size_t actions = 0;
    std::uint32_t latest = 0;
    CommandType kind = CommandType::Move;
    for (const Command& c : sim.liveTrack().commands) {
        if (c.tick > now || !c.touchesWorld()) continue;
        ++actions;
        latest = c.tick;
        kind = c.type;
    }
    if (sim.loopsCompleted() != loop_) {
        reset();
        loop_ = sim.loopsCompleted();
    }
    if (actions != actions_ || latest != latest_) {
        const std::vector<Rift> coming = actions == 0 ? std::vector<Rift>{} : sim.foresee();
        const bool fresh = std::any_of(coming.begin(), coming.end(), [&](const Rift& r) {
            return std::find(seen_.begin(), seen_.end(), r) == seen_.end();
        });
        if (coming.empty()) {
            if (!state_.walked) state_ = {};
        } else {
            if (state_.stage == Stage::Calm) state_.cause = latest;
            // A hold and a rock can be undone again; a blast cannot.
            if (fresh && kind == CommandType::Explode) {
                state_.stage = Stage::Open;
                state_.cause = latest;
                state_.opened = now;
            } else if (state_.stage != Stage::Open) {
                state_.stage = Stage::Coming;
            }
            state_.rift = coming.front();
        }
        seen_ = coming;
        actions_ = actions;
        latest_ = latest;
    }
    // What has taken effect is a rift, whatever the forecast said, and also where only your
    // walking or standing somewhere did it.
    for (const Rift& rift : sim.rifts()) {
        if (rift.tick > now) continue;
        if (state_.stage != Stage::Open) {
            if (notMine_ == rift) continue;
            std::uint32_t cause = sim.causeOf(rift);
            if (cause == 0) cause = state_.stage == Stage::Coming ? state_.cause : latest;
            if (cause == 0) {  // nothing of yours in this loop did it
                notMine_ = rift;
                continue;
            }
            state_.cause = cause;
            state_.walked = std::none_of(sim.liveTrack().commands.begin(), sim.liveTrack().commands.end(),
                                         [&](const Command& c) { return c.tick == cause && c.touchesWorld(); });
            state_.opened = now;
            state_.stage = Stage::Open;
        }
        state_.rift = rift;
        break;
    }
    return state_;
}

}  // namespace sim
