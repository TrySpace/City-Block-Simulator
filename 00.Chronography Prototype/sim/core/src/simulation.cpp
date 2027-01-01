#include "sim/simulation.h"

#include <algorithm>
#include <array>

#include "sim/random.h"
#include "sim/routes.h"

namespace sim {
namespace {

constexpr std::uint64_t kHashStart = 0xCBF29CE484222325ULL;

// FNV-1a style mixing of one 32-bit value into a hash.
inline std::uint64_t mix(std::uint64_t hash, std::uint32_t value) {
    return (hash ^ value) * 0x100000001B3ULL;
}

inline std::uint64_t mix(std::uint64_t hash, const Vec3i& p) {
    hash = mix(hash, static_cast<std::uint32_t>(p.x));
    hash = mix(hash, static_cast<std::uint32_t>(p.y));
    return mix(hash, static_cast<std::uint32_t>(p.z));
}

// State and condition as one value for hashing.
inline std::uint32_t statusBits(const Entity& e) {
    return static_cast<std::uint32_t>(e.state) | static_cast<std::uint32_t>(e.condition) << 8;
}

// Speed for getting back to the plan, mm per tick.
std::int64_t returnSpeed(EntityKind kind) { return kind == EntityKind::Creature ? 133 : 100; }

bool isObject(EntityKind kind) { return kind == EntityKind::StaticObject || kind == EntityKind::RollingObject; }

}  // namespace

SimConfig clamped(SimConfig config) {
    config.entityCount = std::clamp(config.entityCount, kMinEntities, kMaxEntities);
    config.loopSeconds = std::clamp(config.loopSeconds, kMinLoopSeconds, kMaxLoopSeconds);
    config.mapSizeMetres = std::clamp(config.mapSizeMetres, kMinMapMetres, kMaxMapMetres);
    return config;
}

std::string entityName(std::uint32_t id, EntityKind kind) {
    static constexpr std::array<const char*, 16> kNames = {
        "Ada", "Bram", "Cleo", "Dov", "Esme", "Finn", "Gita", "Hugo",
        "Ines", "Jonas", "Kaya", "Lior", "Mina", "Noor", "Otto", "Pia"};
    const std::string number = " " + std::to_string(id);
    switch (kind) {
        case EntityKind::Creature: return "Creature" + number;
        case EntityKind::StaticObject: return "Object" + number;
        case EntityKind::RollingObject: return "Tube" + number;
        case EntityKind::Npc: break;
    }
    return kNames[id % kNames.size()] + number;
}

Simulation::Simulation(const SimConfig& config)
    : config_(clamped(config)), loopTicks_(config_.loopSeconds * kTicksPerSecond) {
    entities_.resize(config_.entityCount);
    cursors_.resize(config_.entityCount);
    positions_.resize(config_.entityCount);
    motions_.resize(config_.entityCount);
    for (std::uint32_t id = 0; id < config_.entityCount; ++id) {
        const auto first = static_cast<std::uint32_t>(waypoints_.size());
        const EntityKind kind = appendRoute(config_, id, waypoints_);
        entities_[id] = {id, first, static_cast<std::uint32_t>(waypoints_.size()) - first, EntityState::Neutral, kind,
                         Condition::Healthy};
    }
    makePlaces();
    makeFriends();
    resetToStart();
}

void Simulation::makePlaces() {
    Random random(config_.seed ^ 0x9A1CE5ULL);
    const std::int32_t edge = config_.mapSizeMetres * 1000;
    for (const PlaceKind kind : {PlaceKind::Hospital, PlaceKind::Clinic, PlaceKind::Clinic}) {
        const std::int32_t x = random.between(edge / 10, edge - edge / 10);
        const std::int32_t y = random.between(edge / 10, edge - edge / 10);
        places_.push_back({kind, {x, y, 0}});
    }
}

void Simulation::makeFriends() {
    friends_.assign(entities_.size(), {kNoFriend, kNoFriend});
    std::vector<std::uint32_t> npcs;
    for (const Entity& e : entities_) {
        if (e.kind == EntityKind::Npc) npcs.push_back(e.id);
    }
    // Every three NPCs in id order are each other's friends (their homes are random, so the
    // friends live all over the map). Adding entities leaves existing circles as they are.
    for (std::size_t first = 0; first + 1 < npcs.size(); first += 3) {
        const std::size_t size = std::min<std::size_t>(3, npcs.size() - first);
        for (std::size_t a = 0; a < size; ++a) {
            for (std::size_t b = 1; b < size; ++b) friends_[npcs[first + a]][b - 1] = npcs[first + (a + b) % size];
        }
    }
}

std::span<const Waypoint> Simulation::routeOf(std::size_t index) const {
    const Entity& entity = entities_[index];
    return std::span<const Waypoint>(waypoints_).subspan(entity.firstWaypoint, entity.waypointCount);
}

Vec3i Simulation::plannedPosition(std::size_t index, std::uint32_t tick) const {
    const auto route = routeOf(index);
    const std::uint32_t segment = segmentAt(route, tick);
    return tween(route[segment], route[segment + 1], tick);
}

void Simulation::resetToStart() {
    tick_ = 0;
    trace_ = kHashStart;
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        entities_[i].state = EntityState::Neutral;
        entities_[i].condition = Condition::Healthy;
        cursors_[i] = 0;
        positions_[i] = waypoints_[entities_[i].firstWaypoint].position;
    }
    avatars_.assign(echoes_.size() + 1, Avatar{spawnPoint(config_), 0, 0, kPlayerStep, kHashStart});
    next_.assign(echoes_.size() + 1, 0);
}

