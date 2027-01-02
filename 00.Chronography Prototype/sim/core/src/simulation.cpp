#include "sim/simulation.h"

#include <algorithm>
#include <tuple>
#include <array>

#include "hash.h"
#include "sim/random.h"
#include "sim/routes.h"

namespace sim {
namespace {

// State, condition and mood as one value for hashing.
inline std::uint32_t statusBits(const Entity& e, std::uint8_t mood) {
    return static_cast<std::uint32_t>(e.state) | static_cast<std::uint32_t>(e.condition) << 8 |
           static_cast<std::uint32_t>(mood) << 16;
}

}  // namespace

SimConfig clamped(SimConfig config) {
    config.entityCount = std::clamp(config.entityCount, kMinEntities, kMaxEntities);
    config.loopSeconds = std::clamp(config.loopSeconds, kMinLoopSeconds, kMaxLoopSeconds);
    config.routine = std::min(config.routine, kStressRoutine);
    config.days = std::clamp(config.days, 1u, kMaxDays);
    config.events = std::min(config.events, 1u);
    config.searchesPerTick = std::clamp(config.searchesPerTick, 1u, kMaxSearchesPerTick);
    config.sameSpot = std::clamp(config.sameSpot, kMinSameSpot, kMaxSameSpot);
    config.possessReach = std::clamp(config.possessReach, kMinPossessReach, kMaxPossessReach);
    config.mapSizeMetres = std::clamp(config.mapSizeMetres, kMinMapMetres, kMaxMapMetres);
    return config;
}

Simulation::Simulation(const SimConfig& config, std::shared_ptr<const Taxonomy> types)
    : config_(clamped(config)), types_(std::move(types)), loopTicks_(config_.loopSeconds * config_.days * kTicksPerSecond) {
    if (config_.map == kRandomMap) {
        generated_ = std::make_shared<const MapData>(randomMap(*types_, config_.seed, config_.mapSizeMetres));
    } else if (config_.map > types_->maps().size()) {
        config_.map = 0;
    }
    if (map()) config_.mapSizeMetres = map()->sizeMetres;
    const bool begins = map() && map()->start;
    config_.startX = begins ? map()->start->x : -1;
    config_.startY = begins ? map()->start->y : -1;
    // A level says who is there and has one daily round; the seed is its own too.
    if (map() && map()->written()) {
        config_.entityCount = static_cast<std::uint32_t>(map()->cast.size());
        config_.seed = map()->seed;
        config_.routine = kDailyRoutine;
    }
    entities_.resize(config_.entityCount);
    cursors_.resize(config_.entityCount);
    positions_.resize(config_.entityCount);
    motions_.resize(config_.entityCount);
    moods_.resize(config_.entityCount);
    ways_.resize(config_.entityCount);
    trails_.resize(config_.entityCount);
    changes_.resize(config_.entityCount);
    habits_.resize(config_.entityCount);
    if (map()) layOut();
    else makePlaces();
    if (config_.routine == kDailyRoutine) makeRooms();
    // Who everyone is comes first: where they sleep and sit depends on their job.
    for (std::uint32_t id = 0; id < config_.entityCount; ++id) {
        Identity who = identityOf(config_, *types_, id);
        if (const CastMember* written = castOf(id)) who.type = written->type;
        entities_[id] = {id, 0, 0, EntityState::Neutral, (*types_)[who.type].kind, Condition::Healthy, who.type};
        habits_[id] = who.habit;
    }
    makeJobs();
    const Ground ground = this->ground();
    for (std::uint32_t id = 0; id < config_.entityCount; ++id) {
        const auto first = static_cast<std::uint32_t>(waypoints_.size());
        std::optional<Script> script;
        if (const CastMember* written = castOf(id)) {
            script = Script{written->type, written->at, placeOfThing(written->home), placeOfThing(written->work),
                            placeOfThing(written->school), {}};
            for (const ScriptStep& step : written->day) script->day.push_back({step.leave, placeOfThing(step.thing)});
            for (const auto& day : written->later) {
                auto& steps = script->later.emplace_back();
                for (const ScriptStep& step : day) steps.push_back({step.leave, placeOfThing(step.thing)});
            }
        }
        const std::uint8_t type =
            appendRoute(config_, *types_, ground, id, waypoints_, activities_, jobs_[id] ? &*jobs_[id] : nullptr,
                        script ? &*script : nullptr);
        entities_[id] = {id, first, static_cast<std::uint32_t>(waypoints_.size()) - first, EntityState::Neutral,
                         (*types_)[type].kind, Condition::Healthy, type};
    }
    makeFriends();
    resetToStart();
    makeIncidents();
}

// A map's buildings and parks are places. Each gets a door: outside the side that is nearest
// a road, or else the side towards the middle of the map.
void Simulation::layOut() {
    const MapData& data = *map();
    nav_ = std::make_shared<Nav>(data, *types_);
    solids_ = std::make_shared<Solids>(data, *types_);
    const std::int32_t edge = config_.mapSizeMetres * 1000, middle = edge / 2;
    for (const MapThing& thing : data.things) {
        const TypeInfo& type = (*types_)[thing.type];
        if (type.role == Role::None) continue;
        const auto addPlace = [&](const Vec3i& at, std::uint32_t residents) {
            places_.push_back({thing.type, at});
            placeThing_.push_back(static_cast<int>(&thing - data.things.data()));
            anchors_.push_back(nav_->addAnchor(at));
            if (type.role == Role::Home) {
                homes_.push_back(anchors_.back());
                residents_.push_back(std::max(1u, residents));
            } else {
                sights_.push_back(anchors_.back());
            }
        };
        // A building that can be entered has a place on each floor, a little off the middle
        // so that it is not in the stairs.
        if (thing.floors > 0) {
            for (int floor = 0; floor < thing.floors; ++floor) {
                const Vec3i inside{thing.at.x, thing.at.y + thing.half.y / 3, floor * kFloorHeight};
                addPlace(nav_->freeNear(inside), thing.residents / thing.floors);
            }
            continue;
        }
        Vec3i door = thing.at;
        if (type.solid) {
            const std::int32_t reach = 1'200;
            const std::int32_t rx = thing.shape == Shape::Box ? thing.half.x : thing.radius;
            const std::int32_t ry = thing.shape == Shape::Box ? thing.half.y : thing.radius;
            const Vec3i sides[4] = {{thing.at.x, thing.at.y + ry + reach, thing.at.z}, {thing.at.x + rx + reach, thing.at.y, thing.at.z},
                                    {thing.at.x, thing.at.y - ry - reach, thing.at.z}, {thing.at.x - rx - reach, thing.at.y, thing.at.z}};
            std::int64_t best = INT64_MAX;
            for (const Vec3i& side : sides) {
                if (side.x < 0 || side.y < 0 || side.x > edge || side.y > edge || nav_->blocked(side)) continue;
                std::int64_t score = distance(side, {middle, middle, side.z});
                for (const std::int32_t out : {0, 2'000, 4'000}) {
                    const Vec3i probe{side.x + (side.x > thing.at.x) * out - (side.x < thing.at.x) * out,
                                      side.y + (side.y > thing.at.y) * out - (side.y < thing.at.y) * out, side.z};
                    if (nav_->paved(probe)) {
                        score -= 10'000'000 - out;
                        break;
                    }
                }
                if (score < best) {
                    best = score;
                    door = side;
                }
            }
        }
        // A park may have a pond or a tree in its middle: people head for a spot beside it.
        addPlace(nav_->freeNear(door), thing.residents);
    }
    // A few spots out of doors, so that strolls do not only lead to front doors.
    Random random(config_.seed ^ 0x51697453ULL);
    for (int n = 0; n < 16; ++n) {
        const std::int32_t x = random.between(0, edge);
        const std::int32_t y = random.between(0, edge);
        sights_.push_back(nav_->addAnchor(nav_->freeNear({x, y, 0})));
    }
}

Ground Simulation::ground() const {
    return {places_, nav_.get(), anchors_, homes_, residents_, sights_, rooms_, interiors_,
            map() && map()->evening()};
}

// Where visitors of each place stay: inside the building, by the shape of it on the map.
void Simulation::makeRooms() {
    const MapData* data = map();
    rooms_.reserve(places_.size());
    std::size_t next = 0;
    if (data) {
        for (const MapThing& thing : data->things) {
            const TypeInfo& type = (*types_)[thing.type];
            if (type.role == Role::None) continue;
            // A building with floors has a place on each, and is walked into like any ground.
            for (int floor = 0; floor < std::max<int>(1, thing.floors); ++floor, ++next) {
                const Vec3i door = places_[next].position;
                Room room{door, door, 1'500, 1'500, false};
                if (thing.floors == 0) {
                    const bool box = thing.shape == Shape::Box;
                    const std::int32_t rx = box ? thing.half.x : thing.radius * 7 / 10;
                    const std::int32_t ry = box ? thing.half.y : thing.radius * 7 / 10;
                    room = {door, thing.at, std::max(0, rx - 700), std::max(0, ry - 700), type.solid};
                }
                rooms_.push_back(room);
            }
        }
    }
    for (std::size_t p = rooms_.size(); p < places_.size(); ++p) {
        const Vec3i at = places_[p].position;
        rooms_.push_back({at, at, 2'000, 2'000, false});
    }
    // No room reaches past the edge of the map.
    const std::int32_t edge = config_.mapSizeMetres * 1000;
    for (Room& room : rooms_) {
        room.halfX = std::max(0, std::min({room.halfX, room.centre.x, edge - room.centre.x}));
        room.halfY = std::max(0, std::min({room.halfY, room.centre.y, edge - room.centre.y}));
    }
    interiors_.assign(rooms_.size(), {});
    for (std::size_t p = 0; p < rooms_.size(); ++p) {
        const Room& room = rooms_[p];
        if (!room.walled) continue;
        interiors_[p] = layInterior((*types_)[places_[p].type].role, room.centre, room.halfX, room.halfY, room.door);
    }
}

void Simulation::makePlaces() {
    Random random(config_.seed ^ 0x9A1CE5ULL);
    const std::int32_t edge = config_.mapSizeMetres * 1000;
    for (std::size_t type = 0; type < types_->size(); ++type) {
        for (std::uint32_t n = 0; n < (*types_)[static_cast<std::uint8_t>(type)].count; ++n) {
            const std::int32_t x = random.between(edge / 10, edge - edge / 10);
            const std::int32_t y = random.between(edge / 10, edge - edge / 10);
            places_.push_back({static_cast<std::uint8_t>(type), {x, y, 0}});
        }
    }
}

std::string Simulation::nameOf(std::size_t index) const {
    static constexpr std::array<const char*, 16> kNames = {
        "Ada", "Bram", "Cleo", "Dov", "Esme", "Finn", "Gita", "Hugo",
        "Ines", "Jonas", "Kaya", "Lior", "Mina", "Noor", "Otto", "Pia"};
    const Entity& e = entities_[index];
    if (const CastMember* written = castOf(index); written && !written->name.empty()) return written->name;
    const std::string number = " " + std::to_string(e.id);
    if (e.kind != EntityKind::Npc) return (*types_)[e.type].name + number;
    return kNames[e.id % kNames.size()] + number;
}

Activity Simulation::activityOf(std::size_t index) const {
    const auto route = routeOf(index);
    return activities_[entities_[index].firstWaypoint + segmentAt(route, tick_)];
}

int Simulation::placeOfThing(int thing) const {
    const auto found = std::find(placeThing_.begin(), placeThing_.end(), thing);
    return thing < 0 || found == placeThing_.end() ? -1 : static_cast<int>(found - placeThing_.begin());
}

int Simulation::regularPlaceOf(std::size_t index, Role role) const {
    if (const CastMember* written = castOf(index)) {
        const int named = role == Role::Work ? written->work : role == Role::Study ? written->school : -1;
        if (named >= 0) return placeOfThing(named);
    }
    return placeWithRole(places_, *types_, role, habits_[index]);
}

void Simulation::makeFriends() {
    friends_.assign(entities_.size(), {kNoFriend, kNoFriend});
    if (map() && map()->written()) {  // as written
        for (std::size_t i = 0; i < entities_.size(); ++i) {
            const auto& written = map()->cast[i].friends;
            for (std::size_t f = 0; f < written.size() && f < 2; ++f) {
                friends_[i][f] = static_cast<std::uint32_t>(written[f]);
            }
        }
        return;
    }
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

std::int32_t Simulation::liftOf(std::size_t index) const {
    const CastMember* written = castOf(index);
    const Entity& entity = entities_[index];
    if (!written || written->high == 0 || entity.condition == Condition::Dead) return 0;
    if (entity.state == EntityState::Held || entity.state == EntityState::Knocked ||
        entity.state == EntityState::Displaced) {
        return 0;
    }
    if (entity.state != EntityState::Neutral) return written->low;
    // A spot has its own perch, the same every time it is there.
    const auto perch = [&](const Vec3i& at) {
        const std::uint64_t spot = mix(mix(std::uint64_t{entity.id} + 1, at), 0u);
        return written->low + static_cast<std::int32_t>(spot % static_cast<std::uint64_t>(written->high - written->low + 1));
    };
    const auto route = routeOf(index);
    const Waypoint& from = route[cursors_[index]];
    const Waypoint& to = route[cursors_[index] + 1];
    const std::int32_t a = perch(from.position), b = perch(to.position);
    if (to.tick <= from.tick) return a;
    const auto into = static_cast<std::int64_t>(std::clamp(tick_, from.tick, to.tick) - from.tick);
    return a + static_cast<std::int32_t>((b - a) * into / static_cast<std::int64_t>(to.tick - from.tick));
}

Vec3i Simulation::plannedPosition(std::size_t index, std::uint32_t tick) const {
    const auto route = routeOf(index);
    const std::uint32_t segment = segmentAt(route, tick);
    return tween(route[segment], route[segment + 1], tick);
}

void Simulation::resetToStart() {
    obstacles_.clear();
    playState_ = {};
    tick_ = 0;
    trace_ = kHashStart;
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        entities_[i].state = EntityState::Neutral;
        entities_[i].condition = Condition::Healthy;
        moods_[i] = 0;
        ways_[i].reset();
        cursors_[i] = 0;
        positions_[i] = waypoints_[entities_[i].firstWaypoint].position;
    }
    avatars_.assign(echoes_.size() + 1, Avatar{spawnPoint(config_), 0, 0, kPlayerStep, kHashStart});
    next_.assign(echoes_.size() + 1, 0);
    layBlock();
}

void Simulation::load(std::vector<Track> echoes, Track live, std::uint32_t loopsCompleted) {
    echoes_ = std::move(echoes);
    live_ = std::move(live);
    // With rocks about, only playing a track says where it goes.
    const auto drops = [](const Track& track) {
        return std::any_of(track.commands.begin(), track.commands.end(), [](const Command& c) {
            return c.type == CommandType::Drop || c.type == CommandType::Possess;
        });
    };
    const bool rocks = play() || std::any_of(echoes_.begin(), echoes_.end(), drops) || drops(live_);
    for (Track& track : echoes_) {
        if (track.pathHash != 0 || rocks) continue;
        const auto path = trackPath(config_, track, loopTicks_, 1);
        track.pathHash = kHashStart;
        for (std::size_t t = 1; t < path.size(); ++t) track.pathHash = mix(track.pathHash, path[t]);
    }
    loopsCompleted_ = loopsCompleted;
    mismatches_ = 0;
    lastLoop_.reset();
    pending_.clear();
    snapshots_.clear();
    forgetRecords(0);  // a new loop, or other inputs
    forgetMeddling();
    resolved_.clear();
    resetToStart();
}

void Simulation::queue(const Command& command) { pending_.push_back(command); }

// 1. New live input replaces whatever the live log still held from this tick on. A blast is not
// you doing otherwise: it goes in between, and the recording runs on, checked.
void Simulation::takeInput() {
    if (pending_.empty()) return;
    auto& log = controlledTrack().commands;
    const std::uint32_t walked = static_cast<std::uint32_t>(controlledTrack().walked.size()) * kWalkSample;
    const std::uint32_t recorded = std::max(log.empty() ? 0 : log.back().tick, walked);
    const bool meddling = std::all_of(pending_.begin(), pending_.end(), [](const Command& c) {
        return c.type == CommandType::Explode;
    });
    if (!resolution_ && meddling && recorded >= tick_) {
        if (!unmeddled_) unmeddled_ = live_, meddled_ = tick_;
        replayUntil_ = std::max(replayUntil_, recorded);
        auto at = std::find_if(log.begin(), log.end(), [&](const Command& c) { return c.tick > tick_; });
        const auto number = static_cast<std::uint32_t>(at - log.begin());
        for (ActionResult& result : live_.results) {
            if (result.command >= number) result.command += static_cast<std::uint32_t>(pending_.size());
        }
        for (Command& command : pending_) command.tick = tick_;
        log.insert(at, pending_.begin(), pending_.end());
        while (!snapshots_.empty() && snapshots_.back()->tick >= tick_) snapshots_.pop_back();
        forgetRecords(tick_);
    } else {
        const bool cut = !log.empty() && log.back().tick >= tick_;
        while (!log.empty() && log.back().tick >= tick_) log.pop_back();
        forgetFuture(tick_);
        forgetMeddling();
        // Taking over with something other than a step: stand, do not walk on as recorded.
        const bool steps = std::any_of(pending_.begin(), pending_.end(),
                                       [](const Command& c) { return c.type == CommandType::Move; });
        if (cut && !steps && !resolution_) pending_.insert(pending_.begin(), Command::move(0, 0));
        for (Command command : pending_) {
            command.tick = tick_;
            log.push_back(command);
        }
    }
    pending_.clear();
}

void Simulation::forgetMeddling() {
    replayUntil_ = meddled_ = 0;
    unmeddled_.reset();
    conflict_ = {};
    broke_ = false;
}

// The recording stops here: what is left of it is dropped, and you stand.
void Simulation::stopReplay() {
    broke_ = false;
    replayUntil_ = 0;
    auto& log = live_.commands;
    while (!log.empty() && log.back().tick > tick_) log.pop_back();
    Command stand = Command::move(0, 0);
    stand.tick = tick_ + 1;
    log.push_back(stand);
    next_.back() = std::min(next_.back(), log.size() - 1);
    while (!live_.results.empty() && live_.results.back().command >= log.size() - 1) live_.results.pop_back();
    live_.walked.resize(std::min<std::size_t>(live_.walked.size(), tick_ / kWalkSample));
    while (!snapshots_.empty() && snapshots_.back()->tick > tick_) snapshots_.pop_back();
}

void Simulation::undoMeddling() {
    if (!unmeddled_) return;
    const std::uint32_t at = meddled_;
    live_ = std::move(*unmeddled_);
    forgetMeddling();
    snapshots_.clear();
    forgetRecords(0);
    resetToStart();
    seekTo(at - 1);
}

void Simulation::step() {
    // Doing otherwise from before what brought a rift about also undoes how it was resolved. A
    // blast is not doing otherwise.
    if (!resolution_ && !resolved_.empty() &&
        std::any_of(pending_.begin(), pending_.end(), [](const Command& c) { return c.type != CommandType::Explode; })) {
        unresolve(tick_ + 1);
    }
    ++tick_;
    searches_ = 0;

    takeInput();

    // What happens by itself comes first, so that a player's doing of the same tick wins.
    for (std::size_t n = 0; n < incidents_.size(); ++n) {
        if (incidents_[n].tick != tick_) continue;
        // Noted for showing: who is different after it. Nothing in the world reads this.
        std::vector<std::tuple<Condition, EntityState, std::uint8_t>> before;
        before.reserve(entities_.size());
        for (std::size_t i = 0; i < entities_.size(); ++i) {
            before.emplace_back(entities_[i].condition, entities_[i].state, moods_[i]);
        }
        happen(incidents_[n]);
        outcomes_.resize(incidents_.size());
        outcomes_[n].emplace();
        for (std::size_t i = 0; i < entities_.size(); ++i) {
            if (living(i) && before[i] != std::tuple{entities_[i].condition, entities_[i].state, moods_[i]}) {
                outcomes_[n]->push_back(static_cast<std::uint32_t>(i));
            }
        }
    }

    // 2. Every version of the player acts, oldest first, so the latest interaction wins.
    for (std::size_t t = 0; t < avatars_.size(); ++t) {
        const Track& track = t < echoes_.size() ? echoes_[t] : live_;
        while (next_[t] < track.commands.size() && track.commands[next_[t]].tick == tick_) {
            apply(t, next_[t]++);
        }
    }

    // An Echo recorded in a shorter loop stands still once its recording is over.
    for (std::size_t t = 0; t < echoes_.size(); ++t) {
        if (echoes_[t].length != 0 && tick_ > echoes_[t].length) avatars_[t].moveX = avatars_[t].moveY = 0;
    }

    // 3. The world and the players move.
    std::uint64_t hash = mix(trace_, tick_);
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        const Vec3i was = positions_[i];
        if (!obstacles_.empty()) reroute(i);
        updateEntity(i);
        if (!obstacles_.empty()) stopAtRocks(i, was);
        recordTrail(i, was);
        recordChange(i);
        hash = mix(mix(hash, positions_[i]), statusBits(entities_[i], moods_[i]));
    }
    trace_ = hash;
    for (Avatar& avatar : avatars_) {
        // While you resolve a rift, your present self waits where it did the thing.
        if (resolution_ && &avatar == &avatars_.back() && tick_ >= resolution_->cause) continue;
        walkAvatar(avatar);
        avatar.pathHash = mix(avatar.pathHash, avatar.position);
    }
    updatePlay();
    if (tick_ % kWalkSample == 0) {
        for (std::size_t t = 0; t < avatars_.size(); ++t) noteWalk(t);
    }
    if (broke_) stopReplay();

