// A level you play: walls that stop you, doors that open, something to carry, and the way out.
#include <algorithm>

#include "sim/simulation.h"

namespace sim {
namespace {

constexpr std::int32_t kBodyRadius = 400;  // how wide a player is to a wall, mm
constexpr std::int32_t kGrabReach = 1'500;  // how near the block has to be to pick it up, mm
constexpr std::int32_t kBlockRadius = 600;  // and how wide it is to whoever walks at it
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

// Whether one steered step by step cannot be there: within `margin` of something solid, or of a
// closed door.
bool Simulation::shut(const Vec3i& p, std::int32_t margin) const {
    if (!solids_) return false;
    if (solids_->at(p, margin)) return true;
    const Play* level = play();
    if (!level) return false;
    const auto& things = map()->things;
    for (std::size_t g = 0; g < level->gates.size(); ++g) {
        const MapThing& door = things[static_cast<std::size_t>(level->gates[g].thing)];
        if (!(playState_.open >> g & 1) && nearLine(door, p, door.radius + margin)) return true;
    }
    return false;
}

// Where a step gets to: taken a piece at a time, so that no wall is jumped over, and along a
// wall whichever way is open. One closer to a wall than a body is wide, as a possessed one may
// have been, still cannot go into it; one inside it, as when a door shuts, may walk out.
Vec3i Simulation::throughWalls(const Vec3i& from, const Vec3i& to) const {
    if (!solids_) return to;
    const std::int32_t far = std::max(std::abs(to.x - from.x), std::abs(to.y - from.y));
    const std::int32_t pieces = far / kBodyRadius + 1;
    Vec3i at = from;
    for (std::int32_t n = 1; n <= pieces; ++n) {
        const Vec3i next{at.x + (to.x - from.x) * n / pieces - (to.x - from.x) * (n - 1) / pieces,
                         at.y + (to.y - from.y) * n / pieces - (to.y - from.y) * (n - 1) / pieces, at.z};
        const bool inside = shut(at, 0), close = !inside && shut(at, kBodyRadius);
        at = slide(at, next, [&](const Vec3i& p) {
            return inside || !shut(p, kBodyRadius) || (close && !shut(p, 0));
        });
    }
    return at;
}

bool Simulation::pressed(int thing) const {
    const MapData* level = map();
    if (!level || thing < 0) return false;
    const MapThing& plate = level->things[static_cast<std::size_t>(thing)];
    return placed(thing) ||
           std::any_of(avatars_.begin(), avatars_.end(), [&](const Avatar& a) { return inside(plate, a.position); });
}

bool Simulation::placed(int thing) const {
    const Play* level = play();
    if (!level || level->core < 0 || thing < 0 || playState_.carrier != kNobody) return false;
    return inside(map()->things[static_cast<std::size_t>(thing)], positions_[static_cast<std::size_t>(level->core)]);
}

// Only coming back from a resolved rift puts a Place into an Echo's record.
bool Simulation::mended() const {
    return std::any_of(echoes_.begin(), echoes_.end(), [](const Track& track) {
        return std::any_of(track.commands.begin(), track.commands.end(),
                           [](const Command& c) { return c.type == CommandType::Place; });
    });
}

void Simulation::layBlock() {
    const Play* level = play();
    if (level && level->core >= 0) obstacles_.push_back({positions_[static_cast<std::size_t>(level->core)], blockRadius()});
}

std::int32_t Simulation::blockRadius() const {
    const Play* level = play();
    if (!level || level->core < 0 || level->snaps < 0) return kBlockRadius;
    const MapThing& plate = map()->things[static_cast<std::size_t>(level->snaps)];
    const Vec3i at = positions_[static_cast<std::size_t>(level->core)];
    if (distance(at, plate.at) != 0) return kBlockRadius;
    return static_cast<std::int32_t>(distance(at, {at.x + plate.half.x, at.y + plate.half.y, at.z})) + 1;
}

void Simulation::noteKeptOut(std::size_t track, const Vec3i& tried) {
    const Play* level = play();
    const bool redone = resolution_ && track == resolution_->track;
    if (!level || level->core < 0 || track >= echoes_.size() || redone || playState_.carrier != kNobody) return;
    const std::int32_t radius = blockRadius();
    const Vec3i block = positions_[static_cast<std::size_t>(level->core)];
    if (radius == kBlockRadius || distance(tried, block) >= radius) return;
    // Where the recording was kept out as well, nothing has changed.
    const auto& walked = echoes_[track].walked;
    const std::size_t next = (tick_ + kWalkSample - 1) / kWalkSample - 1;  // the sample noted by now or next
    if (next < walked.size() && distance(walked[next], block) >= radius) return;
    const auto same = [&](const Rift& r) { return r.track == track && r.why == RiftWhy::Blocked; };
    if (std::none_of(rifts_.begin(), rifts_.end(), same)) {
        rifts_.push_back({static_cast<std::uint32_t>(track), kNoCommand, tick_, RiftWhy::Blocked, kNobody});
    }
}

bool Simulation::onMendPlate(const Vec3i& at) const {
    const Play* level = play();
    return !level || level->mendOn < 0 || inside(map()->things[static_cast<std::size_t>(level->mendOn)], at);
}

bool Simulation::isBlock(const Obstacle& o) const {
    const Play* level = play();
    return level && level->core >= 0 && playState_.carrier == kNobody && o.radius == blockRadius() &&
           distance(o.at, positions_[static_cast<std::size_t>(level->core)]) == 0;
}

ActionResult Simulation::pickUp(std::size_t track) {
    ActionResult result;
    const Play* level = play();
    if (!level || level->core < 0 || playState_.delivered || playState_.carrier != kNobody) return result;
    // By the loop it was first tried in: what failed then fails for its Echo too.
    const std::uint32_t loop = track < echoes_.size() ? echoes_[track].loop : loopsCompleted_;
    if (loop + 1 < static_cast<std::uint32_t>(level->carryFrom)) return result;
    const auto core = static_cast<std::size_t>(level->core);
    const Vec3i at = positions_[core];
    result.at = at;
    if (floorOf(avatars_[track].position) != floorOf(at) || distance(avatars_[track].position, at) > kGrabReach) return result;
    std::erase_if(obstacles_, [&](const Obstacle& o) { return isBlock(o); });
    playState_.carrier = static_cast<std::uint32_t>(track);
    halt(core, EntityState::Held, 0);
    result.done = true;
    return result;
}

ActionResult Simulation::putDown(std::size_t track) {
    ActionResult result;
    const Play* level = play();
    if (!level || level->core < 0 || playState_.carrier != track) return result;
    const auto core = static_cast<std::size_t>(level->core);
    Vec3i at = avatars_[track].position;
    const auto on = [&](int plate) { return plate >= 0 && inside(map()->things[static_cast<std::size_t>(plate)], at); };
    if (on(level->never)) return result;
    if (on(level->snaps)) at = map()->things[static_cast<std::size_t>(level->snaps)].at;
    playState_.carrier = kNobody;
    positions_[core] = at;
    motions_[core] = {{tick_, at}, {tick_, at}};
    layBlock();
    result.at = at;
    result.done = true;
    return result;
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
        case Goal::Kind::Placed: return placed(goal.target);
        case Goal::Kind::Resolving: return resolution_.has_value();
        case Goal::Kind::Mended: return mended();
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

    // What is carried goes with whoever has it.
    if (level->core >= 0 && playState_.carrier != kNobody && !playState_.delivered) {
        const auto core = static_cast<std::size_t>(level->core);
        Vec3i at = avatars_[playState_.carrier].position;
        if (level->socket >= 0 && inside(things[static_cast<std::size_t>(level->socket)], at)) {
            playState_.delivered = true;
            at = things[static_cast<std::size_t>(level->socket)].at;
        }
        positions_[core] = at;
        motions_[core] = {{tick_, at}, {tick_, at}};
    }

    const bool powered = level->socket < 0 || playState_.delivered;
    if (level->exit >= 0 && powered && (!level->mend || mended()) && !resolution_ &&
        inside(things[static_cast<std::size_t>(level->exit)], avatars_.back().position)) {
        playState_.completed = true;
    }
}

}  // namespace sim
