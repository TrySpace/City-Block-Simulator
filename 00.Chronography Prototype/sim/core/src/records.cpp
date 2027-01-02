// What happened to whose day, kept for showing only: nothing in the world reads it.
#include "sim/simulation.h"
#include <algorithm>
#include <tuple>
#include <array>
#include "sim/random.h"
#include "sim/routes.h"

namespace sim {

void Simulation::recordTrail(std::size_t index, const Vec3i& was) {
    const bool off = entities_[index].state != EntityState::Neutral;
    auto& trail = trails_[index];
    const bool running = !trail.empty() && trail.back().tick + 1 == tick_ && !trail.back().ends;
    if (!off && !running) return;
    if (!trail.empty() && trail.back().tick >= tick_) return;  // played before
    if (!running) trail.push_back({tick_ - 1, was, true, false});
    const TrailPoint next{tick_, positions_[index], false, !off};
    // Straight on, or still standing: the last corner moves along instead of a new one.
    if (trail.size() >= 2 && !trail.back().starts) {
        const Vec3i a = trail[trail.size() - 2].at, b = trail.back().at, c = next.at;
        const std::int64_t abx = b.x - a.x, aby = b.y - a.y, bcx = c.x - b.x, bcy = c.y - b.y;
        const bool still = a == b && b == c;
        const bool straight = a.z == b.z && b.z == c.z && abx * bcy == aby * bcx && abx * bcx + aby * bcy > 0;
        if (still || straight) {
            trail.back() = next;
            return;
        }
    }
    trail.push_back(next);
}

void Simulation::recordChange(std::size_t i) {
    if (!living(i)) return;
    const Entity& entity = entities_[i];
    auto& list = changes_[i];
    if (!list.empty() && list.back().from >= tick_) return;  // played before
    PlanChange* open = !list.empty() && !list.back().over ? &list.back() : nullptr;
    const bool dead = entity.condition == Condition::Dead;
    if (entity.state == EntityState::Neutral && !dead) {
        if (open) open->over = true, open->until = tick_;
        return;
    }
    Upset why = Upset::Held;
    if (dead) why = Upset::Died;
    else if (entity.condition == Condition::Injured) why = Upset::Hurt;
    else if ((entity.state == EntityState::Returning || entity.state == EntityState::Confused) && open) {
        why = open->why;  // still getting back
    } else if (!obstacles_.empty() && (entity.state == EntityState::Returning || entity.state == EntityState::Confused)) {
        why = Upset::Blocked;
    }
    else if (moods_[i] & kSick) why = Upset::Ill;
    else if (entity.state == EntityState::GoingHome || entity.state == EntityState::Resting) why = Upset::BadNews;
    else if (entity.state == EntityState::CallingAmbulance || entity.state == EntityState::CallingFriend) why = Upset::Calling;
    else if (entity.state == EntityState::Knocked) why = Upset::Knocked;
    if (open && open->why == why) {
        open->until = std::max(open->until, tick_ + 1);
        return;
    }
    if (open) open->over = true, open->until = tick_;
    std::uint32_t until = tick_ + 1;
    const std::uint32_t day = loopTicks_ / config_.days, today = tick_ / day;
    if (why == Upset::Died) until = loopTicks_;
    else if (daysOff(why)) until = std::min(loopTicks_, (today + daysOff(why)) * day);
    list.push_back({tick_, until, why, false});
}

void Simulation::forgetRecords(std::uint32_t from) {
    std::erase_if(rifts_, [&](const Rift& r) { return r.tick >= from; });
    const std::uint32_t day = loopTicks_ / config_.days;
    for (auto& list : changes_) {
        while (!list.empty() && list.back().from >= from) list.pop_back();
        if (list.empty() || list.back().until < from) continue;
        // Still going on at the cut: how it ends is open again.
        PlanChange& last = list.back();
        last.over = false;
        const std::uint32_t days = daysOff(last.why);
        last.until = last.why == Upset::Died ? loopTicks_ : days ? std::min(loopTicks_, (last.from / day + days) * day) : from;
    }
    for (auto& trail : trails_) {
        while (!trail.empty() && trail.back().tick >= from) {
            const TrailPoint last = trail.back();
            trail.pop_back();
            // A straight stretch that reaches past the cut is kept up to it.
            if (!last.starts && !trail.empty() && trail.back().tick + 1 < from) {
                const Waypoint a{trail.back().tick, trail.back().at}, b{last.tick, last.at};
                trail.push_back({from - 1, tween(a, b, from - 1), false, false});
                break;
            }
        }
    }
}

}  // namespace sim
