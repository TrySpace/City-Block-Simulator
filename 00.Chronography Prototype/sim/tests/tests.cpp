// Determinism and behaviour tests. Runs without a window; exit code 0 means all passed.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <vector>

#include "pick.h"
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
// ticks and stays on the map.
void routesAreWellFormed() {
    for (const std::uint32_t seconds : {1u, 2u, 60u, 600u}) {
        const sim::Simulation s({500, seconds, 7, 200});
        bool ok = true;
        for (std::size_t i = 0; i < s.entities().size(); ++i) {
            const auto route = s.routeOf(i);
            ok = ok && route.size() >= 2 && route.front().tick == 0 && route.back().tick == s.loopTicks() &&
                 route.front().position == route.back().position;
            for (std::size_t w = 0; ok && w < route.size(); ++w) {
                const auto& p = route[w].position;
                ok = p.x >= 0 && p.x <= 200'000 && p.y >= 0 && p.y <= 200'000 && p.z == 0 &&
                     (w == 0 || route[w].tick > route[w - 1].tick);
            }
        }
        CHECK(ok);
    }
}

void loopsRepeatExactly() {
    sim::Simulation a({1000, 60, 1, 200}), b({1000, 60, 1, 200});
    const auto start = a.stateChecksum();
    runLoop(a);
    CHECK(a.tick() == 0);
    CHECK(a.stateChecksum() == start);
    for (int i = 0; i < 4; ++i) runLoop(a);
    runLoop(b);
    CHECK(a.loopsCompleted() == 5);
    CHECK(a.mismatchedLoops() == 0);
    CHECK(a.firstLoopChecksum() == a.lastLoopChecksum());
    CHECK(a.firstLoopChecksum() == b.firstLoopChecksum());

    sim::Simulation other({1000, 60, 2, 200});
    runLoop(other);
    CHECK(other.firstLoopChecksum() != a.firstLoopChecksum());
}

// Same numbers on every machine and build type. If this fails after an intended change
// to routes or hashing, update the value; if nothing changed, determinism is broken.
void knownChecksum() {
    sim::Simulation s({100, 10, 1, 200});
    runLoop(s);
    const auto got = s.firstLoopChecksum().value_or(0);
    std::printf("reference loop checksum %016llx\n", static_cast<unsigned long long>(got));
    CHECK(got == 0x381a983aeb019c4aULL);
}

void seekingEqualsStepping() {
    const sim::SimConfig config{1000, 20, 3, 200};
    sim::Simulation stepped(config), sought(config);
    bool same = true;
    for (std::uint32_t t = 1; t < stepped.loopTicks(); ++t) {
        stepped.step();
        if (t % 37 == 0 || t == stepped.loopTicks() - 1) {
            sought.seek(t);
            same = same && sought.stateChecksum() == stepped.stateChecksum();
        }
    }
    CHECK(same);

    // Stepping on after a seek, across the loop end, stays in agreement.
    sought.seek(111);
    stepped.seek(111);
    for (int i = 0; i < 1000; ++i) {
        sought.step();
        same = same && (stepped.step(), sought.stateChecksum() == stepped.stateChecksum());
    }
    CHECK(same);

    // A loop that was jumped into gets no checksum; the next full one does.
    sim::Simulation partial(config);
    partial.seek(5);
    for (std::uint32_t t = 5; t < partial.loopTicks(); ++t) partial.step();
    CHECK(!partial.firstLoopChecksum());
    runLoop(partial);
    sim::Simulation full(config);
    runLoop(full);
    CHECK(partial.firstLoopChecksum() == full.firstLoopChecksum());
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
    loopsRepeatExactly();
    knownChecksum();
    seekingEqualsStepping();
    entityCountKeepsRoutes();
    settingsAndCrashRecovery();
    picking();
    std::printf(failures == 0 ? "All tests passed\n" : "%d checks failed\n", failures);
    return failures == 0 ? 0 : 1;
}
