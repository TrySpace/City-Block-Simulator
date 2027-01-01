// Determinism and behaviour tests. Runs without a window; exit code 0 means all passed.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <vector>

#include "pick.h"
#include "reshape.h"
#include "scenarios.h"
#include "session.h"
#include "settings.h"
#include "sim/routes.h"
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
                ok = p.x >= 0 && p.x <= 200'000 && p.y >= 0 && p.y <= 200'000 && p.z == 0 &&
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

// Same numbers on every machine and build type. If this fails after an intended change
// to routes, rules or hashing, update the value; otherwise determinism is broken.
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
    CHECK(got == 0x7264aa948b367887ULL);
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
        const bool inside = sim::distance(centre, before[i]) <= 30'000;
        hit += inside;
        onlyInside = onlyInside && (s.entities()[i].state == sim::EntityState::Knocked) == inside;
    }
    CHECK(onlyInside);
    CHECK(hit > 50);
    stepTo(s, 50 + sim::kKnockTicks + sim::kStunTicks + 2);
    bool asExpected = true;
    for (std::size_t i = 0; i < s.entities().size(); ++i) {
        if (sim::distance(centre, before[i]) > 30'000) continue;
        const auto kind = s.entities()[i].kind;
        const bool object = kind == sim::EntityKind::StaticObject || kind == sim::EntityKind::RollingObject;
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

// More entities or a longer loop leave what was already there as it was.
void worldsGrowWithoutChanging() {
    const sim::Simulation small({100, 60, 3, 200}), crowded({200, 60, 3, 200}), longer({100, 150, 3, 200});
    bool samePeople = true, sameStart = true;
    for (std::size_t i = 0; i < 100; ++i) {
        const auto a = small.routeOf(i), b = crowded.routeOf(i), c = longer.routeOf(i);
        samePeople = samePeople && a.size() == b.size();
        for (std::size_t w = 0; samePeople && w < a.size(); ++w) {
            samePeople = a[w].tick == b[w].tick && a[w].position == b[w].position;
        }
        // Standing things are one long segment, so compare where they are, second by second.
        for (std::uint32_t tick = 0; sameStart && tick <= small.loopTicks(); tick += 30) {
            if (small.entities()[i].kind == sim::EntityKind::RollingObject) break;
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

int main() {
    routesAreWellFormed();
    quietLoopsRepeat();
    knownChecksum();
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
