// Determinism and behaviour tests. Runs without a window; exit code 0 means all passed.

#include <iterator>
#include <algorithm>
#include <cstdio>
#include <string>
#include <set>
#include <map>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <vector>

#include "autoplay.h"
#include "autoplay.h"
#include "inspect.h"
#include "pick.h"
#include "reshape.h"
#include "scenarios.h"
#include "session.h"
#include "settings.h"
#include "sim/routes.h"
#include "sim/random.h"
#include "sim/simulation.h"

namespace {

int failures = 0;

#define CHECK(condition)                                                  \
    do {                                                                  \
        if (!(condition)) {                                               \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #condition); \
            ++failures;                                                   \
        }                                                                 \
    } while (false)

void runLoop(sim::Simulation& s) {
    for (std::uint32_t i = 0; i < s.loopTicks(); ++i) s.step();
}

// Every route starts at tick 0, ends on the last tick where it started, has increasing
// ticks and stays on the map. Every kind of entity occurs.
void routesAreWellFormed() {
    for (const std::uint32_t seconds : {1u, 2u, 60u, 600u}) {
        const sim::Simulation s({500, seconds, 7, 200});
        bool ok = true;
        int kinds[4] = {};
        for (std::size_t i = 0; i < s.entities().size(); ++i) {
            const auto route = s.routeOf(i);
            ++kinds[static_cast<int>(s.entities()[i].kind)];
            ok = ok && route.size() >= 2 && route.front().tick == 0 && route.back().tick == s.loopTicks() &&
                 route.front().position == route.back().position;
            ok = ok && (s.entities()[i].kind != sim::EntityKind::StaticObject || route.size() == 2);
            for (std::size_t w = 0; ok && w < route.size(); ++w) {
                const auto& p = route[w].position;
                ok = p.x >= 0 && p.x <= 200'000 && p.y >= 0 && p.y <= 200'000 && (p.z == 0 || s.entities()[i].kind == sim::EntityKind::MovingObject) &&
                     (w == 0 || route[w].tick > route[w - 1].tick);
            }
        }
        CHECK(ok);
        CHECK(kinds[0] > 0 && kinds[1] > 0 && kinds[2] > 0 && kinds[3] > 0);
    }
}

// Steps once with the given commands.
void act(sim::Simulation& s, std::initializer_list<sim::Command> commands) {
    for (const auto& command : commands) s.queue(command);
    s.step();
}

void stepTo(sim::Simulation& s, std::uint32_t tick) {
    while (s.tick() < tick) s.step();
}

// Index of the first entity of a kind that is moving at the given tick.
std::size_t findMover(const sim::Simulation& s, sim::EntityKind kind) {
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        if (s.entities()[i].kind == kind && s.routeOf(i).size() > 6) return i;
    }
    return 0;
}

// A loop of play with movement, a hold, an explosion and a release.
void playScript(sim::Simulation& s) {
    const std::int32_t middle = s.config().mapSizeMetres * 500;
    stepTo(s, 20);
    act(s, {sim::Command::move(1, 0), sim::Command::hold(3)});
    stepTo(s, 90);
    act(s, {sim::Command::move(1, 1)});
    stepTo(s, 200);
    act(s, {sim::Command::explode(middle, middle, 40'000)});
    stepTo(s, 400);
    act(s, {sim::Command::release(3), sim::Command::move(0, -1)});
    stepTo(s, 600);
    act(s, {sim::Command::move(0, 0)});
}

void quietLoopsRepeat() {
    sim::Simulation a({1000, 60, 1, 200}), b({1000, 60, 1, 200});
    const auto start = a.stateChecksum();
    runLoop(a);
    CHECK(a.tick() == 0);
    CHECK(a.stateChecksum() == start);
    const auto first = a.lastLoopChecksum();
    for (int i = 0; i < 4; ++i) runLoop(a);
    runLoop(b);
    CHECK(a.loopsCompleted() == 5);
    CHECK(a.mismatches() == 0);
    CHECK(a.lastLoopChecksum() == first);
    CHECK(b.lastLoopChecksum() == first);
    CHECK(a.echoTracks().empty());

    sim::Simulation other({1000, 60, 2, 200});
    runLoop(other);
    CHECK(other.lastLoopChecksum() != first);
}

// Types inherit from their parents, may override, and a broken file is refused with a reason.
void typesInherit() {
    const auto types = sim::Taxonomy::builtin();
    const std::uint8_t dog = types->find("dog"), creature = types->find("creature"), car = types->find("car");
    CHECK(dog != sim::kNoType && creature != sim::kNoType && car != sim::kNoType);
    CHECK(types->isA(dog, creature) && !types->isA(creature, dog) && types->isA(dog, 0));
    CHECK((*types)[dog].living && !(*types)[dog].phones && !(*types)[dog].medical);  // from "creature"
    CHECK((*types)[dog].slowest == 30 && (*types)[dog].catchUp == 133);              // own and inherited
    CHECK((*types)[car].kind == sim::EntityKind::MovingObject && !(*types)[car].living);
    CHECK((*types)[types->find("cafe")].role == sim::Role::Leisure);  // overrides "commercial"
    CHECK(!types->variantOf(dog, 7).empty() && types->variantOf(car, 7).empty());

    std::string error;
    CHECK(!sim::Taxonomy::parse("not json", error) && !error.empty());
    CHECK(!sim::Taxonomy::parse(R"({"types":[{"id":"a"},{"id":"b","parent":"c"}]})", error));
    CHECK(!sim::Taxonomy::parse(R"({"types":[{"id":"a"},{"id":"a","parent":"a"}]})", error));
    CHECK(!sim::Taxonomy::parse(R"({"types":[{"id":"a","kind":"ghost"}]})", error));

    // A world built from other types: only what they describe.
    const auto cats = sim::Taxonomy::parse(
        R"({"types":[{"id":"e"},{"id":"cat","parent":"e","kind":"creature","weight":1,"living":true,
            "speed":[20,40],"movement":"wander"}]})",
        error);
    CHECK(cats);
    if (!cats) return;
    const sim::Simulation s({50, 10, 1, 200}, cats);
    bool allCats = s.places().empty();
    for (const sim::Entity& e : s.entities()) allCats = allCats && e.type == 1;
    CHECK(allCats);
}

