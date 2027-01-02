// The notice over the map when what you did changes something for an Echo.
#pragma once

#include "time_bar.h"

namespace {

// What the Echo was going to do, in words.
std::string echoAction(const sim::Simulation& sim, const sim::Rift& rift) {
    const sim::Command& command = sim.echoTracks()[rift.track].commands[rift.command];
    const std::string echo = "Echo " + std::to_string(rift.track + 1);
    if (command.type == sim::CommandType::Explode) return echo + "'s blast";
    const std::string whom = rift.subject < sim.entities().size() ? sim.nameOf(rift.subject) : "someone";
    return echo + (command.type == sim::CommandType::Hold ? "'s hold on " : "'s release of ") + whom;
}

// Shows what is coming or open, and returns true if asked to take the cause of it back.
bool riftNotice(const sim::Simulation& sim, const sim::RiftWatch::State& state, float middle, float top) {
    if (state.stage == sim::RiftWatch::Stage::Calm) return false;
    const sim::Rift& rift = state.rift;
    if (rift.track >= sim.echoTracks().size() || rift.command >= sim.echoTracks()[rift.track].commands.size()) {
        return false;
    }
    const bool open = state.stage == sim::RiftWatch::Stage::Open;
    ImGui::SetNextWindowPos({middle, top}, ImGuiCond_Always, {0.5f, 0});
    ImGui::Begin("##rift", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove);
    const std::string action = echoAction(sim, rift);
    const char* outcome = rift.why == sim::RiftWhy::NotDone ? "can no longer happen" : "comes out differently";
    const auto seconds = [](std::uint32_t ticks) { return static_cast<double>(ticks) / sim::kTicksPerSecond; };
    if (open) {
        ImGui::TextColored({1, 0.45f, 0.4f, 1}, "TIME RIFT");
        ImGui::Text("%s %s (at %.1f s).", action.c_str(), outcome, seconds(rift.tick));
    } else {
        ImGui::TextColored({1, 0.85f, 0.35f, 1}, "A rift is coming in %.1f s",
                           seconds(rift.tick > sim.tick() ? rift.tick - sim.tick() : 0));
        ImGui::Text("%s %s, unless you undo what you did.", action.c_str(), outcome);
    }
    const bool back = ImGui::Button("Take it back (Backspace)") ||
                      (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Backspace, false));
    ImGui::SetItemTooltip("Goes back to just before what you did at %.1f s.", seconds(state.cause));
    ImGui::End();
    return back;
}

}  // namespace
