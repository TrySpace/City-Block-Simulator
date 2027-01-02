// Changing the entity count or the loop length without starting over: a new world is built
// and everything the players did is replayed into it. Kept free of SDL so it can be tested.
#pragma once

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

#include "sim/simulation.h"

namespace viewer {

// Moves the players' records from `from` into the freshly built `to`, and returns the tick
// to step `to` up to so that it is where `from` was.
inline std::uint32_t moveRecords(const sim::Simulation& from, sim::Simulation& to) {
    std::vector<sim::Track> echoes(from.echoTracks().begin(), from.echoTracks().end());
    // The Echoes walk as before, but over a loop of another length: check values are remade.
    for (sim::Track& track : echoes) track.pathHash = 0;
    // Another world: what the actions come to is for it to say anew.
    for (sim::Track& track : echoes) track.results.clear();
    for (sim::Track& track : echoes) track.walked.clear();
    to.load(std::move(echoes), from.liveTrack(), from.loopsCompleted());
    return std::min(from.tick(), to.loopTicks() - 1);
}

}  // namespace viewer