    if (tick_ == loopTicks_) {
        if (resolution_) giveUp();  // not in time
        else if (!forecasting_) finishLoop();
    }
    else if (tick_ % kSnapshotInterval == 0) takeSnapshot();
}

void Simulation::finishLoop() {
    forgetMeddling();
    // A loop without new interference must repeat the previous loop exactly.
    // In a level you play, walking about changes the world too: plates, doors, what is carried.
    const bool interfered = play() || std::any_of(live_.commands.begin(), live_.commands.end(),
                                                  [](const Command& c) { return c.touchesWorld(); });
    if (!interfered && lastLoop_ && *lastLoop_ != trace_) ++mismatches_;
    lastLoop_ = trace_;
    // A new doing of yours, such as a rock, may rightly move an Echo a little.
    for (std::size_t t = 0; t < echoes_.size(); ++t) {
        if (!interfered && echoes_[t].pathHash != 0 && avatars_[t].pathHash != echoes_[t].pathHash) ++mismatches_;
        echoes_[t].pathHash = avatars_[t].pathHash;
    }

    if (!live_.commands.empty()) {
        live_.loop = loopsCompleted_;
        live_.length = loopTicks_;
        live_.pathHash = avatars_.back().pathHash;
        echoes_.push_back(std::move(live_));
        live_ = {};
    }
    ++loopsCompleted_;
    resolved_.clear();  // the loop is over: how it was resolved stays
    snapshots_.clear();
    forgetRecords(0);  // a new loop, or other inputs
    forgetMeddling();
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
    snapshots_.insert(at, capture());
}

