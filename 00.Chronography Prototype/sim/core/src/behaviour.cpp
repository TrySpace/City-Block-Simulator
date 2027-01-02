// What entities do when something takes them off their plan, and how they get back to it.
#include "sim/simulation.h"
#include <algorithm>
#include <tuple>
#include <array>
#include "hash.h"
#include "sim/random.h"
#include "sim/routes.h"

namespace sim {

std::vector<Vec3i> Simulation::wayBetween(const Vec3i& from, const Vec3i& to) const {
    if (!nav_) return obstacles_.empty() ? std::vector<Vec3i>{to} : roundRocks(from, to);
    ++searches_;
    if (!obstacles_.empty()) nav_->avoid(obstacles_);
    std::vector<Vec3i> way = wayOnGround(ground(), from, to, nav_->anchorNear(to, 3'000));
    nav_->rest();
    return way;
}

void Simulation::sendAlong(std::size_t index, std::vector<Vec3i> way, std::int64_t speed, std::uint32_t arrive) {
    const Vec3i here = positions_[index];
    ways_[index].reset();
    if (way.size() == 1) {
        const auto needed = static_cast<std::uint32_t>(distance(here, way[0]) / speed + 1);
        motions_[index] = {{tick_, here}, {std::max(tick_ + needed, arrive), way[0]}};
        return;
    }
    auto points = std::make_shared<std::vector<Waypoint>>();
    points->push_back({tick_, here});
    std::int64_t walked = 0;
    Vec3i last = here;
    for (const Vec3i& p : way) {
        walked += distance(last, p);
        last = p;
        const auto at = static_cast<std::uint32_t>(tick_ + walked / speed + 1);
        if (at > points->back().tick) points->push_back({at, p});
        else points->back().position = p;
    }
    if (arrive > points->back().tick) points->push_back({arrive, last});
    ways_[index] = std::move(points);
    followWay(index);
}

void Simulation::followWay(std::size_t index) {
    const auto& way = *ways_[index];
    std::size_t s = 1;
    while (s + 1 < way.size() && way[s].tick <= tick_) ++s;
    motions_[index] = {way[s - 1], way[s]};
}

std::uint32_t Simulation::arrival(std::size_t index) const {
    return ways_[index] ? ways_[index]->back().tick : motions_[index].to.tick;
}

void Simulation::apply(std::size_t track, std::size_t number) {
    const Command& command = (track < echoes_.size() ? echoes_[track] : live_).commands[number];
    if (!command.touchesWorld()) {  // moving the player
        steer(avatars_[track], command);
        return;
    }
    judge(track, static_cast<std::uint32_t>(number), act(track, command));
}

ActionResult Simulation::act(std::size_t track, const Command& command) {
    ActionResult result;
    if (command.type == CommandType::Possess) return possess(avatars_[track], static_cast<std::uint32_t>(command.a));
    if (command.type == CommandType::Leave) {
        result.done = leaveBody(avatars_[track]);
        return result;
    }
    if (command.type == CommandType::PickUp) return pickUp(track);
    if (command.type == CommandType::PutDown) return putDown(track);
    if (command.type == CommandType::Drop) {
        result.at = {command.a, command.b, command.moveX * kFloorHeight};
        result.done = command.c > 0 && obstacles_.size() < kMaxObstacles;
        if (result.done) obstacles_.push_back({result.at, command.c});
        return result;
    }
    if (command.type == CommandType::Lift) {
        const Vec3i at{command.a, command.b, command.moveX * kFloorHeight};
        const auto found = std::find_if(obstacles_.begin(), obstacles_.end(), [&](const Obstacle& o) {
            return floorOf(o.at) == command.moveX && distance(o.at, at) <= o.radius && !isBlock(o);
        });
        result.done = found != obstacles_.end();
        if (result.done) {
            result.at = found->at;
            obstacles_.erase(found);
        }
        return result;
    }
    if (command.type == CommandType::Explode) {
        result.struck = explode(command);
        result.done = result.struck != kHashStart;
        return result;
    }
    const auto id = static_cast<std::size_t>(command.a);
    if (id >= entities_.size()) return result;
    result.condition = static_cast<std::uint8_t>(entities_[id].condition);
    result.at = positions_[id];
    const bool held = entities_[id].state == EntityState::Held;
    if (command.type == CommandType::Hold) {
        const bool can = entities_[id].condition != Condition::Dead && entities_[id].state != EntityState::Possessed;
        result.done = !held && can;
        if (can) halt(id, EntityState::Held, 0);
    } else if (command.type == CommandType::Release) {
        result.done = held;
        if (held) recover(id);
    }
    return result;
}

std::uint64_t Simulation::explode(const Command& command) {
    std::uint64_t struck = kHashStart;
    const Vec3i centre{command.a, command.b, 0};
    const int floor = command.moveX;  // an explosion stays on its floor
    const std::int64_t radius = command.c;
    const std::int32_t edge = config_.mapSizeMetres * 1000;
    std::vector<std::size_t> dead;  // killed by this blast
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        const Vec3i from = positions_[i];
        const std::int64_t away = distance(centre, from);
        if (away > radius || floorOf(from) != floor) continue;
        const TypeInfo& type = (*types_)[entities_[i].type];
        if (type.fixed) continue;  // too heavy to be thrown
        // Thrown outwards, further the closer to the centre, at most 5 metres.
        const std::int64_t push = std::min<std::int64_t>(radius - away, 5000);
        const std::int64_t dx = away == 0 ? 1 : static_cast<std::int64_t>(from.x) - centre.x;
        const std::int64_t dy = away == 0 ? 0 : static_cast<std::int64_t>(from.y) - centre.y;
        const std::int64_t length = away == 0 ? 1 : away;
        Vec3i to{static_cast<std::int32_t>(std::clamp<std::int64_t>(from.x + dx * push / length, 0, edge)),
                 static_cast<std::int32_t>(std::clamp<std::int64_t>(from.y + dy * push / length, 0, edge)), from.z};
        if (nav_) to = nav_->stopBefore(from, to);  // thrown against a wall, not into it
        knock(i, to);
        const auto noted = [&] { struck = mix(mix(struck, static_cast<std::uint32_t>(i)), static_cast<std::uint64_t>(entities_[i].condition)); };

        // The living are hurt by closeness: the inner third kills, the middle third injures.
        if (!living(i) || entities_[i].condition == Condition::Dead) {
            noted();
            continue;
        }
        if (away * 3 > radius) moods_[i] |= kShaken;
        if (away * 3 <= radius) {
            entities_[i].condition = Condition::Dead;
            dead.push_back(i);
        } else if (away * 3 <= radius * 2) {
            entities_[i].condition = Condition::Injured;
        }
        noted();
    }
    if (!dead.empty()) reactToDeaths({centre.x, centre.y, floor * kFloorHeight}, radius, dead);
    return struck;
}

// Those just outside the blast saw it: they are distressed, and people phone for an
// ambulance or a friend. Friends of the dead get the bad news wherever they are, grieve and
// go home. Only those the blast itself left alone act on it. Which of these someone can do
// is set by their type.
void Simulation::reactToDeaths(const Vec3i& centre, std::int64_t radius, const std::vector<std::size_t>& dead) {
    for (const std::size_t victim : dead) {
        for (const std::uint32_t other : friends_[victim]) {
            if (other == kNoFriend || entities_[other].condition == Condition::Dead) continue;
            if (!(*types_)[entities_[other].type].grieves) continue;
            moods_[other] |= kGrieving;
            if (canAct(other)) goHome(other);
        }
    }
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        if (!living(i) || entities_[i].condition == Condition::Dead) continue;
        const std::int64_t away = distance(centre, positions_[i]);
        if (away <= radius || away > radius + kWitnessReach || floorOf(positions_[i]) != floorOf(centre)) continue;
        moods_[i] |= kDistressed;
        if (!(*types_)[entities_[i].type].phones || !canAct(i)) continue;
        halt(i, i % 3 == 0 ? EntityState::CallingAmbulance : EntityState::CallingFriend, kCallTicks);
    }
}

bool Simulation::canAct(std::size_t i) const {
    const Entity& e = entities_[i];
    return e.condition == Condition::Healthy && (e.state == EntityState::Neutral || e.state == EntityState::Returning);
}

void Simulation::halt(std::size_t i, EntityState state, std::uint32_t ticks) {
    entities_[i].state = state;
    ways_[i].reset();
    motions_[i] = {{tick_, positions_[i]}, {tick_ + ticks, positions_[i]}};
}

void Simulation::knock(std::size_t i, const Vec3i& to) {
    entities_[i].state = EntityState::Knocked;
    ways_[i].reset();
    motions_[i] = {{tick_, positions_[i]}, {tick_ + kKnockTicks, to}};
}

void Simulation::recover(std::size_t i) {
    if (entities_[i].condition == Condition::Injured) seekCare(i);
    else startReturn(i);
}

void Simulation::goHome(std::size_t i) {
    walkTo(i, homeOf(i), (*types_)[entities_[i].type].catchUp, EntityState::GoingHome);
}

void Simulation::walkTo(std::size_t index, const Vec3i& target, std::int64_t speed, EntityState state) {
    entities_[index].state = state;
    sendAlong(index, wayBetween(positions_[index], target), speed, 0);
}

// The injured who seek medical help go to the hospital, to the nearest clinic, or home for a
// plaster: which of the three is fixed per entity by the seed. Others go home.
Vec3i Simulation::careTarget(std::size_t index) const {
    Vec3i target = homeOf(index);
    const auto choice = Random(config_.seed ^ (index * 0x2545F4914F6CDD1DULL)).next() % 3;
    const TypeInfo& type = (*types_)[entities_[index].type];
    if (type.medical && choice != 2) {
        const Role wanted = choice == 0 ? Role::Hospital : Role::Clinic;
        std::int64_t best = -1;
        for (const Place& place : places_) {
            const std::int64_t away = distance(positions_[index], place.position);
            if ((*types_)[place.type].role == wanted && (best < 0 || away < best)) {
                best = away;
                // Inside, if the building can be gone into.
                const auto p = static_cast<std::size_t>(&place - places_.data());
                target = rooms_.empty() ? place.position : rooms_[p].centre;
                if (const Interior* interior = interiorAt(interiors_, static_cast<int>(p))) {
                    // The room that what is wrong with them calls for.
                    const bool sick = (moods_[index] & kSick) != 0;
                    const bool hurt = entities_[index].condition == Condition::Injured;
                    const RoomKind kind = hurt ? (sick ? RoomKind::IntensiveCare : RoomKind::Emergency)
                                          : sick ? RoomKind::Ward
                                                 : RoomKind::Reception;
                    const Interior& in = *interior;
                    const Chamber& c = in.chambers[static_cast<std::size_t>(chamberFor(in, kind, index))];
                    // Each their own spot in it.
                    const auto spread = [&](std::int32_t half, std::uint64_t salt) {
                        return half == 0 ? 0 : static_cast<std::int32_t>(Random(index * salt).next() % (2 * half + 1)) - half;
                    };
                    target = {c.centre.x + spread(c.halfX, 0x9E3779B1), c.centre.y + spread(c.halfY, 0x85EBCA6B), c.centre.z};
                }
            }
        }
    }
    return target;
}

// Limping is half walking speed.
void Simulation::seekCare(std::size_t index) {
    const std::int32_t speed = std::max(1, (*types_)[entities_[index].type].catchUp / 2);
    walkTo(index, careTarget(index), speed, EntityState::SeekingCare);
}

// Finds the earliest tick on which the entity can be where its plan says, running there, and
// sends it. A way round things is longer than the straight line, so a meeting point that
// turns out too far is tried again later. If it cannot even get home before the loop ends,
// it heads for home and stays "Returning" until the loop restarts.
void Simulation::startReturn(std::size_t index) {
    constexpr std::uint32_t kStride = 5;  // how finely meeting times are tried
    const Vec3i here = positions_[index];
    const std::int64_t speed = (*types_)[entities_[index].type].catchUp;
    const auto route = routeOf(index);
    entities_[index].state = EntityState::Returning;

    std::uint32_t segment = segmentAt(route, tick_);
    int searches = 0;
    // With rocks about: meet where the plan is clear, by a way that misses them.
    const auto rocks = rocksFrom(here);
    const auto misses = [&](const std::vector<Vec3i>& way) { return rocks.empty() || passes(rocks, here, way); };
    // With rocks about, look only so far ahead, and try again later.
    const std::uint32_t until = obstacles_.empty() ? loopTicks_ : std::min(loopTicks_, tick_ + kMeetHorizon);
    for (std::uint32_t meet = tick_; meet < until && searches < 4;) {
        meet = std::min(meet + kStride, loopTicks_);
        while (route[segment + 1].tick < meet) ++segment;
        const Vec3i there = tween(route[segment], route[segment + 1], meet);
        if (distance(here, there) > speed * (meet - tick_)) continue;
        if (!obstacles_.empty() && (!planClear(index, meet) || !reachable(here, there))) continue;
        std::vector<Vec3i> way = wayBetween(here, there);
        ++searches;
        const std::int64_t length = lengthOf(here, way);
        if (length <= speed * (meet - tick_) && misses(way)) {
            sendAlong(index, std::move(way), speed, meet);
            // Being there exactly on time is what lets the plan take over.
            if (arrival(index) == meet) return;
        }
        meet = std::max(meet, tick_ + static_cast<std::uint32_t>(length / speed));
    }
    // No way back to the plan: home, or, with rocks about, wait and look again.
    if (!obstacles_.empty()) {
        halt(index, EntityState::Confused, kWaitTicks);
        return;
    }
    sendAlong(index, wayBetween(here, homeOf(index)), speed, loopTicks_ + 1);
}

void Simulation::updateEntity(std::size_t i) {
    Entity& entity = entities_[i];
    const Motion& motion = motions_[i];
    // Along a way round things, move on to the next piece when the current one is done.
    if (ways_[i] && entity.state != EntityState::Neutral && tick_ > motion.to.tick) followWay(i);
    switch (entity.state) {
        case EntityState::Neutral: {
            const Waypoint* route = waypoints_.data() + entity.firstWaypoint;
            std::uint32_t cursor = cursors_[i];
            // Move on to the next segment once its end tick is reached (never past the last one).
            if (tick_ >= route[cursor + 1].tick && cursor + 2 < entity.waypointCount) cursors_[i] = ++cursor;
            positions_[i] = tween(route[cursor], route[cursor + 1], tick_);
            break;
        }
        case EntityState::Returning:
            positions_[i] = alongMotion(motion, tick_);
            if (tick_ == arrival(i)) {
                entity.state = EntityState::Neutral;
                ways_[i].reset();
                cursors_[i] = segmentAt(routeOf(i), tick_);
            }
            break;
        case EntityState::Knocked:
            positions_[i] = alongMotion(motion, tick_);
            if (isObject(entity.kind) || entity.condition == Condition::Dead) {
                if (tick_ >= motion.to.tick) entity.state = EntityState::Displaced;
            } else if (tick_ >= motion.to.tick + kStunTicks + ownDelay(i) && maySearch()) {
                recover(i);  // not all on the same tick: each one may need a way found
            }
            break;
        case EntityState::SeekingCare:
        case EntityState::GoingHome:
            positions_[i] = alongMotion(motion, tick_);
            if (tick_ == arrival(i)) {
                // Stopped short by a rock: on again, if there is a way by now.
                const bool paused = !ways_[i] && motion.from.position == motion.to.position &&
                                    distance(motion.to.position,
                                             entity.state == EntityState::GoingHome ? homeOf(i) : careTarget(i)) > 1'000;
                if (!paused) entity.state = EntityState::Resting;
                else if (maySearch()) walkOn(i);
                else pause(i);
            }
            break;
        case EntityState::CallingAmbulance:
        case EntityState::CallingFriend:
            // Nor do they all finish on the same tick, for the same reason.
            if (tick_ >= motion.to.tick + ownDelay(i) && maySearch()) startReturn(i);
            break;
        case EntityState::Held:
        case EntityState::Possessed:  // moved by whoever is in it
        case EntityState::Displaced: break;
        case EntityState::Confused:
            positions_[i] = motion.from.position;
            if (tick_ >= motion.to.tick && maySearch()) startReturn(i);
            break;
        case EntityState::Resting: endRest(i); break;
    }
}

// With more than one day to a loop, rest ends: whoever is hurt or ill stays off the next day
// too and comes back the one after, whoever had bad news is back the next morning. Not all on
// one tick, as each may need a way found.
void Simulation::endRest(std::size_t i) {
    if (config_.days < 2) return;
    const std::uint32_t day = loopTicks_ / config_.days;
    const std::uint32_t spread = std::max(1u, std::min(day / 4, 300u));
    if (tick_ % day != ownDelay(i, spread)) return;
    Entity& entity = entities_[i];
    const bool unwell = entity.condition == Condition::Injured || (moods_[i] & kSick);
    const std::uint32_t off = daysOff(unwell ? Upset::Hurt : Upset::BadNews);
    if (tick_ / day < motions_[i].from.tick / day + off) return;
    entity.condition = Condition::Healthy;
    moods_[i] = 0;
    startReturn(i);
}

}  // namespace sim
