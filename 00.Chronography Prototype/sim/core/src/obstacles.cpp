// What is dropped in the way: nobody walks into it. Entities look for another way and wait if
// there is none; players are stopped by it.
#include <algorithm>
#include <cmath>

#include "sim/simulation.h"

namespace sim {
namespace {

constexpr std::uint32_t kLook = 90;          // how far ahead a walker notices a rock, in ticks
constexpr std::uint32_t kStride = 5;         // how finely a way ahead is looked at
constexpr std::int32_t kPassStep = 400;      // how finely a way is tried against the rocks, mm

bool within(const Obstacle& o, const Vec3i& p) {
    if (floorOf(o.at) != floorOf(p)) return false;
    const std::int64_t dx = p.x - o.at.x, dy = p.y - o.at.y;
    return dx * dx + dy * dy < static_cast<std::int64_t>(o.radius) * o.radius;
}

bool walking(EntityState state) {
    return state == EntityState::Neutral || state == EntityState::Returning || state == EntityState::SeekingCare ||
           state == EntityState::GoingHome;
}

bool hits(const std::vector<Obstacle>& rocks, const Vec3i& p) {
    return std::any_of(rocks.begin(), rocks.end(), [&](const Obstacle& o) { return within(o, p); });
}

}  // namespace

bool Simulation::passes(const std::vector<Obstacle>& rocks, Vec3i from, const std::vector<Vec3i>& way) {
    for (const Vec3i& to : way) {
        const std::int64_t steps = distance(from, to) / kPassStep + 1;
        for (std::int64_t s = 1; s <= steps; ++s) {
            const Vec3i p{static_cast<std::int32_t>(from.x + (static_cast<std::int64_t>(to.x) - from.x) * s / steps),
                          static_cast<std::int32_t>(from.y + (static_cast<std::int64_t>(to.y) - from.y) * s / steps),
                          from.z};
            if (hits(rocks, p)) return false;
        }
        from = to;
    }
    return true;
}

bool Simulation::obstructed(const Vec3i& at) const { return hits(obstacles_, at); }

// Whoever a rock was dropped on can walk out from under it, so that one does not count.
std::vector<Obstacle> Simulation::rocksFrom(const Vec3i& from) const {
    std::vector<Obstacle> rocks;
    for (const Obstacle& o : obstacles_) {
        if (!within(o, from)) rocks.push_back(o);
    }
    return rocks;
}

// Where there is no map, a way is a straight line: step round the side of what it crosses.
std::vector<Vec3i> Simulation::roundRocks(const Vec3i& from, const Vec3i& to) const {
    std::vector<Vec3i> way;
    Vec3i here = from;
    const std::int32_t edge = config_.mapSizeMetres * 1000;
    for (const Obstacle& o : rocksFrom(from)) {
        if (passes({o}, here, {to})) continue;
        const std::int64_t dx = to.x - here.x, dy = to.y - here.y;
        const std::int64_t length = std::max<std::int64_t>(1, distance(here, {to.x, to.y, here.z}));
        // Which side of the line the middle is on: pass on the other one.
        const std::int64_t side = dx * (o.at.y - here.y) - dy * (o.at.x - here.x) > 0 ? -1 : 1;
        const std::int64_t out = o.radius * 3 / 2;
        const Vec3i corner{static_cast<std::int32_t>(std::clamp<std::int64_t>(o.at.x - side * dy * out / length, 0, edge)),
                           static_cast<std::int32_t>(std::clamp<std::int64_t>(o.at.y + side * dx * out / length, 0, edge)),
                           here.z};
        way.push_back(corner);
        here = corner;
    }
    way.push_back(to);
    return way;
}

bool Simulation::reachable(const Vec3i& from, const Vec3i& to) const {
    if (!nav_) return true;
    nav_->avoid(obstacles_);
    const bool yes = nav_->joined(from, to);
    nav_->rest();
    return yes;
}

bool Simulation::planClear(std::size_t index, std::uint32_t from) const {
    const std::uint32_t until = std::min(from + kLook, loopTicks_);
    for (std::uint32_t t = from; t <= until; t += kStride) {
        if (obstructed(plannedPosition(index, t))) return false;
    }
    return true;
}

bool Simulation::blockedAhead(std::size_t index) const {
    const Vec3i here = positions_[index];
    const auto rocks = rocksFrom(here);
    if (rocks.empty()) return false;
    const EntityState state = entities_[index].state;
    for (std::uint32_t t = tick_ + kStride; t <= std::min(tick_ + kLook, loopTicks_); t += kStride) {
        Vec3i p;
        if (state == EntityState::Neutral) {
            p = plannedPosition(index, t);
        } else if (ways_[index] && t < ways_[index]->back().tick) {
            const std::uint32_t segment = segmentAt(*ways_[index], t);
            p = tween((*ways_[index])[segment], (*ways_[index])[segment + 1], t);
        } else {
            p = ways_[index] ? ways_[index]->back().position : alongMotion(motions_[index], t);
        }
        if (hits(rocks, p)) return true;
    }
    return false;
}

void Simulation::pause(std::size_t index) { halt(index, entities_[index].state, kWaitTicks); }

void Simulation::walkOn(std::size_t index) {
    const bool home = entities_[index].state == EntityState::GoingHome;
    const std::int64_t speed = (*types_)[entities_[index].type].catchUp;
    const Vec3i target = home ? homeOf(index) : careTarget(index);
    std::vector<Vec3i> way = wayBetween(positions_[index], target);
    if (!passes(rocksFrom(positions_[index]), positions_[index], way)) {
        pause(index);
        return;
    }
    sendAlong(index, std::move(way), home ? speed : std::max<std::int64_t>(1, speed / 2), 0);
}

// Looked at a few times a second, not all on the same tick, and within the tick's allowance
// of searches: whoever has to wait for its turn stops at the rock until then.
void Simulation::reroute(std::size_t index) {
    const EntityState state = entities_[index].state;
    if ((tick_ + index) % kStride != 0 || !walking(state) || !maySearch() || !blockedAhead(index)) return;
    if (state == EntityState::Neutral || state == EntityState::Returning) startReturn(index);
    else walkOn(index);
}

void Simulation::stopAtRocks(std::size_t index, const Vec3i& was) {
    const EntityState state = entities_[index].state;
    if (!walking(state) || !obstructed(positions_[index]) || obstructed(was)) return;
    positions_[index] = was;
    if (state == EntityState::Neutral || state == EntityState::Returning) halt(index, EntityState::Confused, kStride);
    else halt(index, state, kStride);
}

// Stopped at the rim. Whoever it was dropped on can still step out.
void Simulation::walkAvatar(Avatar& avatar) {
    if (avatar.body != kNoBody) {
        walkBody(avatar);
        return;
    }
    const Vec3i before = avatar.position;
    walk(config_, avatar);
    avatar.position = throughWalls(before, avatar.position);
    if (!obstacles_.empty() && obstructed(avatar.position) && !obstructed(before)) {
        noteKeptOut(static_cast<std::size_t>(&avatar - avatars_.data()), avatar.position);
        avatar.position = before;
    }
}

// The first play of a track says where it gets to; from then on an Echo is held to that.
void Simulation::noteWalk(std::size_t track) {
    const bool redone = resolution_ && track == resolution_->track;
    const bool echo = track < echoes_.size() && !redone;
    auto& walked = (track < echoes_.size() ? echoes_[track] : live_).walked;
    const std::size_t sample = tick_ / kWalkSample - 1;
    const Vec3i here = avatars_[track].position;
    if (sample >= walked.size()) {
        walked.resize(sample, here);
        walked.push_back(here);
    } else if (track == echoes_.size() && tick_ <= replayUntil_) {
        if (distance(walked[sample], here) > config_.sameSpot && !broke_) broke_ = true, conflict_ = {tick_, true};
    } else if (!echo) {
        walked[sample] = here;
    } else if (distance(walked[sample], here) > config_.sameSpot) {
        const auto same = [&](const Rift& r) { return r.track == track && r.why == RiftWhy::Blocked; };
        if (std::none_of(rifts_.begin(), rifts_.end(), same)) {
            rifts_.push_back({static_cast<std::uint32_t>(track), kNoCommand, tick_, RiftWhy::Blocked, kNobody});
        }
    }
}

}  // namespace sim
