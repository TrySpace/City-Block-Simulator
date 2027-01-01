// Timing of the simulation core alone: build time, cost per tick and memory of the data.
// Usage: sim_bench [entityCount ...]   (default: 1000 10000)

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "sim/simulation.h"

int main(int argc, char** argv) {
    using Clock = std::chrono::steady_clock;
    const auto ms = [](Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); };

    std::vector<std::uint32_t> counts;
    for (int i = 1; i < argc; ++i) counts.push_back(static_cast<std::uint32_t>(std::strtoul(argv[i], nullptr, 10)));
    if (counts.empty()) counts = {1000, 10000};

    for (const std::uint32_t count : counts) {
        sim::SimConfig config;
        config.entityCount = count;
        const auto buildStart = Clock::now();
        sim::Simulation simulation(config);
        const double buildMs = ms(Clock::now() - buildStart);

        constexpr int kLoops = 3;
        double total = 0, worst = 0;
        const std::uint32_t ticks = simulation.loopTicks() * kLoops;
        for (std::uint32_t t = 0; t < ticks; ++t) {
            const auto start = Clock::now();
            simulation.step();
            const double took = ms(Clock::now() - start);
            total += took;
            worst = std::max(worst, took);
        }

        std::size_t waypoints = 0;
        for (const sim::Entity& e : simulation.entities()) waypoints += e.waypointCount;
        // Entity, segment cursor and position per entity, plus all waypoints.
        const std::size_t bytes = simulation.entities().size() *
                                      (sizeof(sim::Entity) + sizeof(std::uint32_t) + sizeof(sim::Vec3i)) +
                                  waypoints * sizeof(sim::Waypoint);
        std::printf("entities %6u  build %7.2f ms  tick avg %.4f ms  max %.4f ms  waypoints %zu  data %.2f MB  "
                    "loops identical: %s\n",
                    simulation.config().entityCount, buildMs, total / ticks, worst, waypoints,
                    static_cast<double>(bytes) / 1e6, simulation.mismatchedLoops() == 0 ? "yes" : "NO");
    }
    return 0;
}
