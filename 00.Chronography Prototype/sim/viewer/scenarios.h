// Scripted test scenarios: a button in the viewer restarts the world and plays a fixed
// list of player commands, so that a situation can be watched without clicking it in.
// Kept free of SDL so that it can be tested.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "sim/routes.h"
#include "sim/simulation.h"

namespace viewer {

inline constexpr int kScenarioCount = 4;
inline constexpr const char* kScenarioNames[kScenarioCount] = {"Blast in middle", "Hold and release",
                                                               "Friend's bad news", "Echo's blast"};
inline constexpr const char* kScenarioHelp[kScenarioCount] = {
    "An explosion in the middle of the map after 3 s.",
    "Holds a walking NPC at 2 s and lets go at 10 s; watch it catch up with its day.",
    "A small blast kills one NPC. The selected NPC is their friend, who goes home.",
    "Plays one loop instantly in which you walk and cause a blast, then shows the next loop, "
    "where your Echo does it again."};

// One scripted command, given on the step that reaches `tick` in the first loop.
struct ScriptedCommand {
    std::uint32_t tick;
    sim::Command command;
};

struct Scenario {
    std::vector<ScriptedCommand> commands;  // in tick order
    bool recordFirst = false;               // play loop one at once and show loop two
    std::optional<std::size_t> focus;       // an entity to select
};

// Where an entity's plan has it at a tick.
inline sim::Vec3i plannedAt(const sim::Simulation& sim, std::size_t index, std::uint32_t tick) {
    const auto route = sim.routeOf(index);
    const std::uint32_t segment = sim::segmentAt(route, tick);
    return sim::tween(route[segment], route[segment + 1], tick);
}

// Builds a scenario for the world as it is. Call it on a freshly built simulation.
inline Scenario buildScenario(int id, const sim::Simulation& sim) {
    // Scripts are written for a 60 s loop and stretched or squeezed to the real one.
    const auto at = [&](std::uint32_t seconds) {
        return static_cast<std::uint32_t>(
            static_cast<std::uint64_t>(sim.loopTicks()) * seconds / 60);
    };
    const std::int32_t middle = sim.config().mapSizeMetres * 500;
    // The NPC that is furthest from home at a tick: one that is clearly on its way.
    const auto traveller = [&](std::uint32_t tick) {
        std::optional<std::size_t> best;
        std::int64_t furthest = -1;
        for (std::size_t i = 0; i < sim.entities().size(); ++i) {
            if (sim.entities()[i].kind != sim::EntityKind::Npc) continue;
            const std::int64_t away = sim::distance(sim.routeOf(i).front().position, plannedAt(sim, i, tick));
            if (away > furthest) {
                furthest = away;
                best = i;
            }
        }
        return best;
    };

    Scenario scenario;
    switch (id) {
        case 0:
            scenario.commands = {{at(3), sim::Command::explode(middle, middle, 30'000)}};
            break;
        case 1:
            if (const auto npc = traveller(at(2))) {
                const auto who = static_cast<std::uint32_t>(*npc);
                scenario.commands = {{at(2), sim::Command::hold(who)}, {at(10), sim::Command::release(who)}};
                scenario.focus = npc;
            }
            break;
        case 2:
            for (std::size_t i = 0; i < sim.entities().size(); ++i) {
                const std::uint32_t friendId = sim.friendsOf(i)[0];
                if (friendId == sim::kNoFriend) continue;
                const sim::Vec3i victim = plannedAt(sim, i, at(3));
                const sim::Vec3i other = plannedAt(sim, friendId, at(3));
                if (sim::distance(victim, other) < 40'000) continue;  // the friend must be well clear
                scenario.commands = {{at(3), sim::Command::explode(victim.x, victim.y, 6'000)}};
                scenario.focus = friendId;
                break;
            }
            break;
        case 3:
            scenario.commands = {{at(1), sim::Command::move(1, 0)},
                                 {at(6), sim::Command::move(0, -1, 2 * sim::kPlayerStep)},
                                 {at(9), sim::Command::move(0, 0)},
                                 {at(12), sim::Command::explode(middle, middle, 30'000)},
                                 {at(14), sim::Command::move(-1, 1)},
                                 {at(22), sim::Command::move(0, 0)}};
            scenario.recordFirst = true;
            break;
        default: break;
    }
    return scenario;
}

// Feeds a scenario's commands to the simulation. Call before every step.
class ScenarioRunner {
public:
    void start(Scenario scenario) {
        scenario_ = std::move(scenario);
        next_ = 0;
    }
    void stop() { start({}); }

    // Each command is given once: after a rewind the recording itself plays it again.
    void beforeStep(sim::Simulation& sim) {
        while (sim.loopsCompleted() == 0 && next_ < scenario_.commands.size() &&
               scenario_.commands[next_].tick <= sim.tick() + 1) {
            sim.queue(scenario_.commands[next_++].command);
        }
    }

private:
    Scenario scenario_;
    std::size_t next_ = 0;
};

}  // namespace viewer
