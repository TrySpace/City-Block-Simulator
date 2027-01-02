#include "sim/simulation.h"

#include <algorithm>
#include <tuple>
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

// State, condition and mood as one value for hashing.
inline std::uint32_t statusBits(const Entity& e, std::uint8_t mood) {
    return static_cast<std::uint32_t>(e.state) | static_cast<std::uint32_t>(e.condition) << 8 |
           static_cast<std::uint32_t>(mood) << 16;
}

bool isObject(EntityKind kind) { return kind == EntityKind::StaticObject || kind == EntityKind::MovingObject; }

}  // namespace

SimConfig clamped(SimConfig config) {
    config.entityCount = std::clamp(config.entityCount, kMinEntities, kMaxEntities);
    config.loopSeconds = std::clamp(config.loopSeconds, kMinLoopSeconds, kMaxLoopSeconds);
    config.routine = std::min(config.routine, kStressRoutine);
    config.days = std::clamp(config.days, 1u, kMaxDays);
    config.events = std::min(config.events, 1u);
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
    if (map() && !map()->cast.empty()) {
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
            const Vec3i sides[4] = {{thing.at.x, thing.at.y + ry + reach, 0}, {thing.at.x + rx + reach, thing.at.y, 0},
                                    {thing.at.x, thing.at.y - ry - reach, 0}, {thing.at.x - rx - reach, thing.at.y, 0}};
            std::int64_t best = INT64_MAX;
            for (const Vec3i& side : sides) {
                if (side.x < 0 || side.y < 0 || side.x > edge || side.y > edge || nav_->blocked(side)) continue;
                std::int64_t score = distance(side, {middle, middle, 0});
                for (const std::int32_t out : {0, 2'000, 4'000}) {
                    const Vec3i probe{side.x + (side.x > thing.at.x) * out - (side.x < thing.at.x) * out,
                                      side.y + (side.y > thing.at.y) * out - (side.y < thing.at.y) * out, 0};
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

std::vector<Vec3i> Simulation::wayBetween(const Vec3i& from, const Vec3i& to) const {
    if (!nav_) return {to};
    ++searches_;
    return wayOnGround(ground(), from, to, nav_->anchorNear(to, 3'000));
}

void Simulation::send(std::size_t index, std::vector<Vec3i> way, std::int64_t speed, std::uint32_t arrive) {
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
    if (map() && !map()->cast.empty()) {  // as written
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
        moods_[i] = 0;
        ways_[i].reset();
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
    cutTrails(0);  // a new loop, or other inputs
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
            ways_[id].reset();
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
        ways_[i].reset();
        entities_[i].state = EntityState::Knocked;
        motions_[i] = {{tick_, from}, {tick_ + kKnockTicks, to}};

        // The living are hurt by closeness: the inner third kills, the middle third injures.
        if (!living(i) || entities_[i].condition == Condition::Dead) continue;
        if (away * 3 > radius) moods_[i] |= kShaken;
        if (away * 3 <= radius) {
            entities_[i].condition = Condition::Dead;
            dead.push_back(i);
        } else if (away * 3 <= radius * 2) {
            entities_[i].condition = Condition::Injured;
        }
    }
    if (!dead.empty()) reactToDeaths({centre.x, centre.y, floor * kFloorHeight}, radius, dead);
}

// Those just outside the blast saw it: they are distressed, and people phone for an
// ambulance or a friend. Friends of the dead get the bad news wherever they are, grieve and
// go home. Only those the blast itself left alone act on it. Which of these someone can do
// is set by their type.
void Simulation::reactToDeaths(const Vec3i& centre, std::int64_t radius, const std::vector<std::size_t>& dead) {
    const auto free = [&](std::size_t i) {
        const Entity& e = entities_[i];
        return e.condition == Condition::Healthy &&
               (e.state == EntityState::Neutral || e.state == EntityState::Returning);
    };
    for (const std::size_t victim : dead) {
        for (const std::uint32_t other : friends_[victim]) {
            if (other == kNoFriend || entities_[other].condition == Condition::Dead) continue;
            const TypeInfo& type = (*types_)[entities_[other].type];
            if (!type.grieves) continue;
            moods_[other] |= kGrieving;
            if (free(other)) {
                walkTo(other, routeOf(other).front().position, type.catchUp, EntityState::GoingHome);
            }
        }
    }
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        if (!living(i) || entities_[i].condition == Condition::Dead) continue;
        const std::int64_t away = distance(centre, positions_[i]);
        if (away <= radius || away > radius + kWitnessReach || floorOf(positions_[i]) != floorOf(centre)) continue;
        moods_[i] |= kDistressed;
        if (!(*types_)[entities_[i].type].phones || !free(i)) continue;
        entities_[i].state = i % 3 == 0 ? EntityState::CallingAmbulance : EntityState::CallingFriend;
        ways_[i].reset();
        motions_[i] = {{tick_, positions_[i]}, {tick_ + kCallTicks, positions_[i]}};
    }
}

void Simulation::walkTo(std::size_t index, const Vec3i& target, std::int64_t speed, EntityState state) {
    entities_[index].state = state;
    send(index, wayBetween(positions_[index], target), speed, 0);
}

// The injured who seek medical help go to the hospital, to the nearest clinic, or home for a
// plaster: which of the three is fixed per entity by the seed. Others go home. Limping is
// half walking speed.
void Simulation::seekCare(std::size_t index) {
    Vec3i target = routeOf(index).front().position;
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
                if (p < interiors_.size() && !interiors_[p].chambers.empty()) {
                    // The room that what is wrong with them calls for.
                    const bool sick = (moods_[index] & kSick) != 0;
                    const bool hurt = entities_[index].condition == Condition::Injured;
                    const RoomKind kind = hurt ? (sick ? RoomKind::IntensiveCare : RoomKind::Emergency)
                                          : sick ? RoomKind::Ward
                                                 : RoomKind::Reception;
                    const Interior& in = interiors_[p];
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
    walkTo(index, target, std::max(1, type.catchUp / 2), EntityState::SeekingCare);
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
    for (std::uint32_t meet = tick_; meet < loopTicks_ && searches < 4;) {
        meet = std::min(meet + kStride, loopTicks_);
        while (route[segment + 1].tick < meet) ++segment;
        const Vec3i there = tween(route[segment], route[segment + 1], meet);
        if (distance(here, there) > speed * (meet - tick_)) continue;
        std::vector<Vec3i> way = wayBetween(here, there);
        ++searches;
        std::int64_t length = 0;
        Vec3i last = here;
        for (const Vec3i& p : way) {
            length += distance(last, p);
            last = p;
        }
        if (length <= speed * (meet - tick_)) {
            send(index, std::move(way), speed, meet);
            // Being there exactly on time is what lets the plan take over.
            if (arrival(index) == meet) return;
        }
        meet = std::max(meet, tick_ + static_cast<std::uint32_t>(length / speed));
    }
    const Vec3i home = route.back().position;
    send(index, wayBetween(here, home), speed, loopTicks_ + 1);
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
            positions_[i] = tick_ < motion.to.tick ? tween(motion.from, motion.to, tick_) : motion.to.position;
            if (tick_ == arrival(i)) {
                entity.state = EntityState::Neutral;
                ways_[i].reset();
                cursors_[i] = segmentAt(routeOf(i), tick_);
            }
            break;
        case EntityState::Knocked:
            positions_[i] = tick_ < motion.to.tick ? tween(motion.from, motion.to, tick_) : motion.to.position;
            if (isObject(entity.kind) || entity.condition == Condition::Dead) {
                if (tick_ >= motion.to.tick) entity.state = EntityState::Displaced;
            } else if (tick_ >= motion.to.tick + kStunTicks + entity.id % kTicksPerSecond && maySearch()) {
                // Not all on the same tick: each one getting up may need a way found.
                if (entity.condition == Condition::Injured) seekCare(i);
                else startReturn(i);
            }
            break;
        case EntityState::SeekingCare:
        case EntityState::GoingHome:
            positions_[i] = tick_ < motion.to.tick ? tween(motion.from, motion.to, tick_) : motion.to.position;
            if (tick_ == arrival(i)) entity.state = EntityState::Resting;
            break;
        case EntityState::CallingAmbulance:
        case EntityState::CallingFriend:
            // Nor do they all hang up on the same tick, for the same reason.
            if (tick_ >= motion.to.tick + entity.id % kTicksPerSecond && maySearch()) startReturn(i);
            break;
        case EntityState::Held:
        case EntityState::Displaced: break;
        case EntityState::Resting: restOver(i); break;
    }
}

void Simulation::step() {
    ++tick_;
    searches_ = 0;

    // 1. New live input replaces whatever the live log still held from this tick on.
    if (!pending_.empty()) {
        auto& log = live_.commands;
        while (!log.empty() && log.back().tick >= tick_) log.pop_back();
        next_.back() = std::min(next_.back(), log.size());
        // What was snapshotted from here on belongs to a future that no longer happens.
        while (!snapshots_.empty() && snapshots_.back()->tick >= tick_) snapshots_.pop_back();
        cutTrails(tick_);
        for (Command command : pending_) {
            command.tick = tick_;
            log.push_back(command);
        }
        pending_.clear();
    }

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
        const Vec3i was = positions_[i];
        updateEntity(i);
        recordTrail(i, was);
        recordChange(i);
        hash = mix(mix(hash, positions_[i]), statusBits(entities_[i], moods_[i]));
    }
    trace_ = hash;
    for (Avatar& avatar : avatars_) {
        walk(config_, avatar);
        avatar.pathHash = mix(avatar.pathHash, avatar.position);
    }

    if (tick_ == loopTicks_) finishLoop();
    else if (tick_ % kSnapshotInterval == 0) takeSnapshot();
}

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

// With more than one day to a loop, rest ends: whoever is hurt or ill stays off the next day
// too and comes back the one after, whoever had bad news is back the next morning. Not all on
// one tick, as each may need a way found.
void Simulation::restOver(std::size_t i) {
    if (config_.days < 2) return;
    const std::uint32_t day = loopTicks_ / config_.days;
    const std::uint32_t spread = std::max(1u, std::min(day / 4, 300u));
    if (tick_ % day != i % spread) return;
    Entity& entity = entities_[i];
    const std::uint32_t off = entity.condition == Condition::Injured || (moods_[i] & kSick) ? 2 : 1;
    if (tick_ / day < motions_[i].from.tick / day + off) return;
    entity.condition = Condition::Healthy;
    moods_[i] = 0;
    startReturn(i);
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
    else if (entity.state == EntityState::Returning && open) why = open->why;  // still getting back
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
    else if (why == Upset::Hurt || why == Upset::Ill) until = std::min(loopTicks_, (today + 2) * day);
    else if (why == Upset::BadNews) until = std::min(loopTicks_, (today + 1) * day);
    list.push_back({tick_, until, why, false});
}

void Simulation::cutTrails(std::uint32_t from) {
    const std::uint32_t day = loopTicks_ / config_.days;
    for (auto& list : changes_) {
        while (!list.empty() && list.back().from >= from) list.pop_back();
        if (list.empty() || list.back().until < from) continue;
        // Still going on at the cut: how it ends is open again.
        PlanChange& last = list.back();
        last.over = false;
        const std::uint32_t days = last.why == Upset::Hurt || last.why == Upset::Ill ? 2 : last.why == Upset::BadNews ? 1 : 0;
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
    cutTrails(0);  // a new loop, or other inputs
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
        if (entities_[i].state != EntityState::Neutral || entities_[i].condition != Condition::Healthy ||
            moods_[i] != 0) {
            snapshot->disturbed.push_back({static_cast<std::uint32_t>(i), entities_[i].state, entities_[i].condition,
                                           moods_[i], motions_[i], ways_[i]});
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
        moods_[d.id] = d.mood;
        // Still on plan: only their condition or mood differs.
        if (d.state == EntityState::Neutral) continue;
        motions_[d.id] = d.motion;
        ways_[d.id] = d.way;
        if (d.way) followWay(d.id);
        const Motion& m = motions_[d.id];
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
    return hash;
}

}  // namespace sim
