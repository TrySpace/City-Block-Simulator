// A level you play: walls that stop you, doors that open, something to carry, and the way out.
#include <algorithm>

#include "sim/simulation.h"

namespace sim {
namespace {

constexpr std::int32_t kBodyRadius = 400;  // how wide a player is to a wall, mm
constexpr std::int32_t kGrabReach = 1'200;  // walking this close picks a thing up, mm
constexpr std::int32_t kDoorReach = 3'000;  // how near its one has to be for a door to open, mm

bool nearLine(const MapThing& thing, const Vec3i& p, std::int32_t reach) {
    for (std::size_t n = 1; n < thing.points.size(); ++n) {
        const Vec3i a = thing.points[n - 1], b = thing.points[n];
        const std::int64_t dx = b.x - a.x, dy = b.y - a.y, px = p.x - a.x, py = p.y - a.y;
        const std::int64_t length = dx * dx + dy * dy;
        const std::int64_t along = std::clamp<std::int64_t>(px * dx + py * dy, 0, length);
        const std::int64_t x = length ? px - dx * along / length : px, y = length ? py - dy * along / length : py;
        const std::int64_t within = reach;
        if (x * x + y * y <= within * within) return true;
    }
    return false;
}

bool inside(const MapThing& thing, const Vec3i& p) {
    return floorOf(thing.at) == floorOf(p) && std::abs(p.x - thing.at.x) <= thing.half.x &&
           std::abs(p.y - thing.at.y) <= thing.half.y;
}

// The middle of a thing: of a line, halfway along from end to end.
Vec3i middleOf(const MapThing& thing) {
    if (thing.points.empty()) return thing.at;
    const Vec3i a = thing.points.front(), b = thing.points.back();
    return {(a.x + b.x) / 2, (a.y + b.y) / 2, a.z};
}

}  // namespace

const Play* Simulation::play() const {
    const MapData* level = map();
    return level && level->play ? &*level->play : nullptr;
}

// Whether a player cannot be there: in a wall, in water away from a bridge, or in a closed door.
bool Simulation::shut(const Vec3i& p) const {
    const Play* level = play();
    if (!level) return false;
    const auto& things = map()->things;
    bool wet = false, bridged = false;
    for (const MapThing& thing : things) {
        if (thing.shape != Shape::Line || floorOf(thing.at) != floorOf(p)) continue;
        const TypeInfo& type = (*types_)[thing.type];
        if (type.over) {
            bridged = bridged || nearLine(thing, p, thing.radius);
        } else if (type.solid && nearLine(thing, p, thing.radius + kBodyRadius)) {
            if (type.layer != 1) return true;  // layer 1 is water, which a bridge carries you over
            wet = true;
        }
    }
    if (wet && !bridged) return true;
    for (std::size_t g = 0; g < level->gates.size(); ++g) {
        const MapThing& door = things[static_cast<std::size_t>(level->gates[g].thing)];
        if (!(playState_.open >> g & 1) && nearLine(door, p, door.radius + kBodyRadius)) return true;
    }
    return false;
}

// Where a step gets to in a level: taken a piece at a time, so that no wall is jumped over, and
// along a wall whichever way is open. One already inside, as when a door shuts, may walk out.
Vec3i Simulation::throughWalls(const Vec3i& from, const Vec3i& to) const {
    if (!play()) return to;
    const std::int32_t far = std::max(std::abs(to.x - from.x), std::abs(to.y - from.y));
    const std::int32_t pieces = far / kBodyRadius + 1;
    Vec3i at = from;
    for (std::int32_t n = 1; n <= pieces; ++n) {
        const Vec3i next{at.x + (from.x + (to.x - from.x) * n / pieces) - (from.x + (to.x - from.x) * (n - 1) / pieces),
                         at.y + (from.y + (to.y - from.y) * n / pieces) - (from.y + (to.y - from.y) * (n - 1) / pieces),
                         at.z};
        const bool inside = shut(at);
        at = slide(at, next, [&](const Vec3i& p) { return inside || !shut(p); });
    }
    return at;
}

bool Simulation::pressed(int thing) const {
    const MapData* level = map();
    if (!level || thing < 0) return false;
    const MapThing& plate = level->things[static_cast<std::size_t>(thing)];
    return std::any_of(avatars_.begin(), avatars_.end(), [&](const Avatar& a) { return inside(plate, a.position); });
}

bool Simulation::isOpen(int thing) const {
    const Play* level = play();
    if (!level) return false;
    for (std::size_t g = 0; g < level->gates.size(); ++g) {
        if (level->gates[g].thing == thing) return playState_.open >> g & 1;
    }
    return false;
}

bool Simulation::met(const Goal& goal) const {
    const MapData* level = map();
    if (!level) return false;
    const auto thing = [&]() -> const MapThing& { return level->things[static_cast<std::size_t>(goal.target)]; };
    switch (goal.kind) {
        case Goal::Kind::Pressed: return pressed(goal.target);
        case Goal::Kind::EchoOn:  // an Echo that ends up there, and so holds it
            return std::any_of(echoes_.begin(), echoes_.end(), [&](const Track& track) {
                return !track.walked.empty() && inside(thing(), track.walked.back());
            });
        case Goal::Kind::Open: return isOpen(goal.target);
        case Goal::Kind::Delivered: return playState_.delivered;
        case Goal::Kind::InBody:
            return std::any_of(avatars_.begin(), avatars_.end(), [&](const Avatar& a) {
                return a.body == static_cast<std::uint32_t>(goal.target);
            });
        case Goal::Kind::Near: return distance(avatars_.back().position, middleOf(thing())) <= goal.reach;
        case Goal::Kind::Completed: return playState_.completed;
    }
    return false;
}

// After everyone has moved: doors, what is carried, and whether you are out.
void Simulation::updatePlay() {
    const Play* level = play();
    if (!level) return;
    const auto& things = map()->things;

    for (std::size_t g = 0; g < level->gates.size(); ++g) {
        const Gate& gate = level->gates[g];
        const std::uint32_t bit = 1u << g;
        bool open = false;
        if (gate.body >= 0) {  // opens for one, while someone is in them and near it
            const MapThing& door = things[static_cast<std::size_t>(gate.thing)];
            open = std::any_of(avatars_.begin(), avatars_.end(), [&](const Avatar& a) {
                return a.body == static_cast<std::uint32_t>(gate.body) && nearLine(door, a.position, kDoorReach);
            });
        } else {
            open = (gate.stays && (playState_.open & bit)) ||
                   (!gate.plates.empty() && std::all_of(gate.plates.begin(), gate.plates.end(),
                                                        [&](int plate) { return pressed(plate); }));
        }
        playState_.open = open ? playState_.open | bit : playState_.open & ~bit;
    }

    // While you are an Echo, your present self waits and takes no part.
    const auto waiting = [&](std::size_t t) {
        return resolution_ && t + 1 == avatars_.size() && tick_ >= resolution_->cause;
    };
    if (level->core >= 0 && !playState_.delivered) {
        const auto core = static_cast<std::size_t>(level->core);
        if (playState_.carrier == kNobody) {
            for (std::size_t t = 0; t < avatars_.size(); ++t) {
                if (waiting(t) || floorOf(avatars_[t].position) != floorOf(positions_[core]) ||
                    distance(avatars_[t].position, positions_[core]) > kGrabReach) {
                    continue;
                }
                playState_.carrier = static_cast<std::uint32_t>(t);
                halt(core, EntityState::Held, 0);
                if (t == echoes_.size()) {
                    live_.took = tick_;
                    // An Echo was going to pick it up later, and now cannot.
                    playState_.clash = std::any_of(echoes_.begin(), echoes_.end(),
                                                   [&](const Track& echo) { return echo.took > tick_; });
                }
                break;
            }
        }
        if (playState_.carrier != kNobody) {
            Vec3i at = avatars_[playState_.carrier].position;
            if (level->socket >= 0 && inside(things[static_cast<std::size_t>(level->socket)], at)) {
                playState_.delivered = true;
                at = things[static_cast<std::size_t>(level->socket)].at;
            }
            positions_[core] = at;
            motions_[core] = {{tick_, at}, {tick_, at}};
        }
    }

    const bool powered = level->core < 0 || playState_.delivered;
    if (level->exit >= 0 && powered && !resolution_ &&
        inside(things[static_cast<std::size_t>(level->exit)], avatars_.back().position)) {
        playState_.completed = true;
    }
}

}  // namespace sim