void Simulation::load(std::vector<Track> echoes, Track live, std::uint32_t loopsCompleted) {
    echoes_ = std::move(echoes);
    live_ = std::move(live);
    for (Track& track : echoes_) {
        if (track.pathHash != 0) continue;
        const auto path = trackPath(config_, track, loopTicks_, 1);
        track.pathHash = kHashStart;
        for (std::size_t t = 1; t < path.size(); ++t) track.pathHash = mix(track.pathHash, path[t]);
    }
    loopsCompleted_ = loopsCompleted;
    mismatches_ = 0;
    lastLoop_.reset();
    pending_.clear();
    snapshots_.clear();
    resetToStart();
}

void Simulation::queue(const Command& command) { pending_.push_back(command); }

void Simulation::apply(const Command& command, std::size_t track) {
    const auto id = static_cast<std::size_t>(command.a);
    switch (command.type) {
        case CommandType::Move:
            steer(avatars_[track], command);
            break;
        case CommandType::Hold:
            if (id >= entities_.size() || entities_[id].condition == Condition::Dead) break;
            entities_[id].state = EntityState::Held;
            motions_[id] = {{tick_, positions_[id]}, {tick_, positions_[id]}};
            break;
        case CommandType::Release:
            if (id >= entities_.size() || entities_[id].state != EntityState::Held) break;
            if (entities_[id].condition == Condition::Injured) seekCare(id);
            else startReturn(id);
            break;
        case CommandType::Explode: explode(command); break;
    }
}

void Simulation::explode(const Command& command) {
    const Vec3i centre{command.a, command.b, 0};
    const std::int64_t radius = command.c;
    const std::int32_t edge = config_.mapSizeMetres * 1000;
    std::vector<std::size_t> dead;  // killed by this blast
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        const Vec3i from = positions_[i];
        const std::int64_t away = distance(centre, from);
        if (away > radius) continue;
        // Thrown outwards, further the closer to the centre, at most 5 metres.
        const std::int64_t push = std::min<std::int64_t>(radius - away, 5000);
        const std::int64_t dx = away == 0 ? 1 : static_cast<std::int64_t>(from.x) - centre.x;
        const std::int64_t dy = away == 0 ? 0 : static_cast<std::int64_t>(from.y) - centre.y;
        const std::int64_t length = away == 0 ? 1 : away;
        const Vec3i to{static_cast<std::int32_t>(std::clamp<std::int64_t>(from.x + dx * push / length, 0, edge)),
                       static_cast<std::int32_t>(std::clamp<std::int64_t>(from.y + dy * push / length, 0, edge)),
                       from.z};
        entities_[i].state = EntityState::Knocked;
        motions_[i] = {{tick_, from}, {tick_ + kKnockTicks, to}};

        // The living are hurt by closeness: the inner third kills, the middle third injures.
        if (isObject(entities_[i].kind) || entities_[i].condition == Condition::Dead) continue;
        if (away * 3 <= radius) {
            entities_[i].condition = Condition::Dead;
            dead.push_back(i);
        } else if (away * 3 <= radius * 2) {
            entities_[i].condition = Condition::Injured;
        }
    }
    if (!dead.empty()) reactToDeaths(centre, radius, dead);
}