std::shared_ptr<const Simulation::Snapshot> Simulation::capture() const {
    auto snapshot = std::make_shared<Snapshot>(Snapshot{tick_, trace_, {}, avatars_, obstacles_, playState_});
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        if (disturbed(i)) {
            snapshot->disturbed.push_back({static_cast<std::uint32_t>(i), entities_[i].state, entities_[i].condition,
                                           moods_[i], motions_[i], ways_[i]});
        }
    }
    return snapshot;
}

namespace {
constexpr std::uint32_t kCloseStop = 6;  // ticks between the stops kept for going backwards
}

void Simulation::prepareRewind(Rewind& rewind, std::uint32_t ticks) const {
    if (!rewind.builder) {
        if (!rewind.stops.empty() && rewind.stops.front()->tick == 0) return;  // nothing before it
        const std::uint32_t until = rewind.stops.empty() ? tick_ : rewind.stops.front()->tick - 1;
        if (tick_ == 0) return;
        rewind.until = until;
        rewind.builder = std::make_shared<Simulation>(*this);
        rewind.builder->jumpTowards(rewind.stops.empty() ? until - 1 : until);
        rewind.earlier.clear();
    }
    Simulation& builder = *rewind.builder;
    for (; ticks > 0 && builder.tick_ < rewind.until; --ticks) {
        if (builder.tick_ % kCloseStop == 0 || rewind.earlier.empty()) rewind.earlier.push_back(builder.capture());
        builder.step();
    }
}