// People's plans have activities, and a blast leaves feelings behind that go with the loop.
void activitiesAndMoods() {
    sim::Simulation s({1000, 60, 1, 200});
    int activities[sim::kActivityCount] = {};
    for (int tick = 0; tick < 900; ++tick) s.step();
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        if (s.entities()[i].kind == sim::EntityKind::Npc) ++activities[static_cast<int>(s.activityOf(i))];
    }
    for (const int count : activities) CHECK(count > 0);
    act(s, {sim::Command::explode(100'000, 100'000, 60'000)});
    bool shaken = false, distressed = false, unfeeling = true;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        shaken = shaken || (s.moodOf(i) & sim::kShaken);
        distressed = distressed || (s.moodOf(i) & sim::kDistressed);
        if (!s.types()[s.entities()[i].type].living) unfeeling = unfeeling && s.moodOf(i) == 0;
    }
    CHECK(shaken && distressed && unfeeling);
    while (s.loopsCompleted() == 0) s.step();
    bool calm = true;
    for (std::size_t i = 0; i < s.entities().size(); ++i) calm = calm && s.moodOf(i) == 0;
    CHECK(calm);
}

// Paths go round walls, through gaps, and keep cars on roads.
void pathsGoRound() {
    const auto types = sim::Taxonomy::builtin();
    sim::MapData map;
    map.sizeMetres = 50;
    sim::MapThing wall;
    wall.type = types->find("fence");
    wall.shape = sim::Shape::Line;
    wall.radius = 200;
    wall.points = {{25'000, 0, 0}, {25'000, 40'000, 0}};  // open at the bottom
    map.things = {wall};
    sim::Nav nav(map, *types);
    const sim::Vec3i from{10'000, 10'000, 0}, to{40'000, 10'000, 0};
    CHECK(!nav.clear(from, to));
    const auto check = [&](const std::vector<sim::Vec3i>& way) {
        bool ok = !way.empty() && way.back() == to;
        sim::Vec3i here = from;
        std::int64_t length = 0;
        for (const sim::Vec3i& p : way) {
            ok = ok && nav.clear(here, p);
            length += sim::distance(here, p);
            here = p;
        }
        return ok && length > 60'000 && length < 90'000;  // down, through and back up
    };
    CHECK(check(nav.path(from, to)));
    const int anchor = nav.addAnchor(to);
    CHECK(check(nav.pathToAnchor(from, anchor)));
    CHECK(check(sim::smoothed(from, nav.path(from, to), &nav)) );
}

// Every predefined map: nobody's plan walks through anything solid, many live in the big
// buildings, and a loop with a blast replays and survives a save.
// Time rifts: an Echo holds someone; changing what that comes to opens a rift.
void riftsWork() {
    sim::Simulation s(sim::SimConfig{1000, 60, 7, 200});
    std::uint32_t npc = 0;
    while (s.entities()[npc].kind != sim::EntityKind::Npc) ++npc;
    const auto run = [&](std::uint32_t to) {
        while (s.tick() < to) s.step();
    };
    const auto finish = [&] {
        const auto loop = s.loopsCompleted();
        while (s.loopsCompleted() == loop) s.step();
    };
    run(900);
    s.queue(sim::Command::hold(npc));
    finish();
    CHECK(s.echoTracks().size() == 1 && s.echoTracks()[0].results.size() == 1);
    CHECK(s.echoTracks()[0].results[0].done);

    // Left alone, nothing is foreseen and nothing happens.
    sim::RiftWatch watch;
    run(100);
    CHECK(s.foresee().empty());
    CHECK(watch.update(s).stage == sim::RiftWatch::Stage::Calm);
    const auto untouched = s.stateChecksum();

    // A blast that kills whom the Echo is going to hold opens a rift at once.
    const sim::Vec3i at = s.positions()[npc];
    s.queue(sim::Command::explode(at.x, at.y, 6000));
    s.step();
    CHECK(!s.foresee().empty());
    CHECK(watch.update(s).stage == sim::RiftWatch::Stage::Open);
    CHECK(watch.state().rift.why == sim::RiftWhy::NotDone && watch.state().rift.subject == npc);
    CHECK(watch.state().cause == 101);
    s.takeBack(watch.state().cause);
    CHECK(s.tick() == 100 && s.stateChecksum() == untouched);
    CHECK(watch.update(s).stage == sim::RiftWatch::Stage::Calm);
    CHECK(s.foresee().empty());

    // Holding them first can still be undone: a warning, and a rift once it takes effect.
    s.queue(sim::Command::hold(npc));
    s.step();
    CHECK(watch.update(s).stage == sim::RiftWatch::Stage::Coming);
    CHECK(watch.state().rift.tick == 901 && watch.state().cause == 101);
    CHECK(s.rifts().empty());
    while (s.tick() < 901) {
        s.step();
        watch.update(s);
    }
    CHECK(watch.state().stage == sim::RiftWatch::Stage::Open);
    CHECK(s.rifts().size() == 1 && s.rifts()[0].track == 0);
    s.takeBack(watch.state().cause);
    CHECK(s.tick() == 100 && watch.update(s).stage == sim::RiftWatch::Stage::Calm);
    finish();
    CHECK(s.mismatches() == 0 && s.echoTracks().size() == 1);
}

// Resolving: the Echo lets go of whom you held, so that it can hold them as it did.
void resolvingWorks() {
    sim::Simulation s(sim::SimConfig{1000, 60, 7, 200});
    std::uint32_t npc = 0;
    while (s.entities()[npc].kind != sim::EntityKind::Npc) ++npc;
    const auto run = [&](std::uint32_t to) {
        while (s.tick() < to) s.step();
    };
    run(900);
    s.queue(sim::Command::hold(npc));
    run(1000);
    while (s.loopsCompleted() == 0) s.step();
    const sim::Track original = s.echoTracks()[0];

    sim::RiftWatch watch;
    const auto cause = [&] {
        run(100);
        s.queue(sim::Command::hold(npc));
        while (watch.update(s).stage != sim::RiftWatch::Stage::Open && s.tick() < 1200) s.step();
        CHECK(watch.state().stage == sim::RiftWatch::Stage::Open && watch.state().opened == 901);
    };
    cause();
    const auto at = watch.state();
    CHECK(s.startResolving(at.rift, at.cause, at.opened));
    CHECK(s.resolving() && s.tick() == 100 - sim::kRunUp && s.resolving()->actions.size() == 1);
    // Giving up leaves everything as it was before you did anything.
    s.giveUp();
    CHECK(!s.resolving() && s.tick() == 100 && s.foresee().empty());
    CHECK(s.echoTracks()[0].commands.size() == original.commands.size());

    watch.reset();
    run(0);
    s.seekTo(50);
    cause();
    CHECK(s.startResolving(watch.state().rift, watch.state().cause, watch.state().opened));
    run(150);
    s.queue(sim::Command::release(npc));
    run(900);
    CHECK(!s.tryReturn());  // not done yet
    s.queue(sim::Command::hold(npc));
    s.step();
    CHECK(s.resolving()->actions[0].met);
    std::optional<std::uint32_t> back;
    while (s.resolving() && s.tick() < 1200 && !(back = s.tryReturn())) s.step();
    CHECK(back && *back == 900);
    CHECK(!s.resolving() && s.echoTracks().size() == 1);
    run(back.value_or(0));
    CHECK(s.foresee().empty() && s.rifts().empty());
    watch.reset();
    CHECK(watch.update(s).stage == sim::RiftWatch::Stage::Calm);
    while (s.loopsCompleted() == 1) s.step();
    CHECK(s.mismatches() == 0 && s.echoTracks().size() == 2);
    while (s.loopsCompleted() == 2) s.step();
    CHECK(s.mismatches() == 0 && s.rifts().empty());
}

// A rock in an Echo's way: it cannot walk as it did, and resolving that is walking round.
void obstaclesWork() {
    sim::Simulation s(sim::SimConfig{200, 60, 7, 200});
    const auto run = [&](std::uint32_t to) {
        while (s.tick() < to) s.step();
    };
    // The first loop walks straight east.
    s.queue(sim::Command::move(1, 0));
    run(150);
    s.queue(sim::Command::move(0, 0));
    while (s.loopsCompleted() == 0) s.step();
    CHECK(s.echoTracks()[0].walked.size() == s.loopTicks() / sim::kWalkSample);
    run(30);
    const sim::Vec3i start = s.avatars().back().position;
    CHECK(s.foresee().empty());

    // A rock ahead of the Echo: a warning, and a rift once it gets there.
    sim::RiftWatch watch;
    s.queue(sim::Command::drop(start.x + 10'000, start.y, sim::kRockRadius));
    s.step();
    CHECK(s.obstacles().size() == 1);
    CHECK(watch.update(s).stage == sim::RiftWatch::Stage::Coming);
    CHECK(watch.state().rift.why == sim::RiftWhy::Blocked);
    // Lifting it again clears the warning.
    s.queue(sim::Command::lift(start.x + 10'000, start.y));
    s.step();
    CHECK(s.obstacles().empty() && watch.update(s).stage == sim::RiftWatch::Stage::Calm);
    s.queue(sim::Command::drop(start.x + 10'000, start.y, sim::kRockRadius));
    while (s.tick() < 600 && watch.update(s).stage != sim::RiftWatch::Stage::Open) s.step();
    CHECK(watch.state().stage == sim::RiftWatch::Stage::Open);
    CHECK(s.avatars()[0].position.x < start.x + 10'000);  // stopped short of it

    // As the Echo: round it, and on to where it stood.
    const sim::Track original = s.echoTracks()[0];
    CHECK(s.startResolving(watch.state().rift, watch.state().cause, watch.state().opened));
    const std::uint32_t cause = s.resolving()->cause;
    std::optional<std::uint32_t> back;
    while (s.resolving() && s.tick() < 900 && !back) {
        const sim::Vec3i p = s.avatars()[0].position;
        const sim::Vec3i goal = sim::walkedAt(s.config(), original, s.tick() + 30);
        const bool beside = p.x > start.x + 6'000 && p.x < start.x + 14'000;
        const std::int32_t wanted = beside ? start.y + 3'000 : start.y;
        const int dx = goal.x > p.x + 150 ? 1 : goal.x < p.x - 150 ? -1 : 0;
        const int dy = wanted > p.y + 150 ? 1 : wanted < p.y - 150 ? -1 : 0;
        if (s.tick() >= cause) s.queue(sim::Command::move(dx, dy, 266));
        s.step();
        back = s.tryReturn();
    }
    CHECK(back.has_value());
    run(back.value_or(0));
    CHECK(s.rifts().empty() && s.foresee().empty() && s.obstacles().size() == 1);
    while (s.loopsCompleted() == 1) s.step();
    while (s.loopsCompleted() == 2) s.step();
    CHECK(s.mismatches() == 0 && s.rifts().empty() && s.echoTracks().size() == 2);
}

// A rock on someone's way: they take another, never walking into it, and are back on their
// day afterwards. A doorway under one lets nobody through.
void rocksAreWalkedRound() {
    sim::Simulation s(sim::SimConfig{200, 60, 7, 200});
    // Someone who is on the move: drop a rock where they will be.
    std::size_t walker = 0;
    sim::Vec3i spot;
    sim::Simulation ahead(sim::SimConfig{200, 60, 7, 200});
    const auto at = [&](std::uint32_t tick) {
        ahead.seekTo(tick);
        return ahead.positions();
    };
    const auto first = at(200);
    const std::vector<sim::Vec3i> before(first.begin(), first.end());
    const auto second = at(260);
    const std::vector<sim::Vec3i> middle(second.begin(), second.end());
    const auto after = at(320);
    for (std::size_t i = 0; i < before.size(); ++i) {
        if (!sim::isObject(s.entities()[i].kind) && sim::distance(before[i], middle[i]) > 4'000 &&
            sim::distance(middle[i], after[i]) > 4'000) {
            walker = i;
            spot = middle[i];
            break;
        }
    }
    CHECK(spot != sim::Vec3i{});
    while (s.tick() < 100) s.step();
    s.queue(sim::Command::drop(spot.x, spot.y, sim::kRockRadius));
    bool detoured = false, inside = false;
    while (s.tick() < 900) {
        s.step();
        detoured = detoured || s.entities()[walker].state != sim::EntityState::Neutral;
        inside = inside || sim::distance(s.positions()[walker], spot) < sim::kRockRadius;
    }
    CHECK(detoured && !inside);
    // The same again from a snapshot.
    const sim::Vec3i there = s.positions()[walker];
    s.seekTo(400);
    s.seekTo(900);
    CHECK(s.positions()[walker] == there);
}

// Rocks all over a map, doorways and rooms among the places: nobody walks into one.
void nobodyWalksIntoRocks(std::uint32_t map) {
    sim::SimConfig config{200, 60, 7, 200};
    config.map = map;
    sim::Simulation s(config);
    // Where people will be going.
    std::vector<sim::Vec3i> rocks;
    s.seekTo(600);
    for (std::size_t i = 0; i < s.entities().size() && rocks.size() < 30; ++i) {
        if (!sim::isObject(s.entities()[i].kind)) rocks.push_back(s.positions()[i]);
    }
    s.seekTo(100);
    for (const sim::Vec3i& at : rocks) s.queue(sim::Command::drop(at.x, at.y, sim::kRockRadius, sim::floorOf(at)));
    s.step();
    const auto under = [&](const sim::Vec3i& p) {
        return std::any_of(s.obstacles().begin(), s.obstacles().end(), [&](const sim::Obstacle& o) {
            return sim::floorOf(o.at) == sim::floorOf(p) && sim::distance({o.at.x, o.at.y, p.z}, p) < o.radius;
        });
    };
    std::size_t entered = 0;
    std::vector<sim::Vec3i> was(s.positions().begin(), s.positions().end());
    while (s.tick() < 900) {
        s.step();
        for (std::size_t i = 0; i < was.size(); ++i) {
            const sim::EntityState state = s.entities()[i].state;
            if (!sim::isObject(s.entities()[i].kind) && state != sim::EntityState::Knocked &&
                under(s.positions()[i]) && !under(was[i])) {
                ++entered;
            }
            was[i] = s.positions()[i];
        }
    }
    CHECK(!s.obstacles().empty() && entered == 0);
}

// Possession: a body goes where you take it, is left confused, and finds its day again.
void possessionWorks() {
    sim::SimConfig config{200, 60, 7, 200};
    std::uint32_t npc = 0;
    // Puts the player beside them, as walking there would, and takes them.
    const auto take = [&](sim::Simulation& world) {
        const sim::Vec3i at = world.positions()[npc];
        world.queue(sim::Command::place(at.x, at.y));
        world.queue(sim::Command::possess(npc));
        world.step();
    };
    sim::Simulation s(config);
    while (s.entities()[npc].kind != sim::EntityKind::Npc) ++npc;
    const auto run = [&](std::uint32_t to) {
        while (s.tick() < to) s.step();
    };
    take(s);
    CHECK(s.entities()[npc].state == sim::EntityState::Possessed && s.avatars().back().body == npc);
    const sim::Vec3i from = s.positions()[npc];
    s.queue(sim::Command::move(1, 0));
    run(91);
    s.queue(sim::Command::move(0, 0));
    s.step();
    CHECK(s.positions()[npc].x > from.x + 3'000 && s.positions()[npc] == s.avatars().back().position);
    const sim::Vec3i carried = s.positions()[npc];
    s.seekTo(40);
    s.seekTo(92);
    CHECK(s.positions()[npc] == carried && s.avatars().back().body == npc);
    s.queue(sim::Command::leave());
    s.step();
    CHECK(s.entities()[npc].state == sim::EntityState::Confused && s.avatars().back().body == sim::kNoBody);
    run(93 + 3 * 30 + 5);
    CHECK(s.entities()[npc].state == sim::EntityState::Returning || s.entities()[npc].state == sim::EntityState::Neutral);
    while (s.loopsCompleted() == 0) s.step();
    while (s.loopsCompleted() == 1) s.step();
    CHECK(s.mismatches() == 0 && s.rifts().empty());

    // Taking what an Echo is about to take opens a rift.
    CHECK(s.foresee().empty());
    take(s);
    const auto coming = s.foresee();
    CHECK(s.avatars().back().body == sim::kNoBody || !coming.empty());

    // Reach is a rule of play, and a running world takes a new one.
    sim::Simulation far(config);
    const sim::Vec3i stand = far.positions()[npc];
    far.queue(sim::Command::place(stand.x + 2'000, stand.y));
    far.setRules(config.sameSpot, 1'000);
    far.queue(sim::Command::possess(npc));
    far.step();
    CHECK(far.avatars().back().body == sim::kNoBody);
    far.setRules(config.sameSpot, 5'000);
    far.queue(sim::Command::possess(npc));
    far.step();
    CHECK(far.avatars().back().body == npc);

    // A blast throws you out of what you are in.
    sim::Simulation hit(config);
    take(hit);
    const sim::Vec3i p = hit.positions()[npc];
    hit.queue(sim::Command::explode(p.x, p.y, 5'000));
    hit.step();
    CHECK(hit.avatars().back().body == sim::kNoBody && hit.entities()[npc].state != sim::EntityState::Possessed);
}

// The map with floors: people get upstairs by the stairs or the lift, and a blast stays on
// its own floor.
void floorsWork() {
    const auto types = sim::Taxonomy::builtin();
    sim::SimConfig config{150, 60, 1, 80};
    for (std::uint32_t number = 1; number <= types->maps().size(); ++number) {
        if (types->maps()[number - 1].floors() > 1) config.map = number;
    }
    CHECK(config.map != 0);
    sim::Simulation s(config);
    const int floors = s.map()->floors();
    std::vector<int> reached(static_cast<std::size_t>(floors), 0);
    int jumps = 0;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        const auto route = s.routeOf(i);
        for (std::size_t w = 0; w < route.size(); ++w) {
            const sim::Vec3i p = route[w].position;
            if (p.z % sim::kFloorHeight == 0) ++reached[std::min(floors - 1, sim::floorOf(p))];
            if (w == 0 || route[w - 1].position.z == p.z || s.entities()[i].kind == sim::EntityKind::MovingObject) continue;
            // A change of floor is a flight of stairs or a lift: a few metres, not the whole map.
            const std::int64_t dx = p.x - route[w - 1].position.x, dy = p.y - route[w - 1].position.y;
            if (dx * dx + dy * dy > 6'000LL * 6'000LL) ++jumps;
        }
    }
    CHECK(jumps == 0);
    for (int floor = 0; floor < floors; ++floor) CHECK(reached[static_cast<std::size_t>(floor)] > 0);

    stepTo(s, 600);
    const std::vector<sim::Vec3i> before(s.positions().begin(), s.positions().end());
    // The whole of the second floor goes up; nobody on another floor is touched.
    act(s, {sim::Command::explode(40'000, 40'000, 120'000, 1)});
    int hit = 0, elsewhere = 0, fixed = 0;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        const sim::Entity& entity = s.entities()[i];
        const bool struck = entity.state == sim::EntityState::Knocked || entity.condition != sim::Condition::Healthy;
        if (!struck) continue;
        if (sim::floorOf(before[i]) == 1) ++hit; else ++elsewhere;
        fixed += (*types)[entity.type].fixed;
    }
    CHECK(hit > 0);
    CHECK(elsewhere == 0);
    CHECK(fixed == 0);
}

// Looking into things: a day is a gapless list of destinations that agrees with where
// someone works, and clicking the same spot goes down through what lies there.
void inspectionWorks() {
    const auto types = sim::Taxonomy::builtin();
    sim::SimConfig config{300, 300, 1, 120};
    config.map = 1;
    sim::Simulation s(config);
    int worked = 0, agreed = 0, housed = 0, npcs = 0, turned = 0;
    bool gapless = true;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        if (s.entities()[i].kind != sim::EntityKind::Npc) continue;
        ++npcs;
        housed += viewer::homeSiteOf(s, i) >= 0;
        const auto stops = viewer::itinerary(s, i);
        CHECK(!stops.empty());
        if (stops.empty()) continue;
        gapless = gapless && stops.front().from == 0 && stops.back().to == s.loopTicks();
        for (std::size_t n = 1; n < stops.size(); ++n) gapless = gapless && stops[n].from == stops[n - 1].to;
        const int work = viewer::regularSiteOf(s, i, sim::Role::Work);
        for (const viewer::Stop& stop : stops) {
            turned += stop.activity == sim::Activity::Working && !stop.reached;
            if (stop.activity != sim::Activity::Working || stop.home || !stop.reached || stop.site < 0 || work < 0) continue;
            ++worked;
            agreed += stop.site == work;
        }
    }
    std::printf("work trips: %d reached, %d turned back\n", worked, turned);
    CHECK(gapless);
    CHECK(housed * 10 > npcs * 9);
    CHECK(worked > 10);
    CHECK(agreed * 10 >= worked * 9);

    // The middle of a building: the building, after anyone standing there.
    int office = -1;
    for (int site = 0; site < viewer::siteCount(s); ++site) {
        if (office < 0 && (*types)[viewer::siteType(s, site)].id == "office") office = site;
    }
    CHECK(office >= 0);
    if (office < 0) return;
    const auto under = viewer::pickables(s, viewer::siteCentre(s, office), 1'000, 0);
    CHECK(!under.empty() && under.back() == (viewer::Pickable{false, office}));
    const std::vector<viewer::Pickable> pile{{true, 1}, {true, 2}, {false, 3}};
    CHECK(viewer::nextPick(pile, std::nullopt, false) == pile[0]);
    CHECK(viewer::nextPick(pile, pile[0], true) == pile[1]);
    CHECK(viewer::nextPick(pile, pile[2], true) == pile[0]);
    CHECK(viewer::nextPick(pile, pile[1], false) == pile[0]);
    CHECK(!viewer::nextPick({}, pile[0], true));
}

// Things that happen by themselves: the same every loop and after any seek, and a player
// who gets there first can prevent them.
void incidentsWork() {
    sim::SimConfig config{300, 120, 1, 120, 1};  // the town square
    config.events = 1;
    sim::Simulation s(config);
    CHECK(s.incidents().size() >= 4);
    bool ordered = true;
    for (std::size_t n = 0; n < s.incidents().size(); ++n) {
        const sim::Incident& incident = s.incidents()[n];
        ordered = ordered && incident.tick > 0 && incident.tick < s.loopTicks() &&
                  (n == 0 || s.incidents()[n - 1].tick <= incident.tick);
    }
    CHECK(ordered);
    const auto harmed = [](const sim::Simulation& world) {
        int count = 0;
        for (std::size_t i = 0; i < world.entities().size(); ++i) {
            count += world.entities()[i].condition != sim::Condition::Healthy || world.moodOf(i) != 0;
        }
        return count;
    };
    stepTo(s, s.loopTicks() - 1);
    std::printf("incidents: %zu, %d hurt or shaken by the end of the day\n", s.incidents().size(), harmed(s));
    CHECK(harmed(s) > 0);
    const auto end = s.stateChecksum();
    s.seekTo(40);
    stepTo(s, s.loopTicks() - 1);
    CHECK(s.stateChecksum() == end);
    while (s.loopsCompleted() < 3) s.step();
    CHECK(s.mismatches() == 0);

    // Holding the one who was to get bad news keeps it from them.
    for (const sim::Incident& incident : s.incidents()) {
        if (incident.kind != sim::IncidentKind::BadNews) continue;
        sim::Simulation other(config);
        act(other, {sim::Command::hold(incident.subject)});
        stepTo(other, incident.tick + 1);
        CHECK((other.moodOf(incident.subject) & sim::kGrieving) == 0);
        sim::Simulation left(config);
        stepTo(left, incident.tick + 1);
        CHECK((left.moodOf(incident.subject) & sim::kGrieving) != 0);
    }
    // What each one really changed is noted as it is played, and the same after going back.
    {
        sim::SimConfig noted{300, 120, 1, 120, 1};
        noted.events = 1;
        sim::Simulation played(noted);
        CHECK(played.affectedBy(0) == nullptr);
        stepTo(played, played.loopTicks() - 1);
        std::size_t changed = 0;
        for (std::size_t n = 0; n < played.incidents().size(); ++n) {
            CHECK(played.affectedBy(n) != nullptr);
            if (played.affectedBy(n)) changed += played.affectedBy(n)->size();
        }
        CHECK(changed > 0);
        const std::size_t first = played.affectedBy(0) ? played.affectedBy(0)->size() : 0;
        played.seekTo(1);
        stepTo(played, played.loopTicks() - 1);
        CHECK(played.affectedBy(0) && played.affectedBy(0)->size() == first);
    }
}

// Who is on the way to a building: next, or after somewhere else; never both, and the same
// again after going back in time.
void comersWork() {
    sim::SimConfig config{300, 120, 1, 120, 1};
    sim::Simulation s(config);
    const auto plans = viewer::planVisits(s);
    stepTo(s, 200);
    int next = 0, later = 0;
    bool sound = true;
    std::vector<std::size_t> nextAt(static_cast<std::size_t>(viewer::siteCount(s)));
    for (int site = 0; site < viewer::siteCount(s); ++site) {
        const viewer::Comers comers = viewer::comersTo(s, plans, site);
        nextAt[static_cast<std::size_t>(site)] = comers.next.size();
        next += static_cast<int>(comers.next.size());
        later += static_cast<int>(comers.later.size());
        for (const viewer::Comer& comer : comers.next) sound = sound && comer.arrive > s.tick();
        for (const viewer::Comer& comer : comers.later) sound = sound && comer.arrive > s.tick();
    }
    std::printf("on the way at tick %u: %d next, %d later\n", s.tick(), next, later);
    CHECK(sound);
    CHECK(next > 0 && later > 0);
    CHECK(next <= 300);  // one next place each
    stepTo(s, 900);
    s.seekTo(200);
    for (int site = 0; site < viewer::siteCount(s); ++site) {
        CHECK(viewer::comersTo(s, plans, site).next.size() == nextAt[static_cast<std::size_t>(site)]);
    }
}

// Everyone whose occupation works has a job, each company has one head, and the same world
// gives the same jobs and names.
void jobsWork() {
    const sim::SimConfig config{1000, 60, 1, 120, 1};
    sim::Simulation s(config), again(config);
    std::map<int, int> heads, people;
    int jobs = 0;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        const sim::Job* job = s.jobOf(i);
        CHECK((job != nullptr) == (again.jobOf(i) != nullptr));
        if (!job) continue;
        ++jobs;
        CHECK(s.entities()[i].kind == sim::EntityKind::Npc);
        CHECK(job->position == again.jobOf(i)->position && job->company == again.jobOf(i)->company);
        if (job->company < 0) continue;
        ++people[job->company];
        heads[job->company] += job->position == sim::Position::Ceo;
    }
    std::printf("jobs: %d in %zu companies, e.g. %s\n", jobs, people.size(),
                people.empty() ? "" : s.companyName(people.begin()->first).c_str());
    CHECK(jobs > 0 && !people.empty());
    std::set<std::string> names;
    for (const auto& [company, count] : people) {
        CHECK(heads[company] == 1);
        names.insert(s.companyName(company));
        CHECK(!s.companyName(company).empty() && s.companyName(company) == again.companyName(company));
    }
    CHECK(names.size() == people.size());
}

// Buildings have rooms, nobody walks through a wall between two of them, and people who
// lead a company sit in the managers' office.
void interiorsWork() {
    const sim::SimConfig config{300, 120, 1, 120, 1};
    sim::Simulation s(config);
    int buildings = 0;
    for (const sim::Interior& in : s.interiors()) buildings += !in.chambers.empty();
    CHECK(buildings > 0);
    int indoors = 0, through = 0;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        if (s.entities()[i].kind != sim::EntityKind::Npc) continue;
        const auto route = s.routeOf(i);
        for (std::size_t w = 1; w < route.size(); ++w) {
            // Town square has two buildings that overlap a little; a spot there belongs to the
            // first of them, as it does for the routes.
            const auto rooms = s.rooms();
            const auto owner = [&](const sim::Vec3i& p) {
                for (std::size_t r = 0; r < rooms.size(); ++r) {
                    if (rooms[r].walled && std::abs(p.x - rooms[r].centre.x) <= rooms[r].halfX &&
                        std::abs(p.y - rooms[r].centre.y) <= rooms[r].halfY) {
                        return static_cast<int>(r);
                    }
                }
                return -1;
            };
            const int building = owner(route[w - 1].position);
            if (building < 0 || owner(route[w].position) != building) continue;
            const sim::Interior& in = s.interiors()[static_cast<std::size_t>(building)];
            const int a = in.chamberAt(route[w - 1].position), b = in.chamberAt(route[w].position);
            indoors += a >= 0;
            through += a >= 0 && b >= 0 && a != b;
        }
    }
    CHECK(indoors > 0);
    CHECK(through == 0);
    int leaders = 0, seated = 0;
    stepTo(s, s.loopTicks() * 3 / 10);
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        const sim::Job* job = s.jobOf(i);
        if (!job || job->company < 0 || job->position > sim::Position::Manager) continue;
        for (const sim::Interior& in : s.interiors()) {
            const int room = in.chamberAt(s.positions()[i]);
            if (room < 0) continue;
            ++leaders;
            seated += in.chambers[static_cast<std::size_t>(room)].kind == sim::RoomKind::ManagerOffice;
        }
    }
    std::printf("interiors: %d buildings, %d of %d leaders indoors are in a managers' office\n", buildings, seated,
                leaders);
    CHECK(seated > 0);
}

// No building of a predefined map stands in another: a spot has to belong to one of them.
void buildingsStandApart() {
    for (std::uint32_t map = 1; map <= sim::Taxonomy::builtin()->maps().size(); ++map) {
        sim::Simulation s({10, 30, 1, 120, map});
        const auto rooms = s.rooms();
        int overlapping = 0;
        for (std::size_t a = 0; a < rooms.size(); ++a) {
            for (std::size_t b = a + 1; b < rooms.size(); ++b) {
                overlapping += rooms[a].walled && rooms[b].walled && rooms[a].centre.z == rooms[b].centre.z &&
                               std::abs(rooms[a].centre.x - rooms[b].centre.x) < rooms[a].halfX + rooms[b].halfX &&
                               std::abs(rooms[a].centre.y - rooms[b].centre.y) < rooms[a].halfY + rooms[b].halfY;
            }
        }
        CHECK(overlapping == 0);
    }
}

// The levels: everyone and everything as written, and an untouched loop that plays the same
// every time, also after going back.
void levelsWork() {
    std::vector<std::string> texts;
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::directory_iterator(LEVELS_DIR)) files.push_back(entry.path());
    std::sort(files.begin(), files.end());
    for (const auto& file : files) {
        std::ifstream in(file, std::ios::binary);
        texts.emplace_back(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    std::string error;
    const auto builtin = sim::Taxonomy::builtin();
    const auto types = sim::Taxonomy::withLevels(*builtin, texts, error);
    if (!error.empty()) std::printf("level: %s\n", error.c_str());
    CHECK(error.empty());
    CHECK(types->maps().size() == builtin->maps().size() + files.size());
    CHECK(files.size() >= 3);
    for (auto map = static_cast<std::uint32_t>(builtin->maps().size()) + 1; map <= types->maps().size(); ++map) {
        const sim::MapData& level = types->maps()[map - 1];
        const bool street = level.name.rfind("Level ", 0) == 0;  // A to C, which have a river and Ada
        // No spot is unclassified: the landscape under everything covers the whole map.
        const sim::MapThing& base = level.things.front();
        CHECK((*types)[base.type].layer <= (street ? 0 : 2) && base.shape == sim::Shape::Box);
        CHECK(base.half.x * 2 >= level.sizeMetres * 1000 && base.half.y * 2 >= level.sizeMetres * 1000);
        const sim::Nav nav(level, *types);
        CHECK(level.start && !nav.blocked(*level.start));  // nobody begins in the water or a wall
        // A bridge can be walked over, and the water beside it cannot.
        for (const sim::MapThing& thing : level.things) {
            if (!(*types)[thing.type].over) continue;
            const sim::Vec3i a = thing.points.front(), b = thing.points.back();
            const sim::Vec3i middle{(a.x + b.x) / 2, (a.y + b.y) / 2, 0};
            CHECK(nav.paved(middle));
            if (street) CHECK(nav.blocked({middle.x + 6000, middle.y, 0}));
            CHECK(nav.clear(a, b));
        }
        sim::SimConfig config{999, 120, 12345, 500, map};
        config.events = 1;
        sim::Simulation s(config, types);
        CHECK(s.entities().size() == level.cast.size());
        // Nothing walls a door in: from the first door there is a free way to every other.
        const sim::Vec3i from = s.places().empty() ? *level.start : s.places().front().position;
        for (const sim::Place& place : s.places()) {
            sim::Vec3i here = from;
            bool open = true;
            for (const sim::Vec3i& next : nav.path(from, place.position)) {
                // A change of floor is a flight of stairs: a few metres across, not a jump.
                const bool stairs = sim::floorOf(here) != sim::floorOf(next);
                open = open && (stairs ? sim::distance({here.x, here.y, 0}, {next.x, next.y, 0}) < 8'000
                                       : nav.clear(here, next));
                here = next;
            }
            if (!open) std::printf("  walled in: from %d,%d to %d,%d\n", from.x, from.y, place.position.x, place.position.y);
            CHECK(open);
        }
        // Every floor of a level, cellars too, has somewhere to be, and the ways lead there.
        std::vector<int> found(static_cast<std::size_t>(level.floors()), 0);
        for (const sim::Place& place : s.places()) {
            ++found[static_cast<std::size_t>(sim::floorOf(place.position) - level.lowest())];
        }
        for (const int places : found) CHECK(places > 0 || level.cast.size() <= 1);  // nobody there, or only a thing
        CHECK(s.config().seed == level.seed);
        CHECK(s.incidents().size() == static_cast<std::size_t>(std::count_if(level.events.begin(), level.events.end(),
                                                                     [](const sim::LevelEvent& e) { return e.day == 0; })));
        // Every written event has someone in it, or it would show nothing.
        for (const sim::Incident& incident : s.incidents()) {
            std::printf("  event %d: %zu in it\n", static_cast<int>(incident.kind), incident.involved.size());
            CHECK(!incident.involved.empty());
        }
        CHECK(!street || s.nameOf(0) == "Ada");
        CHECK(!street || (s.jobOf(0) && s.jobOf(0)->position == sim::Position::Ceo));
        std::vector<std::uint64_t> seen{s.stateChecksum()};
        while (s.tick() + 1 < s.loopTicks()) {
            s.step();
            seen.push_back(s.stateChecksum());
        }
        // Back and forth, in no particular order.
        for (const std::uint32_t tick : {100u, 2900u, 1500u, 7u, 3500u, 1500u}) {
            s.seekTo(tick);
            CHECK(s.stateChecksum() == seen[tick]);
        }
        s.seekTo(s.loopTicks() - 1);
        for (int loop = 0; loop < 3; ++loop) {
            do s.step();
            while (s.tick() != 0);
        }
        CHECK(s.mismatches() == 0);
        std::printf("%s: %zu in it, loop checksum %016llx\n", level.name.c_str(), s.entities().size(),
                    static_cast<unsigned long long>(*s.lastLoopChecksum()));

        // Three days: the first is the one-day loop again, the later ones have lives and events of their own.
        sim::SimConfig longer = config;
        longer.days = 3;
        sim::Simulation three(longer, types);
        const std::uint32_t day = s.loopTicks();
        CHECK(three.loopTicks() == 3 * day);
        bool sameFirst = true, differs = false;
        for (std::size_t i = 0; i < three.entities().size(); ++i) {
            const auto route = three.routeOf(i), first = s.routeOf(i);
            CHECK(route.back().tick == 3 * day && route.front().position == route.back().position);
            if (three.entities()[i].kind != sim::EntityKind::Npc) continue;
            for (std::size_t w = 0; w < first.size(); ++w) sameFirst = sameFirst && route[w].tick == first[w].tick;
            differs = differs || route.size() != 3 * first.size() - 2;
        }
        bool written = false;  // whether the level says how the later days differ
        for (const sim::CastMember& member : level.cast) written = written || !member.later.empty();
        CHECK(sameFirst && (differs || !written));
        std::size_t later = 0;
        for (const sim::Incident& incident : three.incidents()) {
            if (incident.tick < day) continue;
            ++later;
            CHECK(!incident.involved.empty());
        }
        CHECK(later >= 2 || !written);
        std::vector<std::uint64_t> then{three.stateChecksum()};
        while (three.tick() + 1 < three.loopTicks()) {
            three.step();
            then.push_back(three.stateChecksum());
        }
        for (const std::uint32_t tick : {100u, 7000u, 3700u, 10500u, 3700u}) {
            three.seekTo(tick);
            CHECK(three.stateChecksum() == then[tick]);
        }
        three.seekTo(three.loopTicks() - 1);
        do three.step();
        while (three.tick() != 0);
        CHECK(three.mismatches() == 0);
    }
}

void mapsWork() {
    const auto types = sim::Taxonomy::builtin();
    CHECK(types->maps().size() >= 3);
    std::vector<std::uint32_t> numbers{sim::kRandomMap};
    for (std::uint32_t number = 1; number <= types->maps().size(); ++number) numbers.push_back(number);
    for (const std::uint32_t number : numbers) {
        sim::SimConfig config{300, 60, 1, 200};
        config.map = number;
        sim::Simulation s(config);
        CHECK(s.map() && (number == sim::kRandomMap || s.config().mapSizeMetres == s.map()->sizeMetres));
        CHECK(!s.places().empty());
        const sim::Nav nav(*s.map(), *types);
        const std::int32_t edge = s.config().mapSizeMetres * 1000;
        int inside = 0, points = 0;
        bool ordered = true;
        for (std::size_t i = 0; i < s.entities().size(); ++i) {
            const auto route = s.routeOf(i);
            ordered = ordered && route.front().tick == 0 && route.back().tick == s.loopTicks() &&
                      route.front().position == route.back().position;
            for (std::size_t w = 0; w < route.size(); ++w) {
                const sim::Vec3i p = route[w].position;
                ordered = ordered && p.x >= 0 && p.y >= 0 && p.x <= edge && p.y <= edge &&
                          (w == 0 || route[w].tick > route[w - 1].tick);
                ++points;
                // Indoors is solid ground to the path finder, and where people belong.
                bool indoors = false;
                for (const sim::Room& room : s.rooms()) {
                    indoors = indoors || (std::abs(p.x - room.centre.x) <= room.halfX + 2'000 &&
                                          std::abs(p.y - room.centre.y) <= room.halfY + 2'000);
                }
                inside += !indoors && nav.blocked(p);
            }
        }
        CHECK(ordered);
        CHECK(inside * 200 < points);  // corners may graze a cell now and then
        const auto blast = [&] {
            stepTo(s, 200);
            act(s, {sim::Command::explode(edge / 2, edge / 2, edge / 4)});
            stepTo(s, 900);
        };
        blast();
        const auto first = s.stateChecksum();
        s.seekTo(100);
        stepTo(s, 900);
        CHECK(s.stateChecksum() == first);
        const auto file = std::filesystem::temp_directory_path() / "chrono_map_test.session";
        CHECK(viewer::writeSession(file, viewer::capture(s, {})).has_value());
        std::string error;
        const auto session = viewer::loadSession(file, error);
        CHECK(session.has_value());
        if (session) {
            sim::Simulation again(session->config);
            again.load(session->echoes, session->live, session->loopsCompleted);
            CHECK(again.adoptSnapshots(session->snapshots));
            again.seekTo(session->tick);
            CHECK(again.stateChecksum() == session->checksum);
        }
        std::filesystem::remove(file);
        while (s.loopsCompleted() < 3) s.step();
        CHECK(s.mismatches() == 0);
    }
}

// Same numbers on every machine and build type. If this fails after an intended change
// to routes, rules or hashing, update the value; otherwise determinism is broken.
// Walks you to a spot (metres) as the keys would; false if something holds you back.
bool walkTo(sim::Simulation& s, double x, double y) {
    const auto sign = [](std::int32_t v) { return v > 150 ? 1 : v < -150 ? -1 : 0; };
    std::pair<int, int> sent{9, 9};
    for (int n = 0; n < 600; ++n) {
        const sim::Vec3i at = s.avatars().back().position;
        const std::pair<int, int> move{sign(static_cast<std::int32_t>(x * 1000) - at.x),
                                       sign(static_cast<std::int32_t>(y * 1000) - at.y)};
        if (move != sent) s.queue(sim::Command::move(move.first, move.second));
        sent = move;
        s.step();
        if (move == std::pair{0, 0}) return true;
    }
    return false;
}

void endLoop(sim::Simulation& s) {
    const std::uint32_t loop = s.loopsCompleted();
    s.queue(sim::Command::move(0, 0));
    while (s.loopsCompleted() == loop) s.step();
}

// A loop played forwards, back tick by tick and forwards again comes out the same each time.
void backwardsIsTheSame(sim::Simulation s, const char* what) {
    struct Seen {
        std::uint64_t checksum = 0;
        std::vector<sim::Vec3i> positions;
    };
    const std::uint32_t last = s.loopTicks() - 1;
    const auto see = [&] {
        Seen seen{s.stateChecksum(), {}};
        seen.positions.assign(s.positions().begin(), s.positions().end());
        for (const sim::Avatar& a : s.avatars()) seen.positions.push_back(a.position);
        return seen;
    };
    std::vector<Seen> forwards;
    s.seekTo(0);
    forwards.push_back(see());
    while (s.tick() < last) {
        s.step();
        forwards.push_back(see());
    }
    const auto same = [&](const char* pass) {
        const Seen now = see();
        const Seen& then = forwards[s.tick()];
        if (now.checksum == then.checksum) return true;
        std::size_t i = 0;
        while (i < now.positions.size() && i < then.positions.size() && now.positions[i] == then.positions[i]) ++i;
        std::printf("%s, %s: first differs at tick %u, %s %zu\n", what, pass, s.tick(),
                    i < now.positions.size() ? "at position" : "in a state, not a position; positions", i);
        return false;
    };
    sim::Simulation::Rewind rewind;
    bool back = true, again = true;
    while (back && s.tick() > 0) {
        s.rewindTo(s.tick() - 1, rewind);
        back = same("backwards");
    }
    CHECK(back);
    while (again && s.tick() < last) {
        s.step();
        again = same("forwards again");
    }
    CHECK(again);
}

void rewindingChangesNothing() {
    sim::SimConfig config;
    config.map = 1;
    config.entityCount = 1'000;
    config.loopSeconds = 40;
    sim::Simulation s(config);
    const auto walkAndBlast = [&](int x, int y) {
        s.queue(sim::Command::move(x, y));
        for (int t = 0; t < 120; ++t) s.step();
        const sim::Vec3i at = s.avatars().back().position;
        s.queue(sim::Command::explode(at.x + 6'000, at.y, 12'000));
        s.queue(sim::Command::move(0, 0));
        s.step();
    };
    walkAndBlast(1, 0);
    endLoop(s);  // an Echo
    walkAndBlast(0, 1);
    CHECK(s.echoTracks().size() == 1);
    backwardsIsTheSame(std::move(s), "1,000 entities with an Echo and blasts");
}

// Saves, loads as the window does and holds every tick of the loop to the one saved from.
void savedAndLoadedIsTheSame(sim::Simulation& s, const std::shared_ptr<const sim::Taxonomy>& types, const char* what) {
    const auto file = std::filesystem::temp_directory_path() / "chrono_whole_timeline.session";
    CHECK(viewer::writeSession(file, viewer::capture(s, std::vector<std::uint32_t>(s.entities().size(), 0))).has_value());
    std::string error;
    const auto session = viewer::loadSession(file, error, types);
    std::filesystem::remove(file);
    if (!session) std::printf("%s: did not load: %s\n", what, error.c_str());
    CHECK(session.has_value());
    if (!session) return;
    sim::Simulation again(session->config, types);
    again.load(session->echoes, session->live, session->loopsCompleted);
    again.adoptResolved(session->resolved);
    CHECK(again.resolved().size() == s.resolved().size());
    CHECK(again.adoptSnapshots(session->snapshots));
    again.jumpTowards(session->tick);
    stepTo(again, session->tick);
    CHECK(again.stateChecksum() == s.stateChecksum() && again.loopsCompleted() == s.loopsCompleted() &&
          again.playState().completed == s.playState().completed && again.avatars().size() == s.avatars().size());
    sim::Simulation then = s;
    then.seekTo(0);
    again.seekTo(0);
    while (true) {
        if (then.stateChecksum() != again.stateChecksum()) {
            std::printf("%s: saved and loaded differ at tick %u\n", what, then.tick());
            CHECK(false);
            return;
        }
        if (then.tick() + 1 >= then.loopTicks()) break;
        then.step();
        again.step();
    }
}

// Every tutorial can be finished by its inputs, and not without doing what it teaches.
void tutorialsCanBeFinished() {
    std::vector<std::string> texts;
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::directory_iterator(LEVELS_DIR)) files.push_back(entry.path());
    std::sort(files.begin(), files.end());
    for (const auto& file : files) {
        std::ifstream in(file, std::ios::binary);
        texts.emplace_back(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    std::string error;
    const auto types = sim::Taxonomy::withLevels(*sim::Taxonomy::builtin(), texts, error);
    const auto open = [&](const std::string& button) {
        std::uint32_t map = 1;
        while (map < types->maps().size() && types->maps()[map - 1].button != button) ++map;
        const sim::MapData& level = types->maps()[map - 1];
        sim::SimConfig config;
        config.map = map;
        config.mapSizeMetres = level.sizeMetres;
        config.entityCount = level.entities;
        config.loopSeconds = level.daySeconds;
        config.startX = level.start->x;
        config.startY = level.start->y;
        return sim::Simulation(config, types);
    };
    // Each hint's goal has been met at some point of the run, checked at its end.
    const auto thing = [](const sim::Simulation& s, const std::string& id) {
        const auto& things = s.map()->things;
        for (std::size_t t = 0; t < things.size(); ++t) {
            if (things[t].id == id) return static_cast<int>(t);
        }
        return -1;
    };

    // Autoplay, which the viewer uses too, finishes each one by its inputs, the same every time.
    for (const char* button : {"Tutorial 1", "Tutorial 2", "Tutorial 3"}) {
        std::uint64_t first = 0;
        for (int run = 0; run < 2; ++run) {
            sim::Simulation s = open(button);
            viewer::Autoplay autoplay;
            autoplay.on = true;
            while (!s.playState().completed) {
                const auto next = autoplay.drive(s);
                if (next == viewer::Autoplay::Next::Done) break;
                if (next == viewer::Autoplay::Next::EndLoop) viewer::endLoop(s, 0, [&] { s.step(); });
                s.step();
                if (!s.resolving()) continue;
                if (const auto back = s.tryReturn()) {
                    while (s.tick() < *back) s.step();  // on to where you were
                }
            }
            if (!s.playState().completed) std::printf("%s: stopped at step %zu, tick %u\n", button, autoplay.step, s.tick());
            CHECK(s.playState().completed && s.mismatches() == 0);
            CHECK(s.loopsCompleted() == 1);  // two loops, as meant
            if (run == 0) first = s.stateChecksum();
            CHECK(s.stateChecksum() == first);
            // Going back and forth in time comes out the same.
            const std::uint32_t at = s.tick();
            s.seekTo(30);
            CHECK(!s.playState().completed);
            s.seekTo(at);
            CHECK(s.playState().completed && s.stateChecksum() == first);
            if (run == 1) {
                savedAndLoadedIsTheSame(s, types, button);  // finished
                sim::Simulation half = s;
                half.seekTo(at / 2);
                savedAndLoadedIsTheSame(half, types, button);  // part way back through it
                backwardsIsTheSame(s, button);
            }
        }
    }

    // And not without doing what each one teaches.
    sim::Simulation one = open("Tutorial 1");
    CHECK(one.play() && one.play()->hints.size() == 4 && one.map()->cast.empty());
    CHECK(!walkTo(one, 34, 20) && one.avatars().back().position.x < 28'000);  // the door
    one = open("Tutorial 1");
    CHECK(walkTo(one, 14, 8) && one.pressed(thing(one, "plateA")) && !one.isOpen(thing(one, "door1")));

    sim::Simulation two = open("Tutorial 2");
    CHECK(walkTo(two, 8, 30) && two.isOpen(thing(two, "shutter")));
    CHECK(!walkTo(two, 20, 20) && two.avatars().back().position.x < 14'000);  // it shuts behind you
    two = open("Tutorial 2");
    CHECK(walkTo(two, 8, 30));
    endLoop(two);
    CHECK(walkTo(two, 10, 20) && walkTo(two, 20, 20));
    CHECK(!walkTo(two, 34, 20) && two.avatars().back().position.x < 28'000);  // staff only

    // The third: no block in the first loop; in the second it covers B, keeping the Echo out,
    // which is a rift, made good only by standing on A again.
    sim::Simulation three = open("Tutorial 3");
    const int a = thing(three, "plateA"), b = thing(three, "plateB");
    CHECK(walkTo(three, 13, 27));
    three.queue(sim::Command::pickUp());
    three.step();
    CHECK(three.playState().carrier == sim::kNobody);
    CHECK(walkTo(three, 34, 14) && walkTo(three, 10, 28) && walkTo(three, 34, 14));
    endLoop(three);
    CHECK(walkTo(three, 13, 27));
    three.queue(sim::Command::pickUp());
    three.step();
    CHECK(three.playState().carrier == 1);
    CHECK(walkTo(three, 10, 28));
    three.queue(sim::Command::putDown());
    three.step();
    CHECK(three.placed(b) && !three.isOpen(thing(three, "exitdoor")));
    CHECK(walkTo(three, 10, 24) && !walkTo(three, 10, 28) && !three.pressed(a));  // covered whole
    CHECK(!three.foresee().empty() || !three.rifts().empty());
    // The same loop again, with the Echo kept and the block back where it was.
    three.takeBack(1);
    CHECK(three.tick() == 0 && three.loopsCompleted() == 1 && three.avatars().size() == 2 && !three.placed(b));
    CHECK(walkTo(three, 34, 14));
    three.queue(sim::Command::putDown());
    CHECK(three.playState().carrier == sim::kNobody);

    // Walking into the covered plate yourself is no rift for the Echo that then records it.
    sim::Simulation bumps = open("Tutorial 3");
    CHECK(walkTo(bumps, 34, 14));
    endLoop(bumps);
    CHECK(walkTo(bumps, 13, 27));
    bumps.queue(sim::Command::pickUp());
    bumps.step();
    CHECK(walkTo(bumps, 10, 28));
    bumps.queue(sim::Command::putDown());
    bumps.step();
    CHECK(walkTo(bumps, 10, 24) && !walkTo(bumps, 10, 28));
    endLoop(bumps);
    while (bumps.tick() + 1 < bumps.loopTicks()) bumps.step();
    CHECK(bumps.rifts().empty());

    // Resolved, then rewound past what caused it and done otherwise: the resolving is forgotten
    // with the rest of that future, and the Echo does what it first did.
    sim::Simulation undone = open("Tutorial 3");
    CHECK(walkTo(undone, 34, 14) && walkTo(undone, 10, 28) && walkTo(undone, 34, 14));
    endLoop(undone);
    const sim::Track first = undone.echoTracks()[0];
    CHECK(walkTo(undone, 13, 27));
    undone.queue(sim::Command::pickUp());
    undone.step();
    CHECK(walkTo(undone, 10, 28));
    undone.queue(sim::Command::putDown());
    undone.step();
    sim::RiftWatch watch;
    while (undone.tick() < 900 && watch.update(undone).stage != sim::RiftWatch::Stage::Open) undone.step();
    CHECK(undone.startResolving(watch.state().rift, watch.state().cause, watch.state().opened));
    std::optional<std::uint32_t> back;
    std::pair<int, int> sent{9, 9};
    while (undone.resolving() && undone.tick() < 1700 && !back) {
        const sim::Vec3i p = undone.avatars()[0].position;
        const auto sign = [](std::int32_t v) { return v > 150 ? 1 : v < -150 ? -1 : 0; };
        const std::pair move{sign(34'000 - p.x), sign(14'000 - p.y)};
        if (move != sent) sent = move, undone.queue(sim::Command::move(move.first, move.second));
        undone.step();
        back = undone.tryReturn();
    }
    CHECK(back.has_value());
    while (undone.tick() < back.value_or(0)) undone.step();
    const auto redone = undone.echoTracks()[0].walked;
    CHECK(redone != first.walked);
    // Only looking changes nothing.
    undone.seekTo(5);
    undone.seekTo(back.value_or(0));
    CHECK(undone.echoTracks()[0].walked == redone && undone.rifts().empty());
    // Doing otherwise from early on.
    undone.seekTo(5);
    undone.queue(sim::Command::move(0, 0));
    while (undone.tick() + 1 < undone.loopTicks()) undone.step();
    CHECK(undone.echoTracks()[0].walked == first.walked);
    CHECK(undone.echoTracks()[0].commands.size() == first.commands.size());
    CHECK(undone.rifts().empty());
}

// Killing the one whose body a recording walks through a staff door with is a conflict at the
// door, for the recording of the first loop and of a later one, and for an Echo.
void aBlastIntoARecordingIsAConflict() {
    const std::string level = R"({"name": "Conflict", "size": 40, "seed": 5, "start": [6, 20], "button": "Conflict",
      "daySeconds": 30, "play": {"doors": [{"id": "door", "body": "Guard"}]},
      "things": [{"type": "chamberfloor", "at": [20, 20], "box": [40, 40]},
        {"type": "chamberwall", "line": [[20, 0], [20, 17]], "width": 0.6},
        {"type": "chamberwall", "line": [[20, 23], [20, 40]], "width": 0.6},
        {"type": "labdoor", "line": [[20, 17], [20, 23]], "width": 0.8, "id": "door", "name": "Door"},
        {"type": "roadend", "at": [7, 20], "box": [3, 3], "id": "post", "name": "Post"}],
      "people": [{"name": "Guard", "type": "dummy", "home": "post", "day": [{"at": 0.9, "to": "home"}]}],
      "creatures": [], "objects": [], "events": []})";
    std::string error;
    const auto types = sim::Taxonomy::withLevels(*sim::Taxonomy::builtin(), {level}, error);
    CHECK(error.empty());
    sim::SimConfig config;
    config.map = static_cast<std::uint32_t>(types->maps().size());
    config.mapSizeMetres = 40;
    config.entityCount = 1;
    config.loopSeconds = 30;
    config.startX = 6'000;
    config.startY = 20'000;
    const auto borrowAndCross = [](sim::Simulation& s) {
        s.queue(sim::Command::possess(0));
        s.queue(sim::Command::move(1, 0));
        while (s.tick() < 600) s.step();
    };
    const auto blast = [](sim::Simulation& s) {
        s.seekTo(30);
        s.queue(sim::Command::explode(s.positions()[0].x, s.positions()[0].y, 3'000));
        while (s.tick() < 600 && s.conflict().tick == 0) s.step();
    };
    for (const int loopsBefore : {0, 1}) {
        sim::Simulation s(config, types);
        for (int n = 0; n < loopsBefore; ++n) endLoop(s);
        borrowAndCross(s);
        const sim::Vec3i across = s.avatars().back().position;
        CHECK(across.x > 22'000);
        const std::uint64_t as = s.stateChecksum();
        blast(s);
        CHECK(s.conflict().tick > 30 && s.conflict().walk);
        // It stops there, on this side of the door, and stays.
        const sim::Vec3i stopped = s.avatars().back().position;
        for (int n = 0; n < 90; ++n) s.step();
        CHECK(stopped.x < 20'000 && sim::distance(stopped, s.avatars().back().position) < 500);
        s.undoMeddling();
        CHECK(s.conflict().tick == 0);
        s.seekTo(600);
        CHECK(s.stateChecksum() == as && s.avatars().back().position.x == across.x);
    }
    // An Echo that loses its body cannot walk its way either.
    sim::Simulation s(config, types);
    borrowAndCross(s);
    endLoop(s);
    while (s.tick() < 30) s.step();
    s.queue(sim::Command::explode(s.positions()[0].x, s.positions()[0].y, 3'000));
    while (s.tick() < 600) s.step();
    CHECK(!s.rifts().empty() && s.rifts().front().why == sim::RiftWhy::Blocked && s.conflict().tick == 0);
}

// Where you walk or stand can change an Echo, as a plate opening a door for it does: a rift, to be
// taken back to just before the step. Standing where it changes nothing is not.
void walkingCanOpenARift() {
    const std::string level = R"({"name": "Step", "size": 40, "seed": 5, "start": [10, 20], "button": "Step",
      "daySeconds": 30, "play": {"doors": [{"id": "door", "plates": ["plate"]}]},
      "things": [{"type": "chamberfloor", "at": [20, 20], "box": [40, 40]},
        {"type": "chamberwall", "line": [[20, 0], [20, 17]], "width": 0.6},
        {"type": "chamberwall", "line": [[20, 23], [20, 40]], "width": 0.6},
        {"type": "labdoor", "line": [[20, 17], [20, 23]], "width": 0.8, "id": "door", "name": "Door"},
        {"type": "plate", "at": [10, 28], "box": [2, 2], "id": "plate", "name": "P"}],
      "people": [], "creatures": [], "objects": [], "events": []})";
    std::string error;
    const auto types = sim::Taxonomy::withLevels(*sim::Taxonomy::builtin(), {level}, error);
    CHECK(error.empty());
    sim::SimConfig config;
    config.map = static_cast<std::uint32_t>(types->maps().size());
    config.mapSizeMetres = 40;
    config.entityCount = 1;
    config.loopSeconds = 30;
    config.startX = 10'000;
    config.startY = 20'000;
    sim::Simulation s(config, types);
    s.queue(sim::Command::move(1, 0));  // into the shut door, and it keeps pushing
    while (s.loopsCompleted() == 0) s.step();

    sim::RiftWatch watch;
    const auto play = [&](std::uint32_t to) {
        while (s.tick() < to && watch.update(s).stage != sim::RiftWatch::Stage::Open) s.step();
    };
    // Away from the plate: nothing.
    s.queue(sim::Command::move(-1, 0));
    play(60);
    s.queue(sim::Command::move(0, 0));
    play(600);
    CHECK(watch.state().stage == sim::RiftWatch::Stage::Calm && s.rifts().empty() && !s.endingWouldRift());

    // Onto the plate: the door opens and the Echo walks through.
    s.takeBack(1);
    watch.reset();
    s.queue(sim::Command::move(0, 1));
    play(60);
    s.queue(sim::Command::move(0, 0));
    s.step();
    CHECK(s.endingWouldRift());
    play(600);
    CHECK(watch.state().stage == sim::RiftWatch::Stage::Open && watch.state().walked);
    CHECK(watch.state().rift.why == sim::RiftWhy::Blocked && s.tick() < 600);
    const std::uint32_t cause = watch.state().cause;
    CHECK(cause > 1 && cause < 60);
    s.takeBack(cause);
    s.queue(sim::Command::move(0, 0));
    watch.reset();
    CHECK(s.tick() + 1 == cause);
    play(600);
    CHECK(s.tick() == 600 && s.rifts().empty() && !s.endingWouldRift());
}

// Each tutorial's own solution still gets to the end, and the only rift on the way is the one the
// third is about.
void tutorialsRaiseNoOtherRifts() {
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::directory_iterator(LEVELS_DIR)) files.push_back(entry.path());
    std::sort(files.begin(), files.end());
    std::vector<std::string> texts;
    for (const auto& file : files) {
        std::ifstream in(file, std::ios::binary);
        texts.emplace_back(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    std::string error;
    const auto types = sim::Taxonomy::withLevels(*sim::Taxonomy::builtin(), texts, error);
    for (const std::string button : {"Tutorial 1", "Tutorial 2", "Tutorial 3"}) {
        std::uint32_t map = 1;
        while (map < types->maps().size() && types->maps()[map - 1].button != button) ++map;
        const sim::MapData& level = types->maps()[map - 1];
        sim::SimConfig config;
        config.map = map;
        config.mapSizeMetres = level.sizeMetres;
        config.entityCount = level.entities;
        config.loopSeconds = level.daySeconds;
        config.startX = level.start->x;
        config.startY = level.start->y;
        sim::Simulation s(config, types);
        viewer::Autoplay autoplay;
        autoplay.on = true;
        sim::RiftWatch watch;
        int rifts = 0, walked = 0;
        bool open = false;
        for (int n = 0; n < 20'000 && !s.playState().completed; ++n) {
            const auto next = autoplay.drive(s);
            if (next == viewer::Autoplay::Next::Done) break;
            if (next == viewer::Autoplay::Next::EndLoop) viewer::endLoop(s, 0, [&] { s.step(); });
            s.step();
            if (s.resolving()) {
                if (const auto back = s.tryReturn()) {
                    while (s.tick() < *back) s.step();
                }
            }
            const bool now = watch.update(s).stage == sim::RiftWatch::Stage::Open;
            if (now && !open) ++rifts, walked += watch.state().walked;
            open = now;
        }
        CHECK(s.playState().completed);
        CHECK(rifts == (button == "Tutorial 3" ? 1 : 0) && walked == 0);
    }
}

// The cabin has heights: birds off the ground, and whoever is in the cellar under it.
void cabinHasHeights() {
    std::vector<std::string> texts;
    for (const auto& entry : std::filesystem::directory_iterator(LEVELS_DIR)) {
        std::ifstream in(entry.path(), std::ios::binary);
        texts.emplace_back(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    std::string error;
    const auto types = sim::Taxonomy::withLevels(*sim::Taxonomy::builtin(), texts, error);
    std::uint32_t map = 1;
    while (map < types->maps().size() && types->maps()[map - 1].button != "Cabin") ++map;
    const sim::MapData& level = types->maps()[map - 1];
    sim::SimConfig config;
    config.map = map;
    config.mapSizeMetres = level.sizeMetres;
    config.entityCount = level.entities;
    config.loopSeconds = level.daySeconds;
    sim::Simulation s(config, types);
    const auto find = [&](const std::string& name) {
        std::size_t i = 0;
        while (i + 1 < level.cast.size() && level.cast[i].name != name) ++i;
        return i;
    };
    CHECK(sim::floorOf(s.positions()[find("Uncle Barnaby")]) == -1);
    CHECK(sim::floorOf(s.positions()[find("The coil")]) == -1);
    const std::size_t owl = find("Old Owl");
    CHECK(s.liftOf(owl) >= 5'000 && s.liftOf(owl) <= 9'000 && s.positions()[owl].z == 0);
    CHECK(s.liftOf(find("Bandit")) == 0);
    int different = 0;
    std::set<std::int32_t> seen;
    for (std::size_t i = 0; i < level.cast.size(); ++i) different += seen.insert(s.liftOf(i)).second;
    CHECK(different > 10);
    const std::int32_t was = s.liftOf(owl);
    for (int n = 0; n < 600; ++n) s.step();
    s.seekTo(0);
    CHECK(s.liftOf(owl) == was);
}

// Walls stop the one you steer on every map, and nobody's own way goes through one: walls,
// fences, hedges and water are the things written as lines. (Buildings without an inside are gone
// into as a whole, and a rounded corner may clip a tree.)
void wallsAreSolid() {
    std::vector<std::string> texts;
    for (const auto& entry : std::filesystem::directory_iterator(LEVELS_DIR)) {
        std::ifstream in(entry.path(), std::ios::binary);
        texts.emplace_back(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    std::string error;
    const auto types = sim::Taxonomy::withLevels(*sim::Taxonomy::builtin(), texts, error);
    for (std::uint32_t map = 1; map <= types->maps().size(); ++map) {
        const sim::MapData& level = types->maps()[map - 1];
        sim::SimConfig config;
        config.map = map;
        config.mapSizeMetres = level.sizeMetres;
        config.entityCount = std::max<std::uint32_t>(level.entities, 100);
        config.loopSeconds = level.daySeconds ? level.daySeconds : 120;
        sim::Simulation s(config, types);
        sim::MapData lines = level;
        std::erase_if(lines.things, [](const sim::MapThing& t) { return t.shape != sim::Shape::Line; });
        const sim::Solids walls(lines, *types);
        int through = 0;
        for (std::size_t i = 0; i < s.entities().size(); ++i) {
            if (s.entities()[i].kind != sim::EntityKind::Npc) continue;
            const auto route = s.routeOf(i);
            for (std::size_t w = 1; w < route.size(); ++w) {
                const sim::Vec3i a = route[w - 1].position, b = route[w].position;
                if (a == b || a.z != b.z) continue;
                const int pieces = static_cast<int>(sim::distance(a, b) / 100) + 1;
                for (int n = 0; n <= pieces; ++n) {
                    const sim::Vec3i p{a.x + static_cast<int>(static_cast<std::int64_t>(b.x - a.x) * n / pieces),
                                       a.y + static_cast<int>(static_cast<std::int64_t>(b.y - a.y) * n / pieces), a.z};
                    if (!walls.at(p, 0)) continue;
                    ++through;
                    break;
                }
            }
        }
        CHECK(through == 0);
    }

    // Steered straight at the cabin's west wall, you stop outside it.
    std::uint32_t cabin = 1;
    while (cabin < types->maps().size() && types->maps()[cabin - 1].button != "Cabin") ++cabin;
    sim::SimConfig config;
    config.map = cabin;
    config.mapSizeMetres = types->maps()[cabin - 1].sizeMetres;
    config.entityCount = types->maps()[cabin - 1].entities;
    config.loopSeconds = types->maps()[cabin - 1].daySeconds;
    sim::Simulation s(config, types);
    const auto go = [&](int x, int y, int ticks) {
        s.queue(sim::Command::move(x, y, 200));
        for (int n = 0; n < ticks; ++n) s.step();
    };
    s.queue(sim::Command::place(60'000, 72'000));
    go(1, 0, 60);
    const sim::Vec3i at = s.avatars().back().position;
    CHECK(at.x > 62'000 && at.x < 64'000);
}

void knownChecksum() {
    sim::Simulation s({100, 10, 1, 200});
    stepTo(s, 30);
    act(s, {sim::Command::explode(100'000, 100'000, 80'000), sim::Command::hold(1)});
    stepTo(s, 150);
    act(s, {sim::Command::release(1)});
    stepTo(s, s.loopTicks() - 1);
    s.step();
    const auto got = s.lastLoopChecksum().value_or(0);
    std::printf("reference loop checksum %016llx\n", static_cast<unsigned long long>(got));
    CHECK(got == 0x431b82fda4183ab3ULL);
}

// What was done in one loop is done again by an Echo in every later loop.
void interferenceReplays() {
    sim::Simulation s({1000, 30, 3, 200});
    std::vector<std::uint64_t> recorded;
    playScript(s);
    runLoop(s);  // wraps: the script is now an Echo
    const auto played = s.lastLoopChecksum();
    CHECK(s.echoTracks().size() == 1);

    sim::Simulation again({1000, 30, 3, 200});
    playScript(again);
    while (again.loopsCompleted() == 0) again.step();
    CHECK(again.lastLoopChecksum() == played);

    // Replay loops, with no new input, reproduce the world and the Echo's path.
    for (int loop = 0; loop < 3; ++loop) {
        while (s.loopsCompleted() < static_cast<std::uint32_t>(loop + 2)) s.step();
    }
    CHECK(s.mismatches() == 0);
    CHECK(s.echoTracks().size() == 1);
    stepTo(s, 500);
    CHECK(s.avatars()[0].position == sim::avatarPositionAt(s.config(), s.echoTracks()[0], 500));

    // A second version adds to the first; the next quiet loop repeats both.
    act(s, {sim::Command::explode(50'000, 50'000, 30'000)});
    const std::uint32_t loop = s.loopsCompleted();
    while (s.loopsCompleted() < loop + 3) s.step();
    CHECK(s.echoTracks().size() == 2);
    CHECK(s.mismatches() == 0);
}

void holdAndReturn() {
    sim::Simulation s({400, 60, 5, 200}), plan({400, 60, 5, 200});
    const std::size_t i = findMover(s, sim::EntityKind::Npc);
    const auto id = static_cast<std::uint32_t>(i);
    stepTo(s, 100);
    act(s, {sim::Command::hold(id)});
    const auto where = s.positions()[i];
    stepTo(s, 160);
    CHECK(s.entities()[i].state == sim::EntityState::Held);
    CHECK(s.positions()[i] == where);

    act(s, {sim::Command::release(id)});
    CHECK(s.entities()[i].state == sim::EntityState::Returning);
    const std::uint32_t meet = s.motionOf(i).to.tick;
    CHECK(meet > s.tick() && meet < s.loopTicks());
    stepTo(s, meet);
    stepTo(plan, meet);
    CHECK(s.entities()[i].state == sim::EntityState::Neutral);
    CHECK(s.positions()[i] == plan.positions()[i]);
    stepTo(s, meet + 200);
    stepTo(plan, meet + 200);
    CHECK(s.positions()[i] == plan.positions()[i]);
}

void explosions() {
    sim::Simulation s({2000, 60, 5, 200});
    stepTo(s, 50);
    const std::vector<sim::Vec3i> before(s.positions().begin(), s.positions().end());
    const sim::Vec3i centre{100'000, 100'000, 0};
    act(s, {sim::Command::explode(centre.x, centre.y, 30'000)});
    bool onlyInside = true;
    int hit = 0;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        const bool inside = sim::distance(centre, before[i]) <= 30'000 && !s.types()[s.entities()[i].type].fixed;
        hit += inside;
        onlyInside = onlyInside && (s.entities()[i].state == sim::EntityState::Knocked) == inside;
    }
    CHECK(onlyInside);
    CHECK(hit > 50);
    stepTo(s, 50 + sim::kKnockTicks + sim::kStunTicks + sim::kTicksPerSecond + 2);
    bool asExpected = true;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        if (sim::distance(centre, before[i]) > 30'000 || s.types()[s.entities()[i].type].fixed) continue;
        const auto kind = s.entities()[i].kind;
        const bool object = kind == sim::EntityKind::StaticObject || kind == sim::EntityKind::MovingObject;
        const auto state = s.entities()[i].state;
        const auto condition = s.entities()[i].condition;
        if (object) asExpected = asExpected && state == sim::EntityState::Displaced &&
                                 condition == sim::Condition::Healthy;
        else if (condition == sim::Condition::Dead) asExpected = asExpected && state == sim::EntityState::Displaced;
        else if (condition == sim::Condition::Injured)
            asExpected = asExpected && (state == sim::EntityState::SeekingCare || state == sim::EntityState::Resting);
        else asExpected = asExpected && (state == sim::EntityState::Returning || state == sim::EntityState::Neutral);
    }
    CHECK(asExpected);
}

// Rewinding and playing on gives exactly what happened the first time.
void rewindReplays() {
    const sim::SimConfig config{1000, 30, 3, 200};
    sim::Simulation s(config);
    playScript(s);
    runLoop(s);  // one Echo exists
    while (s.tick() != 0) s.step();
    playScript(s);
    std::vector<std::uint64_t> states(s.loopTicks(), 0);
    sim::Simulation reference = s;  // carries on without ever rewinding
    for (std::uint32_t t = reference.tick() + 1; t < reference.loopTicks(); ++t) {
        reference.step();
        states[t] = reference.stateChecksum();
    }

    bool same = true;
    stepTo(s, 800);
    for (const std::uint32_t target : {799u, 700u, 450u, 201u, 150u, 149u, 21u, 1u, 0u}) {
        s.seekTo(target);
        same = same && s.tick() == target;
        stepTo(s, 800);
        same = same && s.stateChecksum() == states[800];
    }
    CHECK(same);
    stepTo(s, s.loopTicks() - 1);
    CHECK(s.stateChecksum() == states[s.loopTicks() - 1]);
    s.step();
    reference.step();
    CHECK(s.lastLoopChecksum() == reference.lastLoopChecksum());
    CHECK(s.mismatches() == 0);
}

// New input after a rewind rewrites the live log only; finished tracks stay as recorded,
// so a redone stretch can be compared with the original and rejoin it.
void redoAndSync() {
    sim::Simulation s({50, 30, 1, 200});
    stepTo(s, 10);
    act(s, {sim::Command::move(1, 0)});
    stepTo(s, 400);
    act(s, {sim::Command::move(0, 0)});
    stepTo(s, 500);
    s.seekTo(100);
    act(s, {sim::Command::move(0, 1)});
    CHECK(s.liveTrack().commands.size() == 2);
    while (s.loopsCompleted() == 0) s.step();

    const sim::Track original = s.echoTracks()[0];
    sim::Track redo = original;  // walk around an obstacle, then sprint-free detour of equal length
    redo.commands = {original.commands[0]};
    const auto add = [&](std::uint32_t tick, int x, int y) {
        auto command = sim::Command::move(x, y);
        command.tick = tick;
        redo.commands.push_back(command);
    };
    add(20, 0, -1);
    add(30, 0, 1);
    add(40, 1, 0);
    add(original.commands[1].tick, original.commands[1].moveX, original.commands[1].moveY);
    const auto& config = s.config();
    CHECK(sim::avatarPositionAt(config, redo, 35) != sim::avatarPositionAt(config, original, 35));
    // 20 ticks were spent going up and down, so the redo trails the original by 20 ticks.
    CHECK(sim::avatarPositionAt(config, redo, 90).y == sim::avatarPositionAt(config, original, 90).y);
    CHECK(sim::avatarPositionAt(config, redo, 90).x ==
          sim::avatarPositionAt(config, original, 90).x - 20 * sim::kPlayerStep);
}

void injuryAndDeath() {
    sim::Simulation s({3000, 120, 5, 200});
    stepTo(s, 50);
    const std::vector<sim::Vec3i> before(s.positions().begin(), s.positions().end());
    const sim::Vec3i centre{100'000, 100'000, 0};
    constexpr std::int64_t kRadius = 30'000;
    act(s, {sim::Command::explode(centre.x, centre.y, kRadius)});

    bool severity = true, reactions = true;
    int dead = 0, injured = 0, calling = 0, mourning = 0;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        const auto& e = s.entities()[i];
        const bool living = e.kind == sim::EntityKind::Npc || e.kind == sim::EntityKind::Creature;
        const auto away = sim::distance(centre, before[i]);
        const auto expected = !living || away > kRadius        ? sim::Condition::Healthy
                              : away * 3 <= kRadius            ? sim::Condition::Dead
                              : away * 3 <= kRadius * 2        ? sim::Condition::Injured
                                                               : sim::Condition::Healthy;
        severity = severity && e.condition == expected;
        dead += e.condition == sim::Condition::Dead;
        injured += e.condition == sim::Condition::Injured;
        const bool phones = e.state == sim::EntityState::CallingAmbulance || e.state == sim::EntityState::CallingFriend;
        calling += phones;
        mourning += e.state == sim::EntityState::GoingHome;
        reactions = reactions && (!phones || (e.kind == sim::EntityKind::Npc && away > kRadius &&
                                              away <= kRadius + sim::kWitnessReach + 100));
    }
    CHECK(severity);
    CHECK(reactions);
    CHECK(dead > 10 && injured > 10 && calling > 10 && mourning > 5);

    // Friends know each other.
    bool mutual = true;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        for (const auto other : s.friendsOf(i)) {
            if (other == sim::kNoFriend) continue;
            const auto& back = s.friendsOf(other);
            mutual = mutual && (back[0] == i || back[1] == i) && s.entities()[other].kind == sim::EntityKind::Npc;
        }
    }
    CHECK(mutual);

    // Late in the loop the injured have reached home, a clinic or the hospital; the dead
    // have not moved since landing and cannot be held.
    stepTo(s, 100);
    std::size_t body = 0;
    while (s.entities()[body].condition != sim::Condition::Dead) ++body;
    const auto lying = s.positions()[body];
    act(s, {sim::Command::hold(static_cast<std::uint32_t>(body))});
    CHECK(s.entities()[body].state == sim::EntityState::Displaced);
    stepTo(s, s.loopTicks() - 1);
    CHECK(s.positions()[body] == lying);
    bool arrived = true;
    int atPlace = 0;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        const auto& e = s.entities()[i];
        if (e.condition != sim::Condition::Injured) continue;
        bool there = s.positions()[i] == s.routeOf(i).front().position;
        for (const auto& place : s.places()) {
            if (s.positions()[i] == place.position) there = true, ++atPlace;
        }
        arrived = arrived && (e.state != sim::EntityState::Resting || there);
    }
    CHECK(arrived);
    CHECK(atPlace > 0);

    // A new loop starts healthy until the Echo's explosion happens again.
    s.step();
    for (const auto& e : s.entities()) {
        if (e.condition != sim::Condition::Healthy) { CHECK(false); break; }
    }
    while (s.loopsCompleted() < 3) s.step();
    CHECK(s.mismatches() == 0);
}

// A faster player is recorded as such, so the Echo walks the same path.
void playerSpeed() {
    sim::Simulation s({10, 10, 1, 200});
    stepTo(s, 10);
    act(s, {sim::Command::move(1, 0, 200)});
    stepTo(s, 20);
    CHECK(s.avatars().back().position.x == sim::spawnPoint(s.config()).x + 10 * 200);
    while (s.loopsCompleted() < 3) s.step();
    CHECK(s.mismatches() == 0);
    CHECK(sim::avatarPositionAt(s.config(), s.echoTracks()[0], 20).x == sim::spawnPoint(s.config()).x + 10 * 200);
}

// Sprinting is a change of speed in the log, also in the middle of a walk.
void sprintReplays() {
    sim::Simulation s({10, 10, 1, 200});
    stepTo(s, 10);
    act(s, {sim::Command::move(1, 0, 133)});
    stepTo(s, 20);
    act(s, {sim::Command::move(1, 0, 266)});
    stepTo(s, 30);
    act(s, {sim::Command::move(1, 0, 133)});
    stepTo(s, 40);
    const auto walked = s.avatars().back().position;
    CHECK(walked.x == sim::spawnPoint(s.config()).x + 20 * 133 + 10 * 266);
    while (s.loopsCompleted() < 3) s.step();
    CHECK(s.mismatches() == 0);
    stepTo(s, 40);
    CHECK(s.avatars()[0].position == walked);
    CHECK(sim::avatarPositionAt(s.config(), s.echoTracks()[0], 40) == walked);
    // Double the fastest slider speed is accepted in full.
    CHECK(sim::kMaxPlayerStep >= 2 * (150 * 100 / static_cast<int>(sim::kTicksPerSecond)));
}

// Most NPCs cover a good part of the map in a loop.
void npcsTravelFar() {
    const sim::Simulation s({1000, 60, 1, 200});
    int npcs = 0, far = 0;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        if (s.entities()[i].kind != sim::EntityKind::Npc) continue;
        ++npcs;
        const auto route = s.routeOf(i);
        std::int64_t walked = 0;
        for (std::size_t w = 1; w < route.size(); ++w) walked += sim::distance(route[w - 1].position, route[w].position);
        if (walked >= 50'000) ++far;
    }
    CHECK(far * 100 >= npcs * 70);
}

// Every scripted scenario plays, repeats without mismatches, and does what it says.
void scenariosRun() {
    // Also on the small map the owner tests with.
    for (const sim::SimConfig config : {sim::SimConfig{1000, 60, 1, 200}, sim::SimConfig{50, 60, 1, 50}}) {
        for (int id = 0; id < viewer::kScenarioCount; ++id) {
            sim::Simulation s(config);
            const viewer::Scenario scenario = viewer::buildScenario(id, s);
            CHECK(scenario.echoes.size() == 2);
            s.load(scenario.echoes, {}, 2);
            viewer::ScenarioRunner runner;
            runner.start(s, scenario.commands);
            bool injured = false, goingHome = false, seeking = false;
            const auto advance = [&] {
                runner.beforeStep(s);
                s.step();
            };
            for (std::uint32_t t = 1; t < s.loopTicks(); ++t) {
                advance();
                for (const sim::Entity& e : s.entities()) injured |= e.condition != sim::Condition::Healthy;
                if (!scenario.focus) continue;
                const auto state = s.entities()[*scenario.focus].state;
                goingHome |= state == sim::EntityState::GoingHome;
                seeking |= state == sim::EntityState::SeekingCare;
            }
            CHECK(injured || config.entityCount < 1000);
            if (id == 1) CHECK(seeking);
            if (id == 2) CHECK(goingHome);
            if (id == 4) CHECK(scenario.commands.size() == 7);

            // Rewinding part of the way and coming back gives the same state.
            const std::uint64_t end = s.stateChecksum();
            s.seekTo(s.loopTicks() / 3);
            while (s.tick() < s.loopTicks() - 1) advance();
            CHECK(s.stateChecksum() == end);

            advance();
            runLoop(s);
            CHECK(s.echoTracks().size() >= 2);
            CHECK(s.mismatches() == 0);
        }
    }
}

// A saved session read back and replayed gives the same world.
void sessionsRoundTrip() {
    const auto file = std::filesystem::temp_directory_path() / "chrono_session_test.bin";
    sim::Simulation s({300, 20, 5, 200});
    const std::int32_t middle = s.config().mapSizeMetres * 500;
    s.queue(sim::Command::move(1, 0));
    for (std::uint32_t t = 0; t < s.loopTicks(); ++t) s.step();  // one Echo
    s.queue(sim::Command::explode(middle, middle, 40'000));
    for (int t = 0; t < 400; ++t) s.step();

    const auto size = viewer::writeSession(file, viewer::capture(s, std::vector<std::uint32_t>(s.entities().size(), 7)));
    CHECK(size.has_value());
    std::string error;
    const auto session = viewer::loadSession(file, error);
    CHECK(session.has_value());
    if (!session) return;
    CHECK(session->tick == s.tick() && session->loopsCompleted == 1 && session->echoes.size() == 1);
    CHECK(session->checksum == s.stateChecksum());

    sim::Simulation again(session->config);
    again.load(session->echoes, session->live, session->loopsCompleted);
    stepTo(again, session->tick);
    CHECK(again.stateChecksum() == session->checksum);
    CHECK(session->affected.size() == s.entities().size() && session->affected.front() == 7);
    CHECK(session->version == CHRONO_VERSION);

    // The saved snapshots skip straight there, without replaying from the start.
    sim::Simulation skipped(session->config);
    skipped.load(session->echoes, session->live, session->loopsCompleted);
    CHECK(session->snapshots.size() == 2 && skipped.adoptSnapshots(session->snapshots));
    skipped.jumpTowards(session->tick);
    CHECK(skipped.tick() == 2 * sim::kSnapshotInterval);
    skipped.seekTo(session->tick);
    CHECK(skipped.stateChecksum() == session->checksum);

    // A cut-off file is refused.
    std::filesystem::resize_file(file, *size / 2);
    CHECK(!viewer::loadSession(file, error).has_value());
    std::filesystem::remove(file);
}

// Skipping back and forth lands on the same state; new input drops the old future.
void snapshotsStayUntilTheFutureChanges() {
    sim::Simulation s({300, 40, 5, 200});
    const std::int32_t middle = s.config().mapSizeMetres * 500;
    s.queue(sim::Command::explode(middle, middle, 60'000));
    stepTo(s, 700);
    const auto late = s.stateChecksum();
    s.seekTo(200);
    CHECK(s.snapshotCount() == 4);
    s.jumpTowards(700);
    CHECK(s.tick() == 600);
    s.seekTo(700);
    CHECK(s.stateChecksum() == late && s.snapshotCount() == 4);

    s.seekTo(200);
    s.queue(sim::Command::explode(middle, middle, 100'000));
    s.step();
    CHECK(s.snapshotCount() == 1);
    stepTo(s, 700);
    const auto changed = s.stateChecksum();
    s.seekTo(100);
    s.seekTo(700);
    CHECK(s.stateChecksum() == changed && changed != late);
}

// Several loops of the same inputs, played straight and played while skipping around, end
// every loop in the same state.
void skippingAroundChangesNothing() {
    const sim::SimConfig config{500, 30, 9, 100};
    sim::Simulation straight(config), skipping(config);
    sim::Random random(3);
    for (std::uint32_t loop = 0; loop < 6; ++loop) {
        std::vector<std::pair<std::uint32_t, sim::Command>> script;
        for (std::uint32_t tick = 10; tick < 880; tick += static_cast<std::uint32_t>(random.between(30, 120))) {
            script.emplace_back(tick, random.between(0, 3) == 0
                                          ? sim::Command::explode(random.between(0, 100'000),
                                                                  random.between(0, 100'000), 15'000)
                                          : sim::Command::move(random.between(-1, 1), random.between(-1, 1)));
        }
        const auto play = [&](sim::Simulation& s, bool skip) {
            std::size_t next = 0;
            while (s.tick() < s.loopTicks() - 1) {
                if (next < script.size() && s.tick() == script[next].first) s.queue(script[next++].second);
                s.step();
                // After each input, look back and return: the recording must carry on as before.
                if (skip && s.tick() % 97 == 0) {
                    const std::uint32_t now = s.tick();
                    s.seekTo(static_cast<std::uint32_t>(random.between(0, static_cast<std::int32_t>(now))));
                    s.seekTo(now);
                }
            }
            const std::uint64_t state = s.stateChecksum();
            s.step();
            return state;
        };
        // The skipping run draws its skips from the same generator, after the script.
        CHECK(play(straight, false) == play(skipping, true));
    }
    CHECK(straight.mismatches() == 0 && skipping.mismatches() == 0);
    CHECK(straight.lastLoopChecksum() == skipping.lastLoopChecksum());
}

// More entities leave what was already there as it was; so does a longer loop when the world
// is the stress routine. A daily routine is scaled to the loop, but people keep their homes.
void worldsGrowWithoutChanging() {
    const sim::SimConfig base{100, 60, 3, 200, 0, sim::kStressRoutine};
    sim::SimConfig more = base, slower = base;
    more.entityCount = 200;
    slower.loopSeconds = 150;
    const sim::Simulation small(base), crowded(more), longer(slower);
    const sim::Simulation day({100, 60, 3, 200}), longDay({100, 600, 3, 200});
    bool sameHomes = true;
    for (std::size_t i = 0; i < 100; ++i) {
        if (day.entities()[i].kind != sim::EntityKind::Npc) continue;
        sameHomes = sameHomes && day.routeOf(i).front().position == longDay.routeOf(i).front().position;
    }
    CHECK(sameHomes);
    bool samePeople = true, sameStart = true;
    for (std::size_t i = 0; i < 100; ++i) {
        const auto a = small.routeOf(i), b = crowded.routeOf(i), c = longer.routeOf(i);
        samePeople = samePeople && a.size() == b.size();
        for (std::size_t w = 0; samePeople && w < a.size(); ++w) {
            samePeople = a[w].tick == b[w].tick && a[w].position == b[w].position;
        }
        // Standing things are one long segment, so compare where they are, second by second.
        for (std::uint32_t tick = 0; sameStart && tick <= small.loopTicks(); tick += 30) {
            if (small.entities()[i].kind == sim::EntityKind::MovingObject) break;
            sameStart = viewer::plannedAt(small, i, tick) == viewer::plannedAt(longer, i, tick);
        }
    }
    CHECK(samePeople);
    CHECK(sameStart);
}

// Changing the count or the length mid-loop gives the world as if it had always been so.
void reshapingReplays() {
    const auto play = [](sim::Simulation& s) {
        stepTo(s, 5);
        act(s, {sim::Command::move(1, 0), sim::Command::hold(3)});
        while (s.loopsCompleted() == 0) s.step();
        stepTo(s, 100);
        act(s, {sim::Command::explode(100'000, 100'000, 30'000), sim::Command::move(0, 1)});
        stepTo(s, 200);
    };
    sim::Simulation before({100, 20, 1, 200});
    play(before);
    for (const sim::SimConfig config : {sim::SimConfig{400, 20, 1, 200}, sim::SimConfig{100, 40, 1, 200},
                                        sim::SimConfig{2, 20, 1, 200}, sim::SimConfig{100, 5, 1, 200}}) {
        sim::Simulation after(config);
        const std::uint32_t target = viewer::moveRecords(before, after);
        stepTo(after, target);
        CHECK(after.echoTracks().size() == 1 && after.tick() == target);
        const std::uint64_t state = after.stateChecksum();
        after.seekTo(target / 2);
        stepTo(after, target);
        CHECK(after.stateChecksum() == state);
        while (after.loopsCompleted() == 1) after.step();
        runLoop(after);
        CHECK(after.mismatches() == 0);
    }
    // There and back again is where it started.
    sim::Simulation bigger({400, 40, 1, 200}), back({100, 20, 1, 200});
    stepTo(bigger, viewer::moveRecords(before, bigger));
    stepTo(back, viewer::moveRecords(bigger, back));
    CHECK(back.stateChecksum() == before.stateChecksum());
}

// An Echo from a shorter loop stops where its recording ends.
void shortEchoesStandStill() {
    sim::Simulation s({10, 5, 1, 200});
    s.queue(sim::Command::move(1, 0));
    runLoop(s);
    sim::Simulation longer({10, 10, 1, 200});
    stepTo(longer, viewer::moveRecords(s, longer));
    stepTo(longer, 150);
    const auto end = longer.avatars().front().position;
    stepTo(longer, 250);
    CHECK(longer.avatars().front().position == end);
    CHECK(sim::trackPath(longer.config(), longer.echoTracks().front(), 250, 5).back() == end);
}

void echoPathFollowsTheEcho() {
    sim::Simulation s({10, 10, 1, 200});
    stepTo(s, 10);
    act(s, {sim::Command::move(1, 0)});
    stepTo(s, 100);
    const auto live = s.avatars().back().position;
    const auto path = sim::trackPath(s.config(), s.liveTrack(), 100, 5);
    CHECK(path.size() == 21);
    CHECK(path.front() == sim::spawnPoint(s.config()));
    CHECK(path.back() == live);
}

void entityCountKeepsRoutes() {
    const sim::Simulation few({10, 60, 9, 200}), many({200, 60, 9, 200});
    bool same = true;
    for (std::size_t i = 0; i < 10; ++i) {
        const auto a = few.routeOf(i), b = many.routeOf(i);
        same = same && a.size() == b.size();
        for (std::size_t w = 0; same && w < a.size(); ++w) same = a[w].tick == b[w].tick && a[w].position == b[w].position;
    }
    CHECK(same);
}

void settingsAndCrashRecovery() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "chronography_sim_tests";
    fs::remove_all(dir);
    fs::create_directories(dir);
    const fs::path file = dir / "settings.json", markerFile = dir / "running.marker";

    const viewer::Settings defaults;
    viewer::Settings changed;
    changed.sim = {12'345, 90, 42, 300};
    changed.dotRadiusPixels = 5;
    changed.vsync = false;
    changed.speed = 8;
    changed.playerSpeed = 75;
    CHECK(viewer::saveSettings(file, changed));
    CHECK(viewer::saveSettings(file, changed));  // overwriting an existing file works
    CHECK(viewer::loadSettings(file) == changed);

    viewer::RunMarker first(markerFile);
    CHECK(!first.previousRunCrashed());
    CHECK(viewer::startupSettings(file, defaults, first.previousRunCrashed()) == changed);
    viewer::RunMarker second(markerFile);  // first never marked a clean exit
    CHECK(second.previousRunCrashed());
    CHECK(viewer::startupSettings(file, defaults, second.previousRunCrashed()) == defaults);
    CHECK(viewer::loadSettings(file) == defaults);
    second.markCleanExit();
    CHECK(!fs::exists(markerFile));

    // After a crash the path checkboxes stay as they were, everything else is the default.
    viewer::Settings ticked = changed;
    ticked.allPaths = ticked.creaturePaths = ticked.movingPaths = ticked.echoPaths = true;
    CHECK(viewer::saveSettings(file, ticked));
    viewer::Settings expected = defaults;
    expected.allPaths = expected.creaturePaths = expected.movingPaths = expected.echoPaths = true;
    CHECK(viewer::startupSettings(file, defaults, true) == expected);
    CHECK(viewer::loadSettings(file) == expected);

    std::ofstream(file) << "{ not json";
    CHECK(viewer::loadSettings(file) == defaults);
    std::ofstream(file) << R"({"entityCount": 99999999999, "loopSeconds": -5, "seed": "x", "dotRadiusPixels": 500})";
    const viewer::Settings odd = viewer::loadSettings(file);
    CHECK(odd.sim.entityCount == sim::kMaxEntities);
    CHECK(odd.sim.loopSeconds == sim::kMinLoopSeconds);
    CHECK(odd.sim.seed == defaults.sim.seed);
    CHECK(odd.dotRadiusPixels == 12);
    fs::remove_all(dir);
}

void picking() {
    const std::vector<sim::Vec3i> positions = {{0, 0, 0}, {1000, 0, 0}, {5000, 5000, 0}};
    CHECK(viewer::pickEntity(positions, 900, 0, 500) == 1u);
    CHECK(viewer::pickEntity(positions, 100, 100, 500) == 0u);
    CHECK(!viewer::pickEntity(positions, 3000, 3000, 500));
}

}  // namespace

// Detours are a record of the ways walked off plan: the same however the moment is reached.
void detoursAreRecorded() {
    sim::SimConfig config{200, 60, 1, 200};
    sim::Simulation s(config);
    while (s.tick() < 60) s.step();
    for (std::size_t i = 0; i < s.entities().size(); ++i) CHECK(s.trailOf(i).empty());
    s.queue(sim::Command::explode(100'000, 100'000, 40'000));
    while (s.tick() + 1 < s.loopTicks()) s.step();
    const auto all = [&] {
        std::uint64_t hash = 0;
        std::size_t points = 0;
        for (std::size_t i = 0; i < s.entities().size(); ++i) {
            for (const auto& p : s.trailOf(i)) {
                ++points;
                hash = hash * 31 + p.tick + static_cast<std::uint64_t>(p.at.x) * 7 + static_cast<std::uint64_t>(p.at.y);
            }
        }
        return std::pair{points, hash};
    };
    const auto played = all();
    CHECK(played.first > 0);
    s.seekTo(100);
    CHECK(all() == played);  // looking back keeps it
    while (s.tick() + 1 < s.loopTicks()) s.step();
    CHECK(all() == played);
    s.seekTo(30);
    s.queue(sim::Command::explode(1'000, 1'000, 100));  // new input: what came after is gone
    s.step();
    CHECK(all().first == 0);
}

// Over several days people get over things: the hurt are off a day and come back, the
// dead stay dead, and all of it the same however the moment is reached.
void plansChange() {
    sim::SimConfig config{300, 60, 1, 200};
    config.days = 3;
    sim::Simulation s(config);
    const std::uint32_t day = s.loopTicks() / 3;
    while (s.tick() < 400) s.step();
    s.queue(sim::Command::explode(100'000, 100'000, 60'000));
    s.step();
    s.step();
    std::size_t hurt = 0, died = 0;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        hurt += s.entities()[i].condition == sim::Condition::Injured;
        died += s.entities()[i].condition == sim::Condition::Dead;
    }
    CHECK(hurt > 0 && died > 0);
    std::vector<std::uint64_t> seen(401 + 2, 0);
    while (s.tick() + 1 < s.loopTicks()) {
        s.step();
        seen.resize(s.tick() + 1);
        seen.back() = s.stateChecksum();
    }
    std::size_t stillHurt = 0, stillDead = 0, hurtChanges = 0, back = 0;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        stillHurt += s.entities()[i].condition == sim::Condition::Injured;
        stillDead += s.entities()[i].condition == sim::Condition::Dead;
        for (const auto& change : s.changesOf(i)) {
            CHECK(change.from < change.until);
            if (change.why != sim::Simulation::Upset::Hurt) continue;
            ++hurtChanges;
            back += change.over && change.until >= 2 * day;
        }
    }
    CHECK(stillHurt == 0 && stillDead == died);
    CHECK(hurtChanges > 0 && back > 0);
    for (const std::uint32_t tick : {500u, day + 100, 2 * day + 50, 2 * day + 700, day - 1}) {
        s.seekTo(tick);
        CHECK(s.stateChecksum() == seen[tick]);
    }
}

int main() {
    detoursAreRecorded();
    plansChange();
    routesAreWellFormed();
    quietLoopsRepeat();
    knownChecksum();
    typesInherit();
    activitiesAndMoods();
    pathsGoRound();
    mapsWork();
    incidentsWork();
    comersWork();
    jobsWork();
    interiorsWork();
    buildingsStandApart();
    levelsWork();
    floorsWork();
    riftsWork();
    resolvingWorks();
    obstaclesWork();
    possessionWorks();
    tutorialsCanBeFinished();
    walkingCanOpenARift();
    tutorialsRaiseNoOtherRifts();
    cabinHasHeights();
    aBlastIntoARecordingIsAConflict();
    rewindingChangesNothing();
    rewindingChangesNothing();
    wallsAreSolid();
    rocksAreWalkedRound();
    for (const std::uint32_t map : {0u, 5u, 7u, 11u}) nobodyWalksIntoRocks(map);
    inspectionWorks();
    interferenceReplays();
    holdAndReturn();
    explosions();
    rewindReplays();
    injuryAndDeath();
    playerSpeed();
    sprintReplays();
    npcsTravelFar();
    scenariosRun();
    sessionsRoundTrip();
    snapshotsStayUntilTheFutureChanges();
    skippingAroundChangesNothing();
    worldsGrowWithoutChanging();
    reshapingReplays();
    shortEchoesStandStill();
    echoPathFollowsTheEcho();
    redoAndSync();
    entityCountKeepsRoutes();
    settingsAndCrashRecovery();
    picking();
    std::printf(failures == 0 ? "All tests passed\n" : "%d checks failed\n", failures);
    return failures == 0 ? 0 : 1;
}
