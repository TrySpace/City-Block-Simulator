// Timing of the simulation core alone: a quiet loop, explosions hitting part and all of
// the map, and rewinding. Usage: sim_bench [entityCount ...]   (default: 1000 10000)
// With --disk <folder> it instead plays 30-minute loops and measures what saving them takes.
// With --profile [entityCount ...] it reports memory, load times, spikes and many Echoes.
// With --stress [entityCount ...] (default: 1000 10000) it runs the worst cases and says whether
// any tick goes over its budget; it exits with 1 if so. stress.ps1 runs this and the viewer.
// With --soak it repeats building, playing and seeking, and reports whether memory grows.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif

#include "demo.h"
#include "measure.h"
#include "reshape.h"
#include "session.h"
#include "settings.h"
#include "sim/nav.h"
#include "sim/random.h"
#include "sim/simulation.h"

namespace {

using Clock = std::chrono::steady_clock;

double ms(Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); }

// Runs one full loop, with an explosion of the given radius after 2 s, and reports ticks.
void loop(sim::Simulation& simulation, const char* label, std::int32_t radius) {
    const std::int32_t middle = simulation.config().mapSizeMetres * 500;
    double total = 0, worst = 0;
    std::size_t snapshotBytes = 0;
    for (std::uint32_t t = 1; t <= simulation.loopTicks(); ++t) {
        if (t == 60 && radius > 0) simulation.queue(sim::Command::explode(middle, middle, radius));
        const auto start = Clock::now();
        simulation.step();
        const double took = ms(Clock::now() - start);
        total += took;
        worst = std::max(worst, took);
        if (t == simulation.loopTicks() - 1) snapshotBytes = simulation.snapshotBytes();
    }
    std::printf("  %-22s tick avg %.4f ms  max %.4f ms  snapshots %.1f kB\n", label,
                total / simulation.loopTicks(), worst, static_cast<double>(snapshotBytes) / 1e3);
}

// One 30-minute loop in which the player changes direction every 2 s and blasts something
// once a minute. Every part of a session is written to its own file and its size reported.
void disk(const std::filesystem::path& folder, std::uint32_t count, std::int32_t mapMetres) {
    sim::Simulation s({count, 1800, 1, mapMetres});
    sim::Random random(7);
    const std::int32_t edge = mapMetres * 1000;
    const auto played = Clock::now();
    while (s.tick() < s.loopTicks() - 1) {
        if (s.tick() % 60 == 0) s.queue(sim::Command::move(random.between(-1, 1), random.between(-1, 1)));
        if (s.tick() % 1800 == 900) {
            s.queue(sim::Command::explode(random.between(0, edge), random.between(0, edge), edge / 10));
        }
        s.step();
    }
    const double playMs = ms(Clock::now() - played);

    const std::string tag = std::to_string(count);
    const auto write = [&](const char* name, const std::vector<std::uint8_t>& bytes) {
        std::ofstream(folder / (tag + "-" + name + ".bin"), std::ios::binary)
            .write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        std::printf("  %-14s %12zu bytes\n", name, bytes.size());
    };
    std::printf("entities %u, map %d m, 30-minute loop (played in %.1f s)\n", count, mapMetres, playMs / 1000);
    write("inputs", viewer::encodeInputs({}, s.liveTrack()));
    const std::vector<std::shared_ptr<const sim::Simulation::Snapshot>> snapshots(s.snapshots().begin(),
                                                                                  s.snapshots().end());
    write("snapshots", viewer::encodeSnapshots(snapshots));
    write("baseline", viewer::encodeBaseline(s));

    const std::vector<std::uint32_t> affected(s.entities().size(), 1);
    const std::filesystem::path file = folder / (tag + "-session.bin");
    auto start = Clock::now();
    const viewer::SaveData data = viewer::capture(s, affected);
    const double captureMs = ms(Clock::now() - start);
    start = Clock::now();
    const auto size = viewer::writeSession(file, data);
    const double writeMs = ms(Clock::now() - start);
    start = Clock::now();
    std::string error;
    auto session = viewer::loadSession(file, error);
    if (!size || !session) {
        std::printf("  FAILED: %s\n", error.c_str());
        return;
    }
    sim::Simulation again(session->config);
    again.load(session->echoes, session->live, session->loopsCompleted);
    again.adoptSnapshots(std::move(session->snapshots));
    again.seekTo(session->tick);
    std::printf("  session file   %12zu bytes, capture %.3f ms, write %.0f ms, load %.0f ms, same world: %s\n",
                *size, captureMs, writeMs, ms(Clock::now() - start),
                again.stateChecksum() == session->checksum ? "yes" : "NO");
    double worstSeek = 0;
    for (std::uint32_t target = 149; target < s.loopTicks(); target += s.loopTicks() / 12) {
        start = Clock::now();
        again.seekTo(target);
        worstSeek = std::max(worstSeek, ms(Clock::now() - start));
    }
    std::printf("  skipping around the loop: worst %.1f ms\n", worstSeek);
}