void Simulation::rewindTo(std::uint32_t target, Rewind& rewind) {
    if (target >= tick_) return;
    pending_.clear();
    const std::uint32_t back = tick_ - target;
    auto& stops = rewind.stops;
    while (!stops.empty() && stops.back()->tick > target) stops.pop_back();
    if (stops.empty()) {  // out of the stretch shown last
        if (rewind.builder && target <= rewind.until) {
            prepareRewind(rewind, rewind.until);  // whatever of it is left to do
            stops = std::move(rewind.earlier);
            while (!stops.empty() && stops.back()->tick > target) stops.pop_back();
        }
        rewind.builder.reset();
        rewind.earlier.clear();
    }
    if (stops.empty()) {  // not ready, as after a long step: worked out here and now
        jumpTowards(target);
        while (tick_ < target) {
            if (tick_ % kCloseStop == 0 || stops.empty()) stops.push_back(capture());
            step();
        }
        if (stops.empty()) stops.push_back(capture());
    } else {
        restore(*stops.back());
        while (tick_ < target) step();
    }
    prepareRewind(rewind, 2 * back);  // twice as fast as it is used up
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
    obstacles_ = snapshot.obstacles;
    playState_ = snapshot.play;
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        const auto route = routeOf(i);
        cursors_[i] = segmentAt(route, tick_);
        positions_[i] = tween(route[cursors_[i]], route[cursors_[i] + 1], tick_);
    }
    for (const Disturbed& d : snapshot.disturbed) {
        entities_[d.id].state = d.state;
        entities_[d.id].condition = d.condition;
        moods_[d.id] = d.mood;
        // Still on plan: only their condition or mood differs.
        if (d.state == EntityState::Neutral) continue;
        motions_[d.id] = d.motion;
        ways_[d.id] = d.way;
        if (d.way) followWay(d.id);
        const Motion& m = motions_[d.id];
        positions_[d.id] = d.state == EntityState::Held ? m.from.position : alongMotion(m, tick_);
    }
    for (const Avatar& avatar : avatars_) {
        if (avatar.body != kNoBody && entities_[avatar.body].state == EntityState::Possessed) {
            positions_[avatar.body] = avatar.position;
        }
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

std::vector<Vec3i> Simulation::wayAhead(std::size_t index) const {
    std::vector<Vec3i> ahead;
    if (ways_[index]) {
        for (const Waypoint& w : *ways_[index]) {
            if (w.tick > tick_) ahead.push_back(w.position);
        }
    }
    if (ahead.empty()) ahead.push_back(motions_[index].to.position);
    return ahead;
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
        hash = mix(mix(hash, positions_[i]), statusBits(entities_[i], moods_[i]));
    }
    for (const Avatar& avatar : avatars_) hash = mix(hash, avatar.position);
    for (const Obstacle& o : obstacles_) hash = mix(mix(hash, o.at), static_cast<std::uint32_t>(o.radius));
    if (play()) {
        const PlayState& p = playState_;
        hash = mix(mix(hash, p.open), p.carrier);
        hash = mix(hash, static_cast<std::uint32_t>(p.delivered + 2 * p.completed));
    }
    return hash;
}

}  // namespace sim
