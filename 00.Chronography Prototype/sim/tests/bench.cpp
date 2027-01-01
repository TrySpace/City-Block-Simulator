// Timing of the simulation core alone: a quiet loop, explosions hitting part and all of
// the map, and rewinding. Usage: sim_bench [entityCount ...]   (default: 1000 10000)
// With --disk <folder> it instead plays 30-minute loops and measures what saving them takes.

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include "session.h"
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
