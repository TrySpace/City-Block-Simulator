// What is dropped in the way: entities walk round it, players are stopped by it.
#include <algorithm>
#include <cmath>

#include "sim/simulation.h"

namespace sim {
namespace {

bool within(const Obstacle& o, const Vec3i& p) {
    return floorOf(o.at) == floorOf(p) && distance({o.at.x, o.at.y, p.z}, p) < o.radius;
}

}  // namespace

bool Simulation::obstructed(const Vec3i& at) const {
    return std::any_of(obstacles_.begin(), obstacles_.end(), [&](const Obstacle& o) { return within(o, at); });
}

// Pushed out to the rim, so that a way through it is walked round it. The plan is untouched.
void Simulation::slideRound(std::size_t index) {
    Vec3i& p = positions_[index];
    for (const Obstacle& o : obstacles_) {
        if (!within(o, p)) continue;
        const std::int64_t away = distance({o.at.x, o.at.y, p.z}, p);
        // Right in the middle there is no side yet: each takes its own.
        const std::int64_t dx = away ? p.x - o.at.x : (index % 2 ? 1 : -1);
        const std::int64_t dy = away ? p.y - o.at.y : 0;
        const std::int64_t length = away ? away : 1;
        const std::int32_t edge = config_.mapSizeMetres * 1000;
        p.x = static_cast<std::int32_t>(std::clamp<std::int64_t>(o.at.x + dx * o.radius / length, 0, edge));
        p.y = static_cast<std::int32_t>(std::clamp<std::int64_t>(o.at.y + dy * o.radius / length, 0, edge));
    }
}

// Stopped at the rim. Whoever it was dropped on can still step out.
void Simulation::walkAvatar(Avatar& avatar) {
    if (avatar.body != kNoBody) {
        walkBody(avatar);
        return;
    }
    const Vec3i before = avatar.position;
    walk(config_, avatar);
    if (!obstacles_.empty() && obstructed(avatar.position) && !obstructed(before)) avatar.position = before;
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
    } else if (!echo) {
        walked[sample] = here;
    } else if (distance(walked[sample], here) > kSameSpot) {
        const auto same = [&](const Rift& r) { return r.track == track && r.why == RiftWhy::Blocked; };
        if (std::none_of(rifts_.begin(), rifts_.end(), same)) {
            rifts_.push_back({static_cast<std::uint32_t>(track), kNoCommand, tick_, RiftWhy::Blocked, kNobody});
        }
    }
}

}  // namespace sim
