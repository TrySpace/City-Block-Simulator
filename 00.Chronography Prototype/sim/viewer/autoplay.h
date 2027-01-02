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
    std::size_t step = 0;  // of Play::solution
    std::pair<int, int> sent{0, 0};
    bool echoing = false;     // resolving a rift, as the Echo
    std::uint32_t ticks = 0;  // spent on this step, so that a level gone wrong is given up on

    // Queues what the coming tick needs.
    Next drive(sim::Simulation& sim) {
        const sim::Play* play = sim.play();
        if (!on || !play || step >= play->solution.size() || ++ticks > 2 * sim.loopTicks()) {
            on = false;
            return Next::Done;
        }
        // Let go early, as the Echo met its way again: the rest of its steps are not needed.
        if (echoing && !sim.resolving()) {
            while (step < play->solution.size() && play->solution[step++].kind != sim::SolutionStep::Kind::Return) {}
            echoing = false;
            sent = {9, 9};
            ticks = 0;
            return Next::Step;
        }
        const sim::SolutionStep& now = play->solution[step];
        const sim::Resolution* redo = sim.resolving();
        const sim::Avatar& you = sim.avatars()[redo ? redo->track : sim.avatars().size() - 1];
        const auto walk = [&](int x, int y, bool sprint = false) {
            const std::int32_t pace = sprint ? 2 * sim::kPlayerStep : 0;
            if (std::pair{x, y} != sent) sim.queue(sim::Command::move(x, y, pace, sprint));
            sent = {x, y};
        };
        const auto towards = [&](const sim::Vec3i& to, bool sprint = false) {
            const auto sign = [](std::int32_t v) { return v > 150 ? 1 : v < -150 ? -1 : 0; };
            walk(sign(to.x - you.position.x), sign(to.y - you.position.y), sprint);
            return sent != std::pair{0, 0};
        };
        const auto done = [&] {
            ++step;
            ticks = 0;
        };
        switch (now.kind) {
            case sim::SolutionStep::Kind::Go:
                if (!towards(now.to, now.sprint)) done();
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
            case sim::SolutionStep::Kind::Wait:
                walk(0, 0);
                if (sim.tick() >= now.tick) done();
                return Next::Step;
            case sim::SolutionStep::Kind::PickUp:
            case sim::SolutionStep::Kind::PutDown:
                walk(0, 0);
                sim.queue(now.kind == sim::SolutionStep::Kind::PickUp ? sim::Command::pickUp() : sim::Command::putDown());
                done();
                return Next::Step;
            case sim::SolutionStep::Kind::Resolve:
                walk(0, 0);
                for (const sim::Rift& rift : std::vector<sim::Rift>(sim.rifts().begin(), sim.rifts().end())) {
                    std::uint32_t cause = 0;  // what you last did to the world
                    for (const sim::Command& c : sim.liveTrack().commands) {
                        if (c.touchesWorld() && c.tick <= sim.tick()) cause = c.tick;
                    }
                    if (!sim.startResolving(rift, cause, sim.tick())) continue;
                    done();
                    sent = {9, 9};  // the Echo walks on as it did until told otherwise
                    echoing = true;
                    break;
                }
                return Next::Step;
            case sim::SolutionStep::Kind::Return:
                // The one stepping calls tryReturn; until that lets you go, stand where the way ends.
                walk(0, 0);
                return Next::Step;
        }
        return Next::Done;
    }
};

// Stands still and lets the rest of the loop happen, as `advance` steps it: what you did
// becomes an Echo.
template <typename Advance>
void endLoop(sim::Simulation& sim, std::int32_t speed, Advance advance) {
    sim.queue(sim::Command::move(0, 0, speed));
    sim.queue(sim::Command::endLoop());
    const std::uint32_t loop = sim.loopsCompleted();
    while (sim.loopsCompleted() == loop) advance();
}

}  // namespace viewer
