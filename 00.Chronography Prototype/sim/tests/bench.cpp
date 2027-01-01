// Timing of the simulation core alone: a quiet loop, explosions hitting part and all of
// the map, and rewinding. Usage: sim_bench [entityCount ...]   (default: 1000 10000)

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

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

}  // namespace

int main(int argc, char** argv) {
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
        all.rewindTo(all.loopTicks() / 2 + sim::kSnapshotInterval - 1);
        std::printf("  rewind (worst case between snapshots) %.2f ms, replay mismatches %u\n",
                    ms(Clock::now() - start), all.mismatches() + simulation.mismatches() + part.mismatches());
    }
    return 0;
}