// NPCs just outside the blast saw it and phone for an ambulance or a friend. Friends of
// the dead get the bad news wherever they are and go home. Only NPCs the blast itself
// left alone react.
void Simulation::reactToDeaths(const Vec3i& centre, std::int64_t radius, const std::vector<std::size_t>& dead) {
    const auto free = [&](std::size_t i) {
        const Entity& e = entities_[i];
        return e.kind == EntityKind::Npc && e.condition == Condition::Healthy &&
               (e.state == EntityState::Neutral || e.state == EntityState::Returning);
    };
    for (const std::size_t victim : dead) {
        for (const std::uint32_t other : friends_[victim]) {
            if (other != kNoFriend && free(other)) {
                walkTo(other, routeOf(other).front().position, returnSpeed(EntityKind::Npc), EntityState::GoingHome);
            }
        }
    }
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        if (!free(i) || distance(centre, positions_[i]) > radius + kWitnessReach) continue;
        entities_[i].state = i % 3 == 0 ? EntityState::CallingAmbulance : EntityState::CallingFriend;
        motions_[i] = {{tick_, positions_[i]}, {tick_ + kCallTicks, positions_[i]}};
    }
}

void Simulation::walkTo(std::size_t index, const Vec3i& target, std::int64_t speed, EntityState state) {
    const Vec3i here = positions_[index];
    const auto needed = static_cast<std::uint32_t>(distance(here, target) / speed + 1);
    entities_[index].state = state;
    motions_[index] = {{tick_, here}, {tick_ + needed, target}};
}

// An injured NPC goes to the hospital, to the nearest clinic, or home for a plaster.
// Which of the three is fixed per NPC by the seed. Creatures always go home. Limping is
// half walking speed.
void Simulation::seekCare(std::size_t index) {
    Vec3i target = routeOf(index).front().position;
    const auto choice = Random(config_.seed ^ (index * 0x2545F4914F6CDD1DULL)).next() % 3;
    if (entities_[index].kind == EntityKind::Npc && choice != 2) {
        const PlaceKind wanted = choice == 0 ? PlaceKind::Hospital : PlaceKind::Clinic;
        std::int64_t best = -1;
        for (const Place& place : places_) {
            const std::int64_t away = distance(positions_[index], place.position);
            if (place.kind == wanted && (best < 0 || away < best)) {
                best = away;
                target = place.position;
            }
        }
    }
    walkTo(index, target, returnSpeed(entities_[index].kind) / 2, EntityState::SeekingCare);
}

// Finds the earliest tick on which the entity can be where its plan says, running in a
// straight line, and moves it there. If it cannot even get home before the loop ends, it
// heads for home and stays "Returning" until the loop restarts.
void Simulation::startReturn(std::size_t index) {
    constexpr std::uint32_t kStride = 5;  // how finely meeting times are tried
    const Vec3i here = positions_[index];
    const std::int64_t speed = returnSpeed(entities_[index].kind);
    const auto route = routeOf(index);
    entities_[index].state = EntityState::Returning;

    std::uint32_t segment = segmentAt(route, tick_);
    for (std::uint32_t meet = tick_; meet < loopTicks_;) {
        meet = std::min(meet + kStride, loopTicks_);
        while (route[segment + 1].tick < meet) ++segment;
        const Vec3i there = tween(route[segment], route[segment + 1], meet);
        if (distance(here, there) <= speed * (meet - tick_)) {
            motions_[index] = {{tick_, here}, {meet, there}};
            return;
        }
    }
    const Vec3i home = route.back().position;
    const auto needed = static_cast<std::uint32_t>(distance(here, home) / speed + 1);
    motions_[index] = {{tick_, here}, {std::max(tick_ + needed, loopTicks_ + 1), home}};
}

