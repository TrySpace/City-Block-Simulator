#pragma once

// The fixed script of player commands that benchmarks and screenshots play, by tick, so that
// a run with a window and one without do the same things: walk, hold the followed one if
// there is one, set off a blast in the middle, let go, stop.
#include <cstdint>
#include <optional>

#include "sim/simulation.h"

namespace viewer {

// Where the skipping benchmark goes after half a minute of play, in ticks, one after another:
// back to the start, on again, to the middle, a minute ahead of what has been played, and back.
inline constexpr std::uint32_t kSkipFrom = 900;
inline constexpr std::uint32_t kSkips[] = {1, 900, 450, 2'700, 100};

// Called before each step.
inline void demoCommands(sim::Simulation& simulation, std::optional<std::size_t> held = {}) {
    if (simulation.loopsCompleted() != 0) return;
    const std::int32_t middle = simulation.config().mapSizeMetres * 500;
    const std::uint32_t tick = simulation.tick();
    if (tick == 5) simulation.queue(sim::Command::move(1, 0));
    if (tick == 10 && held) simulation.queue(sim::Command::hold(static_cast<std::uint32_t>(*held)));
    if (tick == 60) simulation.queue(sim::Command::move(0, 1));
    if (tick == 100) simulation.queue(sim::Command::explode(middle, middle, middle / 3));
    if (tick == 130 && held) simulation.queue(sim::Command::release(static_cast<std::uint32_t>(*held)));
    if (tick == 150) simulation.queue(sim::Command::move(0, 0));
}

// The big blast on its own: at 5 s, in the middle, reaching nearly the whole map.
inline void bigBombCommands(sim::Simulation& simulation) {
    if (simulation.loopsCompleted() != 0 || simulation.tick() != 5 * sim::kTicksPerSecond) return;
    const std::int32_t edge = simulation.config().mapSizeMetres * 1000;
    simulation.queue(sim::Command::explode(edge / 2, edge / 2, edge * 3 / 4));
}

// Whether anyone who is still alive lies where a blast threw them.
inline bool anyoneDown(const sim::Simulation& simulation) {
    for (const sim::Entity& e : simulation.entities()) {
        if (e.state == sim::EntityState::Knocked && e.condition != sim::Condition::Dead && !sim::isObject(e.kind)) {
            return true;
        }
    }
    return false;
}

}  // namespace viewer
