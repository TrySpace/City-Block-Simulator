// Scripted test scenarios: a button in the viewer restarts the world with a couple of
// ready-made Echoes and plays a fixed list of player commands, so that a situation can be
// watched without clicking it in. Kept free of SDL so that it can be tested.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

#include "sim/routes.h"
#include "sim/simulation.h"

namespace viewer {

inline constexpr std::uint32_t kScenarioSeconds = 60;  // every scenario runs a loop this long
inline constexpr int kScenarioCount = 5;
inline constexpr const char* kScenarioNames[kScenarioCount] = {"Blast in middle", "Seeking care",
                                                               "Friend's bad news", "Echo's blast",
                                                               "Chain of blasts"};
inline constexpr const char* kScenarioHelp[kScenarioCount] = {
    "A large explosion in the middle of the map at 3 s.",
    "A blast at 3 s injures the selected NPC, who goes to get care.",
    "A small blast at 3 s kills one NPC. The selected NPC is their friend, who goes home.",
    "One of your Echoes walks off and causes an explosion at 8 s.",
    "Seven large and small explosions in a row, from 3 s to 16 s."};

// One scripted command, given on the step that reaches `tick`.
struct ScriptedCommand {
    std::uint32_t tick;
    sim::Command command;
};

struct Scenario {
    std::vector<sim::Track> echoes;         // already recorded when it starts
    std::vector<ScriptedCommand> commands;  // of the live loop, in tick order
    std::optional<std::size_t> focus;       // an entity to select
};

// Where an entity's plan has it at a tick.
inline sim::Vec3i plannedAt(const sim::Simulation& sim, std::size_t index, std::uint32_t tick) {
    const auto route = sim.routeOf(index);
    const std::uint32_t segment = sim::segmentAt(route, tick);
    return sim::tween(route[segment], route[segment + 1], tick);
}

// Large and small blasts, scaled to the map.
inline std::int32_t largeBlast(const sim::SimConfig& config) { return std::max(8'000, config.mapSizeMetres * 150); }
inline std::int32_t smallBlast(const sim::SimConfig& config) { return std::max(4'000, config.mapSizeMetres * 50); }

// A track made of steps: from this second on, walk this way.
struct Leg {
    std::uint32_t second;
    int x, y;
    bool sprint;
};
inline sim::Track walkTrack(const sim::SimConfig& config, std::uint32_t loop, std::initializer_list<Leg> legs) {
    // Slower on a small map (from 4 m/s at 200 m down to 1 m/s), so that the walk stays on it.
    const std::int32_t walk = std::clamp(sim::kPlayerStep * config.mapSizeMetres / 200, 33, sim::kPlayerStep);
    sim::Track track;
    track.loop = loop;
    for (const Leg& leg : legs) {
        sim::Command move = sim::Command::move(leg.x, leg.y, leg.sprint ? 2 * walk : walk);
        move.tick = std::max(1u, leg.second * sim::kTicksPerSecond);
        track.commands.push_back(move);
    }
    return track;
}

// Builds a scenario for a freshly built simulation with a loop of kScenarioSeconds.
inline Scenario buildScenario(int id, const sim::Simulation& sim) {
    const auto at = [](std::uint32_t seconds) { return seconds * sim::kTicksPerSecond; };
    const sim::SimConfig& config = sim.config();
    const std::int32_t edge = config.mapSizeMetres * 1000;
    const std::int32_t middle = edge / 2;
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
    scenario.echoes = {walkTrack(config, 0, {{1, 1, 0, false}, {5, 0, -1, true}, {9, -1, 0, false}, {16, -1, 1, false},
                                     {24, 0, 0, false}}),
                       walkTrack(config, 1, {{2, -1, 0, true}, {6, 0, 1, false}, {14, 1, 1, false}, {22, 1, -1, true},
                                     {30, 0, 0, false}})};
    const auto blast = [&](std::uint32_t tick, std::int32_t x, std::int32_t y, std::int32_t radius) {
        scenario.commands.push_back({tick, sim::Command::explode(x, y, radius)});
    };
    switch (id) {
        case 0: blast(at(3), middle, middle, largeBlast(config)); break;
        case 1:
            if (const auto npc = traveller(at(3))) {
                // Half a radius away: the middle third, which injures.
                const sim::Vec3i p = plannedAt(sim, *npc, at(3) - 1);
                const std::int32_t radius = smallBlast(config);
                blast(at(3), p.x + radius / 2, p.y, radius);
                scenario.focus = npc;
            }
            break;
        case 2:
            for (std::size_t i = 0; i < sim.entities().size(); ++i) {
                const std::uint32_t friendId = sim.friendsOf(i)[0];
                if (friendId == sim::kNoFriend) continue;
                const sim::Vec3i victim = plannedAt(sim, i, at(3));
                const sim::Vec3i other = plannedAt(sim, friendId, at(3));
                if (sim::distance(victim, other) < edge / 4) continue;  // the friend must be well clear
                blast(at(3), victim.x, victim.y, smallBlast(config));
                scenario.focus = friendId;
                break;
            }
            break;
        case 3: {
            // The blast belongs to the first Echo, where it will be standing by then.
            sim::Track& echo = scenario.echoes.front();
            const sim::Vec3i there = sim::avatarPositionAt(config, echo, at(8));
            sim::Command explode = sim::Command::explode(there.x, there.y, largeBlast(config));
            explode.tick = at(8);
            const auto after = std::find_if(echo.commands.begin(), echo.commands.end(),
                                            [&](const sim::Command& c) { return c.tick > explode.tick; });
            echo.commands.insert(after, explode);
            break;
        }
        case 4: {
            const std::int32_t large = largeBlast(config), little = smallBlast(config);
            const auto part = [&](int percent) { return edge / 100 * percent; };
            blast(at(3), part(25), part(30), large);
            blast(at(4), part(40), part(38), little);
            blast(at(5), part(50), part(45), little);
            blast(at(8), part(60), part(55), large);
            blast(at(10), part(72), part(50), little);
            blast(at(12), part(70), part(68), little);
            blast(at(16), part(35), part(70), large);
            break;
        }
        default: break;
    }
    return scenario;
}

// Feeds scripted commands to the simulation. Call before every step.
class ScenarioRunner {
public:
    // The commands belong to the loop the simulation is in now.
    void start(const sim::Simulation& sim, std::vector<ScriptedCommand> commands) {
        stop();
        loop_ = sim.loopsCompleted();
        commands_ = std::move(commands);
    }
    // Adds a command to the loop the simulation is in now.
    void schedule(const sim::Simulation& sim, ScriptedCommand command) {
        if (loop_ != sim.loopsCompleted()) start(sim, {});
        commands_.push_back(command);
    }
    void stop() { commands_.clear(); }
    // The tick of the next command still to be given in this loop (at least 1), or the end.
    std::uint32_t nextTick(const sim::Simulation& sim) const {
        std::uint32_t next = sim.loopTicks();
        if (loop_ != sim.loopsCompleted()) return next;
        for (const ScriptedCommand& scripted : commands_) next = std::min(next, scripted.tick);
        return std::max(next, 1u);
    }

    // Each command is given once: after a rewind the recording itself plays it again.
    void beforeStep(sim::Simulation& sim) {
        if (loop_ != sim.loopsCompleted()) return;
        std::erase_if(commands_, [&](const ScriptedCommand& scripted) {
            if (scripted.tick > sim.tick() + 1) return false;
            sim.queue(scripted.command);
            return true;
        });
    }

private:
    std::vector<ScriptedCommand> commands_;
    std::uint32_t loop_ = 0;
};

}  // namespace viewer