// The cost of the ticks that take a snapshot, in a world where everyone is disturbed.
void snapshotTicks(std::uint32_t count) {
    sim::Simulation s({count, 60, 1, 200});
    s.queue(sim::Command::explode(100'000, 100'000, 200'000));
    double worstWith = 0, worstWithout = 0;
    while (s.tick() < s.loopTicks() - 1) {
        const auto start = Clock::now();
        s.step();
        const double took = ms(Clock::now() - start);
        double& worst = s.tick() % sim::kSnapshotInterval == 0 ? worstWith : worstWithout;
        if (s.tick() > 60) worst = std::max(worst, took);
    }
    std::printf("entities %u, everyone disturbed: worst tick %.3f ms with a snapshot, %.3f ms without\n", count,
                worstWith, worstWithout);
}

// Memory this process holds for itself, in MB (0 where not measured).
double memoryMb() {
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS_EX counters{};
    counters.cb = sizeof counters;
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof counters);
    return static_cast<double>(counters.PrivateUsage) / 1e6;
#else
    return 0;
#endif
}

template <typename Work>
double timed(Work work) {
    const auto start = Clock::now();
    work();
    return ms(Clock::now() - start);
}

// A loop with a large blast in it, so that there is an Echo to replay and damage to carry.
void playLoop(sim::Simulation& s, double* worst = nullptr) {
    const std::int32_t edge = s.config().mapSizeMetres * 1000;
    const std::uint32_t loop = s.loopsCompleted();
    s.queue(sim::Command::move(1, 0));
    while (s.loopsCompleted() == loop) {
        if (s.tick() == 60) s.queue(sim::Command::explode(edge / 2, edge / 2, edge / 4));
        const double took = timed([&] { s.step(); });
        if (worst) *worst = std::max(*worst, took);
    }
}

void profile(std::uint32_t count) {
    const sim::SimConfig config{count, 60, 1, 200};
    const double before = memoryMb();
    std::unique_ptr<sim::Simulation> s;
    const double build = timed([&] { s = std::make_unique<sim::Simulation>(config); });
    const double world = memoryMb() - before;
    double worst = 0;
    const double first = timed([&] { playLoop(*s, &worst); });
    std::printf("entities %u (60 s loop, 200 m)\n", count);
    std::printf("  build %.0f ms, world %.1f MB\n", build, world);
    std::printf("  one loop with a blast: %.0f ms of simulation, worst tick %.2f ms\n", first, worst);
    for (int i = 0; i < 20; ++i) playLoop(*s);
    worst = 0;
    const double crowded = timed([&] { playLoop(*s, &worst); });
    std::printf("  with 21 Echoes: %.0f ms, worst tick %.2f ms, mismatches %u\n", crowded, worst, s->mismatches());
    while (s->tick() < s->loopTicks() - 1) s->step();
    std::printf("  memory after a full loop %.1f MB (snapshots %.1f MB)\n", memoryMb() - before,
                static_cast<double>(s->snapshotBytes()) / 1e6);
    std::printf("  last tick of a loop (restart) %.2f ms\n", timed([&] { s->step(); }));
    sim::SimConfig more = config;
    more.entityCount += count / 10;
    for (int t = 0; t < 900; ++t) s->step();
    const double reshape = timed([&] {
        sim::Simulation next(more);
        const std::uint32_t target = viewer::moveRecords(*s, next);
        while (next.tick() < target) next.step();
    });
    std::printf("  changing the entity count half way through a loop %.0f ms\n", reshape);
}

// The hardest the simulation gets: twenty Echoes that all blast on the same tick, then the
// same with a blast over the whole map. Returns false if a tick went over its 33 ms.
bool stress(std::uint32_t count, std::uint32_t map, std::shared_ptr<const sim::Taxonomy> types = nullptr,
            const char* label = "", std::uint32_t days = 1) {
    constexpr double kBudgetMs = 1000.0 / sim::kTicksPerSecond;
    sim::SimConfig config{count, 60, 1, 200};
    config.routine = sim::kStressRoutine;  // everyone on the move: harder than a day
    config.map = map;
    config.days = days;
    std::unique_ptr<sim::Simulation> built;
    if (!types) types = sim::Taxonomy::builtin();
    const double build = timed([&] { built = std::make_unique<sim::Simulation>(config, types); });
    sim::Simulation& s = *built;
    const std::int32_t edge = s.config().mapSizeMetres * 1000;
    double worst = 0, worstSeek = 0;
    for (int i = 0; i < 20; ++i) playLoop(s);
    playLoop(s, &worst);
    s.queue(sim::Command::explode(edge / 2, edge / 2, edge * 3 / 2));
    while (s.tick() < s.loopTicks() - 1) {
        const double took = timed([&] { s.step(); });
        worst = std::max(worst, took);
    }
    for (std::uint32_t target = 149; target < s.loopTicks(); target += 300) {
        worstSeek = std::max(worstSeek, timed([&] { s.seekTo(target); }));
    }
    // Determinism: the same moment reached by skipping and by playing has the same world.
    bool same = true;
    for (const std::uint32_t target : {299u, 899u, 1499u}) {
        s.seekTo(target);
        const std::uint64_t skipped = s.stateChecksum();
        s.seekTo(0);
        while (s.tick() < target) s.step();
        same = same && s.stateChecksum() == skipped;
    }
    const bool holds = worst <= kBudgetMs && s.mismatches() == 0 && same;
    std::printf(
        "core %zu, %s%s: build %.0f ms, worst tick %.2f ms (budget %.1f), worst skip %.0f ms, mismatches %u, "
        "skip = play %s, %s\n",
        s.entities().size(), s.map() ? s.map()->name.c_str() : "open ground", label, build, worst, kBudgetMs, worstSeek,
        s.mismatches(), same ? "yes" : "NO", holds ? "holds" : "BUCKLES");
    return holds;
}

// The parts on their own, to see which of them is the slow one. One line per number:
// data;aspect;scenario;size;metric;value
void data(const char* aspect, const char* scenario, std::size_t size, const char* metric, double value) {
    std::printf("data;%s;%s;%zu;%s;%.3f\n", aspect, scenario, size, metric, value);
}

// Ways found on a map one after another, with nothing else going on.
void benchPaths(const sim::Simulation& s, const sim::Taxonomy& types, const char* scenario, std::uint32_t count) {
    const sim::Nav nav(*s.map(), types);
    sim::Random random(11);
    const std::int32_t edge = s.config().mapSizeMetres * 1000 - 1;
    const auto spot = [&] {
        const std::int32_t x = random.between(0, edge), y = random.between(0, edge);
        return nav.freeNear({x, y, 0});
    };
    double total = 0, worst = 0;
    std::size_t steps = 0;
    for (std::uint32_t n = 0; n < count; ++n) {
        const sim::Vec3i from = spot(), to = spot();
        const double took = timed([&] { steps += nav.path(from, to).size(); });
        total += took;
        worst = std::max(worst, took);
    }
    if (!steps) return;
    data("pathfinding", scenario, count, "total_ms", total);
    data("pathfinding", scenario, count, "worst_ms", worst);
}

// A day going on, and then a blast over all of it: everyone changes what they are doing at once.
void benchCascade(const char* aspect, const char* scenario, sim::SimConfig config,
                  std::shared_ptr<const sim::Taxonomy> types) {
    sim::Simulation s(config, types);
    for (int t = 0; t < 300; ++t) s.step();
    const std::int32_t edge = s.config().mapSizeMetres * 1000;
    // Reaching a third of the way past the corners: some die, many are hurt, the rest see it.
    s.queue(sim::Command::explode(edge / 2, edge / 2, edge * 3 / 4));
    double blast = timed([&] { s.step(); }), worst = blast, total = blast;
    for (int t = 0; t < 300; ++t) {
        const double took = timed([&] { s.step(); });
        worst = std::max(worst, took);
        total += took;
    }
    data(aspect, scenario, s.entities().size(), "blast_ms", blast);
    data(aspect, scenario, s.entities().size(), "worst_ms", worst);
    data(aspect, scenario, s.entities().size(), "total_ms", total);
}

// The morning after: over three days, everyone who was hurt picks their life up again.
void benchReplanning(const char* scenario, sim::SimConfig config, std::shared_ptr<const sim::Taxonomy> types) {
    config.days = sim::kMaxDays;
    sim::Simulation s(config, types);
    for (int t = 0; t < 300; ++t) s.step();
    const std::int32_t edge = s.config().mapSizeMetres * 1000;
    s.queue(sim::Command::explode(edge / 2, edge / 2, edge * 3 / 4));
    const std::uint32_t day = s.loopTicks() / sim::kMaxDays;
    while (s.tick() < 2 * day) s.step();
    double worst = 0, total = 0;
    while (s.tick() < 2 * day + 400) {
        const double took = timed([&] { s.step(); });
        worst = std::max(worst, took);
        total += took;
    }
    data("replanning", scenario, s.entities().size(), "worst_ms", worst);
    data("replanning", scenario, s.entities().size(), "total_ms", total);
}

// What the cap on searches a tick buys and costs: after one large blast, the worst tick, and
// how long until the last one thrown is up again. The size column holds the cap.
void benchRouteCap(const char* scenario, sim::SimConfig config, std::shared_ptr<const sim::Taxonomy> types) {
    for (const std::uint32_t cap : {4u, 8u, 12u, 24u, 48u, sim::kMaxSearchesPerTick}) {
        config.searchesPerTick = cap;
        sim::Simulation s(config, types);
        for (int t = 0; t < 300; ++t) s.step();
        const std::int32_t edge = s.config().mapSizeMetres * 1000;
        s.queue(sim::Command::explode(edge / 2, edge / 2, edge * 3 / 4));
        double worst = 0;
        std::uint32_t last = 0;
        for (std::uint32_t t = 1; t <= 600; ++t) {
            worst = std::max(worst, timed([&] { s.step(); }));
            if (viewer::anyoneDown(s)) last = t;
        }
        data("route cap", scenario, cap, "worst_ms", worst);
        data("route cap", scenario, cap, "last_up_s", static_cast<double>(last) / sim::kTicksPerSecond);
    }
}

// Rocks dropped where many pass: the worst tick while people find ways round them.
void benchRocks(const char* scenario, sim::SimConfig config, std::shared_ptr<const sim::Taxonomy> types) {
    sim::Simulation s(config, types);
    for (int t = 0; t < 300; ++t) s.step();
    for (std::size_t n = 0; n < 40; ++n) {
        const sim::Vec3i at = s.positions()[n * s.entities().size() / 40];
        s.queue(sim::Command::drop(at.x, at.y, sim::kRockRadius, sim::floorOf(at)));
    }
    double worst = 0, total = 0;
    for (int t = 0; t < 900; ++t) {
        const double took = timed([&] { s.step(); });
        worst = std::max(worst, took);
        total += took;
    }
    data("rocks", scenario, s.entities().size(), "worst_ms", worst);
    data("rocks", scenario, s.entities().size(), "total_ms", total);
}

// How long it takes to say whether a doing opens a time rift, in the worst case: an Echo's
// action at the very end of the loop, asked about at its start.
void benchRiftCheck(const char* scenario, sim::SimConfig config, std::shared_ptr<const sim::Taxonomy> types) {
    for (const std::uint32_t minutes : {1u, 10u}) {
        config.loopSeconds = minutes * 60;
        sim::Simulation s(config, types);
        sim::Command late = sim::Command::hold(0);
        late.tick = s.loopTicks() - 1;
        sim::Track echo;
        echo.commands = {late};
        s.load({echo}, {}, 1);
        s.step();
        data("rift check", scenario, config.entityCount, minutes == 1 ? "loop_1min_ms" : "loop_10min_ms",
             timed([&] { s.foresee(); }));
    }
}

void suite(const std::filesystem::path& levels) {
    const auto base = sim::Taxonomy::builtin();
    std::ifstream in(levels / "g-cabin-in-the-woods.json", std::ios::binary);
    std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    text.erase(text.find("\"people\""));
    text.erase(text.find_last_of(','));
    std::string error;
    const auto types = sim::Taxonomy::withLevels(*base, {text + "}"}, error);
    const auto cabin = static_cast<std::uint32_t>(base->maps().size()) + 1;
    const struct {
        const char* name;
        std::uint32_t map;
    } maps[] = {{"obstacle course", 2}, {"random layout", sim::kRandomMap}, {"cabin", cabin}};
    for (const auto& m : maps) {
        sim::SimConfig config{100, 60, 1, 200};
        config.map = m.map;
        const sim::Simulation s(config, types);
        for (const std::uint32_t count : {100u, 1000u}) benchPaths(s, *types, m.name, count);
    }
    for (const std::uint32_t count : {1000u, 10000u}) {
        benchCascade("cascade", "open ground", {count, 60, 1, 200}, types);
        benchReplanning("open ground", {count, 60, 1, 200}, types);
    }
    for (const auto& m : maps) {
        for (const std::uint32_t count : {1000u, 2000u}) {
            sim::SimConfig config{count, 60, 1, 200};
            config.map = m.map;
            benchCascade("cascade with paths", m.name, config, types);
            benchReplanning(m.name, config, types);
        }
    }
    for (const auto& m : maps) {
        sim::SimConfig config{2000, 60, 1, 200};
        config.map = m.map;
        benchRouteCap(m.name, config, types);
        config.searchesPerTick = sim::kDefaultSearchesPerTick;
        config.entityCount = 1000;
        benchRiftCheck(m.name, config, types);
        config.loopSeconds = 60;
        benchRocks(m.name, config, types);
    }
}

void soak() {
    double start = 0;
    for (int round = 1; round <= 200; ++round) {
        {
            sim::Simulation s({2000, 20, 1, 100});
            for (int i = 0; i < 3; ++i) playLoop(s);
            for (int t = 0; t < 400; ++t) s.step();
            s.seekTo(100);
            s.seekTo(500);
            const auto file = std::filesystem::temp_directory_path() / "chrono_soak.bin";
            std::string error;
            viewer::writeSession(file, viewer::capture(s, {}));
            viewer::loadSession(file, error);
            std::filesystem::remove(file);
        }
        if (round == 20) start = memoryMb();
        if (round % 60 == 0 || round == 20 || round == 200) {
            std::printf("soak round %3d: %.1f MB\n", round, memoryMb());
        }
    }
    std::printf("growth over the last 180 rounds: %.1f MB\n", memoryMb() - start);
}

// The same world and the same commands as the viewer's benchmark window, with no window: every
// tick as fast as it goes for the times, then at 30 a second for what the CPU is asked for.
void headless(const std::filesystem::path& settings, const char* scenario) {
    const sim::SimConfig config = viewer::loadSettings(settings).sim;
    constexpr int kTicks = 600;  // as many as the viewer's frames, one tick each
    double total = 0, worst = 0;
    {
        sim::Simulation s(config);
        for (int t = 0; t < kTicks; ++t) {
            viewer::demoCommands(s);
            const double took = timed([&] { s.step(); });
            total += took;
            worst = std::max(worst, took);
        }
    }
    sim::Simulation s(config);
    viewer::CpuMeter cpu;
    auto due = Clock::now();
    for (int t = 0; t < kTicks; ++t) {
        viewer::demoCommands(s);
        s.step();
        cpu.sample();
        due += std::chrono::microseconds(1'000'000 / sim::kTicksPerSecond);
        std::this_thread::sleep_until(due);
    }
    const auto put = [&](const char* metric, double value) {
        data("compare", "headless", config.entityCount, metric, value);
    };
    // Read now: what comes next runs flat out and is not normal play.
    const double cpuAverage = cpu.average(), cpuMaximum = cpu.maximum();
    // Skipping about the timeline, as the window does it in its own run.
    double skipped = 0, longest = 0;
    {
        sim::Simulation other(config);
        const auto playTo = [&](std::uint32_t tick) {
            while (other.tick() < tick) {
                viewer::demoCommands(other);
                other.step();
            }
        };
        playTo(viewer::kSkipFrom);
        for (const std::uint32_t target : viewer::kSkips) {
            const double took = timed([&] {
                other.jumpTowards(target);
                playTo(target);
            });
            skipped += took;
            longest = std::max(longest, took);
        }
    }
    // A whole minute played backwards a tick at a time, as a bounce at speed 1 does.
    if (config.entityCount == 1'000) {
        sim::SimConfig minute = config;
        minute.loopSeconds = 60;
        sim::Simulation other(minute);
        while (other.tick() + 1 < other.loopTicks()) {
            viewer::demoCommands(other);
            other.step();
        }
        sim::Simulation::Rewind rewind;
        other.prepareRewind(rewind, other.tick());  // the window does this while it waits to turn
        double all = 0, most = 0;
        const std::uint32_t steps = other.tick();
        while (other.tick() > 0) {
            const double took = timed([&] { other.rewindTo(other.tick() - 1, rewind); });
            all += took;
            most = std::max(most, took);
        }
        data("rewind", "headless", config.entityCount, "rewind_avg_ms", all / steps);
        data("rewind", "headless", config.entityCount, "rewind_worst_ms", most);
    }
    data("skip", "headless", config.entityCount, "skip_avg_ms", skipped / std::size(viewer::kSkips));
    data("skip", "headless", config.entityCount, "skip_worst_ms", longest);
    std::printf("headless on %s, %u entities\n", scenario, config.entityCount);
    put("avg_ms", total / kTicks);
    put("worst_ms", worst);
    put("x_realtime", 1000.0 * kTicks / sim::kTicksPerSecond / total);
    put("memory_mb", viewer::peakMemoryMb());
    put("cpu_avg_core", cpuAverage);
    put("cpu_max_core", cpuMaximum);
    put("cpu_avg_all", cpuAverage / viewer::processors());
    put("cpu_max_all", cpuMaximum / viewer::processors());
}

// One blast over nearly everything, at normal speed: the worst tick, the CPU asked for, and
// how long until nobody lies where it threw them.
// The big blast, three times over at normal speed: one worst tick jumps about from run to run, so
// the middle one is recorded, with the lowest and highest.
void bigBomb(const std::filesystem::path& settings) {
    const sim::SimConfig config = viewer::loadSettings(settings).sim;
    std::array<double, 3> worst{}, average{}, up{};
    double most = 0;
    std::uint32_t entities = 0;
    for (std::size_t run = 0; run < worst.size(); ++run) {
        sim::Simulation s(config);
        entities = s.config().entityCount;
        viewer::CpuMeter cpu;
        std::uint32_t blast = 0, last = 0;
        auto due = Clock::now();
        for (std::uint32_t t = 1; t <= 450; ++t) {  // 15 s, the blast after 5
            viewer::bigBombCommands(s);
            if (s.hasQueuedCommands()) blast = t;
            worst[run] = std::max(worst[run], timed([&] { s.step(); }));
            if (blast != 0 && viewer::anyoneDown(s)) last = t;
            cpu.sample();
            due += std::chrono::microseconds(1'000'000 / sim::kTicksPerSecond);
            std::this_thread::sleep_until(due);
        }
        average[run] = cpu.average();
        most = std::max(most, cpu.maximum());
        up[run] = last > blast ? static_cast<double>(last - blast) / sim::kTicksPerSecond : 0;
    }
    std::sort(worst.begin(), worst.end());
    std::sort(average.begin(), average.end());
    const auto put = [&](const char* metric, double value) { data("big bomb", "headless", entities, metric, value); };
    put("tick_worst_ms", worst[1]);
    put("tick_worst_min_ms", worst[0]);
    put("tick_worst_max_ms", worst[2]);
    put("cpu_avg_core", average[1]);
    put("cpu_max_core", most);
    put("last_up_s", up[1]);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc == 3 && std::string_view(argv[1]) == "--disk") {
        std::filesystem::create_directories(argv[2]);
        snapshotTicks(1000);
        snapshotTicks(10000);
        disk(argv[2], 40, 100);  // the cabin: 3 people, 20 animals and some objects
        disk(argv[2], 50, 50);
        disk(argv[2], 1000, 200);
        disk(argv[2], 10000, 200);
        return 0;
    }
    // --stress is open ground, --stress-map the map with the most in the way, --stress-random a
    // layout thrown together from the seed.
    const std::string_view mode = argc >= 2 ? argv[1] : "";
    if (mode == "--stress" || mode == "--stress-map" || mode == "--stress-random") {
        std::vector<std::uint32_t> sizes;
        for (int i = 2; i < argc; ++i) sizes.push_back(static_cast<std::uint32_t>(std::strtoul(argv[i], nullptr, 10)));
        if (sizes.empty()) sizes = {1000, 10000};
        bool holds = true;
        const std::uint32_t map = mode == "--stress" ? 0 : mode == "--stress-map" ? 2 : sim::kRandomMap;
        for (const std::uint32_t size : sizes) holds = stress(size, map) && holds;
        return holds ? 0 : 1;
    }
    // The levels in a folder: each as written, then its ground with crowds of the given sizes.
    if (argc >= 3 && std::string_view(argv[1]) == "--stress-levels") {
        std::vector<std::filesystem::path> files;
        for (const auto& entry : std::filesystem::directory_iterator(argv[2])) files.push_back(entry.path());
        std::sort(files.begin(), files.end());
        std::vector<std::string> written, ground;
        for (const auto& file : files) {
            std::ifstream in(file, std::ios::binary);
            written.emplace_back(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
            // Without what is written out about who is there: the things come first in the file.
            std::string bare = written.back().substr(0, written.back().find("\"people\""));
            bare.erase(bare.find_last_of(','));
            ground.push_back(bare + "}");
        }
        bool holds = true;
        const auto base = sim::Taxonomy::builtin();
        const auto run = [&](const std::vector<std::string>& texts, std::uint32_t count, const char* label,
                             std::uint32_t days = 1) {
            std::string error;
            const auto types = sim::Taxonomy::withLevels(*base, texts, error);
            if (!error.empty()) {
                std::printf("level: %s\n", error.c_str());
                holds = false;
            }
            for (auto map = static_cast<std::uint32_t>(base->maps().size()) + 1; map <= types->maps().size(); ++map) {
                holds = stress(count, map, types, label, days) && holds;
            }
        };
        run(written, 200, " as written");
        for (int i = 3; i < argc; ++i) run(ground, static_cast<std::uint32_t>(std::strtoul(argv[i], nullptr, 10)), " with a crowd");
        run(written, 200, " as written, 3 days", sim::kMaxDays);
        for (int i = 3; i < argc; ++i) {
            run(ground, static_cast<std::uint32_t>(std::strtoul(argv[i], nullptr, 10)), " with a crowd, 3 days", sim::kMaxDays);
        }
        return holds ? 0 : 1;
    }
    // Every predefined map at one size.
    if (argc == 3 && std::string_view(argv[1]) == "--stress-maps") {
        const auto size = static_cast<std::uint32_t>(std::strtoul(argv[2], nullptr, 10));
        bool holds = true;
        for (std::uint32_t map = 1; map <= sim::Taxonomy::builtin()->maps().size(); ++map) {
            holds = stress(size, map) && holds;
        }
        return holds ? 0 : 1;
    }
    // --headless <settings.json>: what the viewer would run from that file, without the window.
    if (argc == 3 && std::string_view(argv[1]) == "--headless") {
        headless(argv[2], "the map in the settings");
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--big-bomb") {
        bigBomb(argv[2]);
        return 0;
    }
    // --suite <levels folder>: pathfinding, cascades and replanning, each on its own.
    if (argc == 3 && std::string_view(argv[1]) == "--suite") {
        suite(argv[2]);
        return 0;
    }
    if (argc >= 2 && std::string_view(argv[1]) == "--soak") {
        soak();
        return 0;
    }
    if (argc >= 2 && std::string_view(argv[1]) == "--profile") {
        for (int i = 2; i < argc; ++i) profile(static_cast<std::uint32_t>(std::strtoul(argv[i], nullptr, 10)));
        return 0;
    }
    std::vector<std::uint32_t> counts;
    for (int i = 1; i < argc; ++i) counts.push_back(static_cast<std::uint32_t>(std::strtoul(argv[i], nullptr, 10)));
    if (counts.empty()) counts = {1000, 10000};

    for (const std::uint32_t count : counts) {
        sim::SimConfig config;
        config.entityCount = count;
        const auto buildStart = Clock::now();
        sim::Simulation simulation(config);
        const double buildMs = ms(Clock::now() - buildStart);
        std::size_t waypoints = 0;
        for (const sim::Entity& e : simulation.entities()) waypoints += e.waypointCount;
        const std::size_t bytes = simulation.entities().size() *
                                      (sizeof(sim::Entity) + sizeof(std::uint32_t) + sizeof(sim::Vec3i) +
                                       sizeof(sim::Motion)) +
                                  waypoints * sizeof(sim::Waypoint);
        std::printf("entities %u: build %.2f ms, world data %.2f MB\n", simulation.config().entityCount, buildMs,
                    static_cast<double>(bytes) / 1e6);

        const std::int32_t mapSize = config.mapSizeMetres * 1000;
        loop(simulation, "quiet", 0);
        sim::Simulation part(config), all(config);
        loop(part, "explosion 40 m", 40'000);
        loop(all, "explosion whole map", mapSize);

        // Rewind from just before the end of a replayed, fully disturbed loop to its middle.
        while (all.tick() < all.loopTicks() - 1) all.step();
        const auto start = Clock::now();
        all.seekTo(all.loopTicks() / 2 + sim::kSnapshotInterval - 1);
        std::printf("  rewind (worst case between snapshots) %.2f ms, replay mismatches %u\n",
                    ms(Clock::now() - start), all.mismatches() + simulation.mismatches() + part.mismatches());
    }
    return 0;
}
