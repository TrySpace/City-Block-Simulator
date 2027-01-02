// The notice over the map when what you did changes something for an Echo, and while you
// resolve that by being the Echo.
#pragma once

#include "time_bar.h"

namespace {

// The version of the player the keys move: the present one, or the Echo being resolved.
const sim::Avatar& you(const sim::Simulation& sim) {
    const sim::Resolution* redo = sim.resolving();
    return sim.avatars()[redo ? redo->track : sim.avatars().size() - 1];
}

// Close enough, of a kind that can be taken over, and in a state to be.
bool canPossess(const sim::Simulation& sim, std::size_t index) {
    const sim::Entity& entity = sim.entities()[index];
    const sim::Vec3i at = sim.positions()[index], from = you(sim).position;
    return sim.types()[entity.type].possessable && entity.condition != sim::Condition::Dead &&
           entity.state != sim::EntityState::Possessed && entity.state != sim::EntityState::Held &&
           entity.state != sim::EntityState::Knocked && sim::floorOf(at) == sim::floorOf(from) &&
           sim::distance(at, {from.x, from.y, at.z}) <= sim.config().possessReach;
}

std::optional<std::size_t> nearestBody(const sim::Simulation& sim) {
    std::optional<std::size_t> best;
    std::int64_t nearest = sim.config().possessReach;
    for (std::size_t i = 0; i < sim.entities().size(); ++i) {
        if (!canPossess(sim, i)) continue;
        const std::int64_t away = sim::distance(sim.positions()[i], you(sim).position);
        if (away <= nearest) nearest = away, best = i;
    }
    return best;
}

// What an action of an Echo is, in words.
std::string echoAction(const sim::Simulation& sim, const sim::Command& command, std::uint32_t track) {
    const std::string echo = "Echo " + std::to_string(track + 1);
    if (command.type == sim::CommandType::Explode) return echo + "'s blast";
    if (command.type == sim::CommandType::Drop) return echo + "'s rock";
    if (command.type == sim::CommandType::Leave) return echo + "'s leaving of a body";
    if (command.type == sim::CommandType::Possess) {
        const auto body = static_cast<std::size_t>(command.a);
        return echo + "'s possession of " + (body < sim.entities().size() ? sim.nameOf(body) : std::string("someone"));
    }
    if (command.type == sim::CommandType::Lift) return echo + "'s picking up of a rock";
    if (command.type == sim::CommandType::PickUp) return echo + "'s picking up of the block";
    if (command.type == sim::CommandType::PutDown) return echo + "'s putting down of the block";
    const auto whom = static_cast<std::size_t>(command.a);
    return echo + (command.type == sim::CommandType::Hold ? "'s hold on " : "'s release of ") +
           (whom < sim.entities().size() ? sim.nameOf(whom) : std::string("someone"));
}

enum class RiftChoice : std::uint8_t { None, TakeBack, Resolve, GiveUp, Undo, Keep };

double secondsOf(std::uint32_t ticks) { return static_cast<double>(ticks) / sim::kTicksPerSecond; }

void beginRiftWindow(float middle, float top) {
    ImGui::SetNextWindowPos({middle, top}, ImGuiCond_Always, {0.5f, 0});
    ImGui::Begin("##rift", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove);
}

bool riftKey(ImGuiKey key) { return !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(key, false); }

// Your present self waits in a bubble of its own while you are an Echo.
void drawBubble(const MapView& view, const sim::Vec3i& at) {
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    const SDL_FPoint c = view.toScreen(at);
    const float size = std::max(ui(22), 2'500 * view.pixelsPerMillimetre);
    draw->AddCircleFilled({c.x, c.y}, size, IM_COL32(150, 215, 255, 55));
    draw->AddCircle({c.x, c.y}, size, IM_COL32(190, 235, 255, 220), 0, ui(2));
    draw->AddCircle({c.x - size * 0.22f, c.y - size * 0.25f}, size * 0.45f, IM_COL32(255, 255, 255, 60), 0, ui(1.5f));
}

// What is left to do as the Echo, and marks on the map for it and for where it has to be.
RiftChoice resolvingNotice(const sim::Simulation& sim, const MapView& view, float middle, float top) {
    const sim::Resolution& resolution = *sim.resolving();
    const sim::Vec3i here = sim.avatars()[resolution.track].position;
    const sim::Vec3i there = sim::walkedAt(sim.config(), resolution.original, sim.tick());
    const double away = static_cast<double>(sim::distance(here, there)) / 1000;

    drawBubble(view, sim.avatars().back().position);
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    const SDL_FPoint self = view.toScreen(here), mark = view.toScreen(there);
    draw->AddCircle({self.x, self.y}, ui(14), IM_COL32(255, 255, 255, 230), 0, ui(2.5f));
    draw->AddCircle({mark.x, mark.y}, ui(9), IM_COL32(190, 140, 255, 255), 0, ui(2.5f));
    if (away * 1000 > sim.config().sameSpot) draw->AddLine({self.x, self.y}, {mark.x, mark.y}, IM_COL32(190, 140, 255, 130), ui(1.5f));

    beginRiftWindow(middle, top);
    ImGui::TextColored({0.75f, 0.6f, 1, 1}, "You are Echo %u. Space plays.", resolution.track + 1);
    const sim::Play* play = sim.play();
    if (resolution.command == sim::kNoCommand && play && play->mendOn >= 0) {
        ImGui::Text("Go back to %s and stand on it, as it did.",
                    sim.map()->things[static_cast<std::size_t>(play->mendOn)].name.c_str());
    } else if (resolution.command == sim::kNoCommand) {
        ImGui::TextUnformatted("Get round what is in its way, then catch up with where it went.");
    }
    if (!resolution.actions.empty()) ImGui::TextUnformatted("Do again what it did:");
    for (const sim::Resolution::Action& action : resolution.actions) {
        const sim::Command& command = resolution.original.commands[action.command];
        const std::string text = echoAction(sim, command, resolution.track);
        ImGui::TextColored(action.met ? ImVec4{0.5f, 0.9f, 0.5f, 1} : ImVec4{1, 1, 1, 1}, "  %s %s (at %.1f s)%s",
                           action.met ? "done:" : "to do:", text.c_str(), secondsOf(command.tick),
                           action.command == resolution.command ? "  <- the rift" : "");
    }
    ImGui::Text("Then meet its way again (purple ring): %.1f m off.", away);
    const bool give = ImGui::Button("Give up (Backspace)") || riftKey(ImGuiKey_Backspace);
    ImGui::SetItemTooltip("Leaves the Echo as it was and takes back what you did at %.1f s.", secondsOf(resolution.cause));
    ImGui::End();
    return give ? RiftChoice::GiveUp : RiftChoice::None;
}

// Shows what is coming, open or being resolved, and returns what was chosen.
RiftChoice riftNotice(const sim::Simulation& sim, const sim::RiftWatch::State& state, const std::string& note,
                      const MapView& view, float top, bool endRefused) {
    const float middle = view.left + view.size / 2;
    if (sim.resolving()) return resolvingNotice(sim, view, middle, top);
    if (const sim::Conflict conflict = sim.conflict(); conflict.tick != 0 && sim.tick() >= conflict.tick) {
        const sim::Vec3i at = sim.avatars().back().position;
        const SDL_FPoint spot = view.toScreen(at);
        ImGui::GetBackgroundDrawList()->AddCircle({spot.x, spot.y}, ui(18), IM_COL32(255, 110, 100, 255), 0, ui(3));
        beginRiftWindow(middle, top);
        ImGui::TextColored({1, 0.45f, 0.4f, 1}, "CONFLICT DETECTED at %.1f s", secondsOf(conflict.tick));
        ImGui::TextUnformatted(conflict.walk ? "You cannot walk the way you did from here (red ring)."
                                             : "What you did next can no longer happen (red ring).");
        RiftChoice choice = RiftChoice::None;
        if (ImGui::Button("Rewind: undo what caused it (Backspace)") || riftKey(ImGuiKey_Backspace)) choice = RiftChoice::Undo;
        ImGui::SameLine();
        if (ImGui::Button("Carry on from here (Enter)") || riftKey(ImGuiKey_Enter)) choice = RiftChoice::Keep;
        ImGui::End();
        return choice;
    }
    if (state.stage == sim::RiftWatch::Stage::Calm) {
        if (note.empty()) return RiftChoice::None;
        beginRiftWindow(middle, top);
        ImGui::TextUnformatted(note.c_str());
        ImGui::End();
        return RiftChoice::None;
    }
    const sim::Rift& rift = state.rift;
    const bool blocked = rift.why == sim::RiftWhy::Blocked;
    if (rift.track >= sim.echoTracks().size() ||
        (!blocked && rift.command >= sim.echoTracks()[rift.track].commands.size())) {
        return RiftChoice::None;
    }
    beginRiftWindow(middle, top);
    const std::string action = blocked ? "Echo " + std::to_string(rift.track + 1)
                                       : echoAction(sim, sim.echoTracks()[rift.track].commands[rift.command], rift.track);
    const char* outcome = blocked && state.walked               ? "goes another way than it did"
                          : blocked                             ? "cannot walk the way it did"
                          : rift.why == sim::RiftWhy::NotDone ? "can no longer happen"
                                                                : "comes out differently";
    RiftChoice choice = RiftChoice::None;
    if (state.stage == sim::RiftWatch::Stage::Open && state.walked) {  // nothing to redo: only back
        ImGui::TextColored({1, 0.45f, 0.4f, 1}, "TIME RIFT");
        ImGui::Text("%s %s (at %.1f s), because of where you went.", action.c_str(), outcome, secondsOf(rift.tick));
    } else if (state.stage == sim::RiftWatch::Stage::Open) {
        ImGui::TextColored({1, 0.45f, 0.4f, 1}, "TIME RIFT");
        ImGui::Text("%s %s (at %.1f s).", action.c_str(), outcome, secondsOf(rift.tick));
        if (ImGui::Button("Resolve it (Enter)") || riftKey(ImGuiKey_Enter)) choice = RiftChoice::Resolve;
        ImGui::SetItemTooltip("Be that Echo from a little before, and make it come out as it did.");
        ImGui::SameLine();
    } else {
        ImGui::TextColored({1, 0.85f, 0.35f, 1}, "A rift is coming in %.1f s",
                           secondsOf(rift.tick > sim.tick() ? rift.tick - sim.tick() : 0));
        ImGui::Text("%s %s, unless you undo what you did.", action.c_str(), outcome);
    }
    if (ImGui::Button("Take it back (Backspace)") || riftKey(ImGuiKey_Backspace)) choice = RiftChoice::TakeBack;
    ImGui::SetItemTooltip("Goes back to just before what you did at %.1f s.", secondsOf(state.cause));
    if (endRefused) {
        ImGui::TextUnformatted(state.walked ? "Take it back before ending the loop."
                               : state.stage == sim::RiftWatch::Stage::Open
                                   ? "Resolve it or take it back before ending the loop."
                                   : "Take it back, or resolve it once it opens, before ending the loop.");
    }
    ImGui::End();
    return choice;
}

}  // namespace