void Simulation::updateEntity(std::size_t i) {
    Entity& entity = entities_[i];
    const Motion& motion = motions_[i];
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
            positions_[i] = tween(motion.from, motion.to, tick_);
            if (tick_ == motion.to.tick) {
                entity.state = EntityState::Neutral;
                cursors_[i] = segmentAt(routeOf(i), tick_);
            }
            break;
        case EntityState::Knocked:
            positions_[i] = tick_ < motion.to.tick ? tween(motion.from, motion.to, tick_) : motion.to.position;
            if (isObject(entity.kind) || entity.condition == Condition::Dead) {
                if (tick_ >= motion.to.tick) entity.state = EntityState::Displaced;
            } else if (tick_ >= motion.to.tick + kStunTicks) {
                if (entity.condition == Condition::Injured) seekCare(i);
                else startReturn(i);
            }
            break;
        case EntityState::SeekingCare:
        case EntityState::GoingHome:
            positions_[i] = tween(motion.from, motion.to, tick_);
            if (tick_ == motion.to.tick) entity.state = EntityState::Resting;
            break;
        case EntityState::CallingAmbulance:
        case EntityState::CallingFriend:
            if (tick_ >= motion.to.tick) startReturn(i);
            break;
        case EntityState::Held:
        case EntityState::Displaced:
        case EntityState::Resting: break;
    }
}

void Simulation::step() {
    ++tick_;

    // 1. New live input replaces whatever the live log still held from this tick on.
    if (!pending_.empty()) {
        auto& log = live_.commands;
        while (!log.empty() && log.back().tick >= tick_) log.pop_back();
        next_.back() = std::min(next_.back(), log.size());
        // What was snapshotted from here on belongs to a future that no longer happens.
        while (!snapshots_.empty() && snapshots_.back()->tick >= tick_) snapshots_.pop_back();
        for (Command command : pending_) {
            command.tick = tick_;
            log.push_back(command);
        }
        pending_.clear();
    }

    // 2. Every version of the player acts, oldest first, so the latest interaction wins.
    for (std::size_t t = 0; t < avatars_.size(); ++t) {
        const Track& track = t < echoes_.size() ? echoes_[t] : live_;
        while (next_[t] < track.commands.size() && track.commands[next_[t]].tick == tick_) {
            apply(track.commands[next_[t]++], t);
        }
    }

    // An Echo recorded in a shorter loop stands still once its recording is over.
    for (std::size_t t = 0; t < echoes_.size(); ++t) {
        if (echoes_[t].length != 0 && tick_ > echoes_[t].length) avatars_[t].moveX = avatars_[t].moveY = 0;
    }

    // 3. The world and the players move.
    std::uint64_t hash = mix(trace_, tick_);
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        updateEntity(i);
        hash = mix(mix(hash, positions_[i]), statusBits(entities_[i]));
    }
    trace_ = hash;
    for (Avatar& avatar : avatars_) {
        walk(config_, avatar);
        avatar.pathHash = mix(avatar.pathHash, avatar.position);
    }

    if (tick_ == loopTicks_) finishLoop();
    else if (tick_ % kSnapshotInterval == 0) takeSnapshot();
}

void Simulation::finishLoop() {
    // A loop without new interference must repeat the previous loop exactly.
    const bool interfered = std::any_of(live_.commands.begin(), live_.commands.end(),
                                        [](const Command& c) { return c.touchesWorld(); });
    if (!interfered && lastLoop_ && *lastLoop_ != trace_) ++mismatches_;
    lastLoop_ = trace_;
    for (std::size_t t = 0; t < echoes_.size(); ++t) {
        if (avatars_[t].pathHash != echoes_[t].pathHash) ++mismatches_;
    }

    if (!live_.commands.empty()) {
        live_.loop = loopsCompleted_;
        live_.length = loopTicks_;
        live_.pathHash = avatars_.back().pathHash;
        echoes_.push_back(std::move(live_));
        live_ = {};
    }
    ++loopsCompleted_;
    snapshots_.clear();
    resetToStart();
}

