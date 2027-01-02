// Plays a level the way its file says it is solved, by the same inputs you would give: for a
// look at it being done, and for the tests that every level can still be finished.
#pragma once

#include <utility>

#include "sim/simulation.h"

namespace viewer {

struct Autoplay {
    // What the caller does before the next tick: step, end the loop first, or nothing more.
    enum class Next : std::uint8_t { Step, EndLoop, Done };

    bool on = false;
    int speed = 2;  // its own, so that yours is as you left it when it ends
    std::size_t step = 0;  // of Play::solution
    std::pair<int, int> sent{0, 0};
    std::uint32_t ticks = 0;  // spent on this step, so that a level gone wrong is given up on

    // Queues what the coming tick needs.
    Next drive(sim::Simulation& sim) {
        const sim::Play* play = sim.play();
        if (!on || !play || step >= play->solution.size() || ++ticks > 2 * sim.loopTicks()) {
            on = false;
            return Next::Done;
        }
        const sim::SolutionStep& now = play->solution[step];
        const sim::Avatar& you = sim.avatars().back();
        const auto walk = [&](int x, int y) {
            if (std::pair{x, y} != sent) sim.queue(sim::Command::move(x, y));
            sent = {x, y};
        };
        const auto towards = [&](const sim::Vec3i& to) {
            const auto sign = [](std::int32_t v) { return v > 150 ? 1 : v < -150 ? -1 : 0; };
            walk(sign(to.x - you.position.x), sign(to.y - you.position.y));
            return sent != std::pair{0, 0};
        };
        const auto done = [&] {
            ++step;
            ticks = 0;
        };
        switch (now.kind) {
            case sim::SolutionStep::Kind::Go:
                if (!towards(now.to)) done();
                return Next::Step;
            case sim::SolutionStep::Kind::Take: {
                const auto who = static_cast<std::uint32_t>(now.who);
                if (you.body == who) {
                    done();
                } else if (sim::distance(you.position, sim.positions()[who]) <= sim.config().possessReach * 4 / 5) {
                    walk(0, 0);
                    sim.queue(sim::Command::possess(who));
                } else {
                    towards(sim.positions()[who]);
                }
                return Next::Step;
            }
            case sim::SolutionStep::Kind::Loop:
                done();
                sent = {0, 0};
                return Next::EndLoop;
        }
        return Next::Done;
    }
};

// Stands still and lets the rest of the loop happen, as `advance` steps it: what you did
// becomes an Echo.
template <typename Advance>
void endLoop(sim::Simulation& sim, std::int32_t speed, Advance advance) {
    sim.queue(sim::Command::move(0, 0, speed));
    const std::uint32_t loop = sim.loopsCompleted();
    while (sim.loopsCompleted() == loop) advance();
}

}  // namespace viewer