namespace {

// Where a snapshot of `tick` is, or belongs.
auto snapshotAt(const std::vector<std::shared_ptr<const Simulation::Snapshot>>& all, std::uint32_t tick) {
    return std::lower_bound(all.begin(), all.end(), tick,
                            [](const auto& s, std::uint32_t t) { return s->tick < t; });
}

}  // namespace

void Simulation::takeSnapshot() {
    const auto at = snapshotAt(snapshots_, tick_);
    if (at != snapshots_.end() && (*at)->tick == tick_) return;  // played before, and unchanged
    auto snapshot = std::make_shared<Snapshot>(Snapshot{tick_, trace_, {}, avatars_});
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        if (entities_[i].state != EntityState::Neutral || entities_[i].condition != Condition::Healthy) {
            snapshot->disturbed.push_back(
                {static_cast<std::uint32_t>(i), entities_[i].state, entities_[i].condition, motions_[i]});
        }
    }
    snapshots_.insert(at, std::move(snapshot));
}

bool Simulation::adoptSnapshots(std::vector<Snapshot> snapshots) {
    std::uint32_t previous = 0;
    for (const Snapshot& s : snapshots) {
        if (s.tick <= previous || s.tick >= loopTicks_ || s.tick % kSnapshotInterval != 0 ||
            s.avatars.size() != avatars_.size()) {
            return false;
        }
        for (const Disturbed& d : s.disturbed) {
            if (d.id >= entities_.size()) return false;
        }
        previous = s.tick;
    }
    snapshots_.clear();
    for (Snapshot& s : snapshots) snapshots_.push_back(std::make_shared<const Snapshot>(std::move(s)));
    return true;
}

void Simulation::restore(const Snapshot& snapshot) {
    resetToStart();
    tick_ = snapshot.tick;
    trace_ = snapshot.trace;
    avatars_ = snapshot.avatars;
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        const auto route = routeOf(i);
        cursors_[i] = segmentAt(route, tick_);
        positions_[i] = tween(route[cursors_[i]], route[cursors_[i] + 1], tick_);
    }
    for (const Disturbed& d : snapshot.disturbed) {
        entities_[d.id].state = d.state;
        entities_[d.id].condition = d.condition;
        motions_[d.id] = d.motion;
        const Motion& m = d.motion;
        positions_[d.id] = d.state == EntityState::Held ? m.from.position
                           : tick_ < m.to.tick          ? tween(m.from, m.to, tick_)
                                                        : m.to.position;
    }
    for (std::size_t t = 0; t < next_.size(); ++t) {
        const auto& log = (t < echoes_.size() ? echoes_[t] : live_).commands;
        next_[t] = static_cast<std::size_t>(
            std::upper_bound(log.begin(), log.end(), tick_,
                             [](std::uint32_t tick, const Command& c) { return tick < c.tick; }) -
            log.begin());
    }
}

void Simulation::jumpTowards(std::uint32_t target) {
    if (target >= loopTicks_ || target == tick_) return;
    pending_.clear();
    const auto after = std::upper_bound(snapshots_.begin(), snapshots_.end(), target,
                                        [](std::uint32_t t, const auto& s) { return t < s->tick; });
    const Snapshot* nearest = after == snapshots_.begin() ? nullptr : std::prev(after)->get();
    if (target < tick_) {
        if (nearest) restore(*nearest);
        else resetToStart();
    } else if (nearest && nearest->tick > tick_) {
        restore(*nearest);
    }
}

void Simulation::seekTo(std::uint32_t target) {
    if (target >= loopTicks_) return;
    jumpTowards(target);
    while (tick_ < target) step();
}

std::size_t Simulation::snapshotBytes() const {
    std::size_t bytes = 0;
    for (const auto& s : snapshots_) {
        bytes += sizeof(Snapshot) + s->disturbed.size() * sizeof(Disturbed) + s->avatars.size() * sizeof(Avatar);
    }
    return bytes;
}

std::uint64_t Simulation::stateChecksum() const {
    std::uint64_t hash = mix(kHashStart, tick_);
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        hash = mix(mix(hash, positions_[i]), statusBits(entities_[i]));
    }
    for (const Avatar& avatar : avatars_) hash = mix(hash, avatar.position);
    return hash;
}

}  // namespace sim
