// A level you play: what is lit, open and labelled on the map, the message for what to do
// next, and the prompts for a rift and for having got out.
// Part of the viewer, which is built as one file: main.cpp includes the last of these parts,
// and each part the one before it.
#include "autoplay.h"
#include "rift_notice.h"

namespace {

// How far the messages have got, and whether you are out. Kept across loops.
struct PlayProgress {
    std::size_t hint = 0;
    bool won = false;

    // After every tick: a message goes once its goal, or a later one's, is reached.
    void note(const sim::Simulation& sim) {
        const sim::Play* play = sim.play();
        if (!play) return;
        if (play->strict) {  // one step at a time, and back to the rift if it was given up
            using Kind = sim::Goal::Kind;
            if (hint < play->hints.size() && play->hints[hint].until.kind == Kind::Mended && !sim.resolving() &&
                !sim.met(play->hints[hint].until) && hint > 0) {
                --hint;
            }
            if (hint < play->hints.size() && sim.met(play->hints[hint].until)) ++hint;
        } else {
            for (std::size_t k = play->hints.size(); k-- > hint;) {
                if (sim.met(play->hints[k].until)) {
                    hint = k + 1;
                    break;
                }
            }
        }
        won = sim.playState().completed;  // going back before you got out takes the box away
    }
};

// The level after this one that has a button, as a number of SimConfig::map; 0 if none.
std::uint32_t nextLevel(const sim::Simulation& sim) {
    const auto& maps = sim.types().maps();
    for (std::uint32_t m = sim.config().map + 1; m <= maps.size(); ++m) {
        if (!maps[m - 1].button.empty()) return m;
    }
    return 0;
}

void markPlay(const sim::Simulation& sim, const MapView& view) {
    const sim::Play* play = sim.play();
    if (!play || view.floor != 0) return;
    const auto& things = sim.map()->things;
    const auto& ground = sim.types()[things.front().type].colour;
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    const auto at = [&](const sim::Vec3i& p) {
        const SDL_FPoint s = view.toScreen(p);
        return ImVec2{s.x, s.y};
    };
    const auto corner = [&](const sim::MapThing& thing, int side) {
        return at({thing.at.x + side * thing.half.x, thing.at.y + side * thing.half.y, thing.at.z});
    };
    const auto label = [&](const ImVec2& middle, const std::string& text) {
        const ImVec2 size = ImGui::CalcTextSize(text.c_str());
        const ImVec2 from{middle.x - size.x / 2, middle.y - size.y / 2};
        draw->AddRectFilled({from.x - ui(3), from.y - ui(1)}, {from.x + size.x + ui(3), from.y + size.y + ui(1)},
                            IM_COL32(10, 12, 18, 190), ui(3));
        draw->AddText(from, IM_COL32(235, 240, 250, 255), text.c_str());
    };
    // A surface of the level: lit when `on`, darkened when `off`.
    const auto surface = [&](int number, bool on, bool off, const std::string& note) {
        if (number < 0) return;
        const sim::MapThing& thing = things[static_cast<std::size_t>(number)];
        const ImVec2 a = corner(thing, -1), b = corner(thing, 1);
        if (off) draw->AddRectFilled(a, b, IM_COL32(15, 16, 24, 180));
        if (on) {
            draw->AddRectFilled(a, b, IM_COL32(255, 235, 120, 130));
            draw->AddRect(a, b, IM_COL32(255, 245, 170, 255), 0, 0, ui(3));
        }
        label({(a.x + b.x) / 2, a.y - ui(10)}, thing.name + note);
    };

    for (const sim::Gate& gate : play->gates) {
        const sim::MapThing& door = things[static_cast<std::size_t>(gate.thing)];
        const ImVec2 a = at(door.points.front()), b = at(door.points.back());
        const bool open = sim.isOpen(gate.thing);
        if (open) {  // the floor shows where it stood, between its two posts
            const float width = 2 * static_cast<float>(door.radius) * view.pixelsPerMillimetre + 2;
            draw->AddLine(a, b, IM_COL32(ground[0], ground[1], ground[2], 255), width);
            draw->AddCircleFilled(a, width * 0.6f, IM_COL32(240, 140, 60, 255));
            draw->AddCircleFilled(b, width * 0.6f, IM_COL32(240, 140, 60, 255));
        }
        // Every other one higher up, so that the names of doors side by side do not run into each other.
        const float part = (&gate - play->gates.data()) % 2 ? 0.2f : 0.5f;
        label({a.x + (b.x - a.x) * part, a.y + (b.y - a.y) * part}, door.name + (open ? " (open)" : " (closed)"));
        for (const int plate : gate.plates) surface(plate, sim.pressed(plate), false, "");
    }
    const bool delivered = sim.playState().delivered;
    surface(play->socket, delivered, false, delivered ? " (filled)" : "");
    const bool dark = play->socket >= 0 && !delivered;
    surface(play->exit, false, dark, dark ? " (no power)" : "");
}

enum class PlayChoice : std::uint8_t { None, EndLoop, Restart, Continue, Autoplay, StopAutoplay, RetryLoop, EndRefused };

// What the keys do, always in the same place and at the same size; what cannot be used just now
// is dimmed, not taken away.
struct Usable {
    bool sprint = true, body = false, endLoop = false, rewind = false;
};

constexpr float kControlsStrip = 52;  // its height, before scaling

void controlsStrip(const MapView& view, const Usable& usable, bool swapMouse) {
    ImGui::SetNextWindowPos({view.left + view.size / 2, view.top + view.size + ui(3)}, ImGuiCond_Always, {0.5f, 0});
    ImGui::Begin("##controls", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoInputs);
    const auto key = [&](const char* name, const char* does, bool can, bool first = false) {
        if (!first) ImGui::SameLine(0, ui(16));
        ImGui::TextColored(can ? ImVec4{1, 0.85f, 0.45f, 1} : ImVec4{0.5f, 0.45f, 0.3f, 1}, "%s", name);
        ImGui::SameLine(0, ui(5));
        ImGui::TextColored(can ? ImVec4{0.92f, 0.94f, 0.98f, 1} : ImVec4{0.45f, 0.47f, 0.52f, 1}, "%s", does);
    };
    key("WASD", "move", true, true);
    key("Shift", "sprint", usable.sprint);
    key("E", "possess / leave", usable.body);
    key("R", "rock / block", true);
    key("Space", "pause", true);
    key("Q", "end loop", usable.endLoop, true);
    key("Backspace", "rewind", usable.rewind);
    key(swapMouse ? "Hold middle" : "Hold right", "explosion", true);
    key("+ -", "speed", true);
    ImGui::End();
}

// A loop left or begun: a small pink bubble that swells and fades, `age` from 0 to 1.
void drawPop(const MapView& view, const sim::Vec3i& at, float age) {
    const SDL_FPoint s = view.toScreen(at);
    const float size = ui(8) + ui(26) * (1 - (1 - age) * (1 - age));
    const int fade = static_cast<int>(255 * (1 - age));
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    draw->AddCircleFilled({s.x, s.y}, size, IM_COL32(255, 77, 230, fade / 2));
    draw->AddCircle({s.x, s.y}, size, IM_COL32(255, 140, 240, fade), 0, ui(2.5f));
}

// A strict level has its loop ended only at the step that says so, on the plate it means.
bool mayEndLoop(const sim::Simulation& sim, const PlayProgress& progress) {
    const sim::Play* play = sim.play();
    if (!play || !play->strict) return true;
    if (progress.hint >= play->hints.size()) return false;
    const sim::Goal& goal = play->hints[progress.hint].until;
    if (goal.kind != sim::Goal::Kind::EchoOn) return false;
    const sim::MapThing& plate = sim.map()->things[static_cast<std::size_t>(goal.target)];
    const sim::Vec3i at = sim.avatars().back().position;
    return std::abs(at.x - plate.at.x) <= plate.half.x && std::abs(at.y - plate.at.y) <= plate.half.y;
}

// A ring round what the message is about, while autoplay holds the clock for it to be read.
void markSubject(const sim::Simulation& sim, const PlayProgress& progress, const MapView& view, float pulse) {
    const sim::Play* play = sim.play();
    if (!play || progress.hint >= play->hints.size() || view.floor != 0) return;
    const sim::Goal& goal = play->hints[progress.hint].until;
    const auto ring = [&](const sim::Vec3i& at) {
        const SDL_FPoint s = view.toScreen(at);
        ImGui::GetBackgroundDrawList()->AddCircle({s.x, s.y}, ui(30) + ui(8) * pulse, IM_COL32(255, 235, 90, 255), 0, ui(4));
    };
    const auto thing = [&](int number) {
        const sim::MapThing& t = sim.map()->things[static_cast<std::size_t>(number)];
        if (t.points.empty()) return ring(t.at);
        ring({(t.points.front().x + t.points.back().x) / 2, (t.points.front().y + t.points.back().y) / 2, 0});
    };
    using Kind = sim::Goal::Kind;
    switch (goal.kind) {
        case Kind::InBody: ring(sim.positions()[static_cast<std::size_t>(goal.target)]); break;
        case Kind::Resolving:
        case Kind::Mended:  // your Echo, and what is in its way
            ring(sim.avatars().front().position);
            if (play->core >= 0) ring(sim.positions()[static_cast<std::size_t>(play->core)]);
            break;
        case Kind::Completed:
            if (play->exit >= 0) thing(play->exit);
            break;
        case Kind::Delivered:
            if (play->socket >= 0) thing(play->socket);
            break;
        case Kind::Placed:
            if (play->core >= 0) ring(sim.positions()[static_cast<std::size_t>(play->core)]);
            thing(goal.target);
            break;
        default: thing(goal.target); break;
    }
}

// The box at the foot of the map: always there, always the same size, its buttons always in the
// same places.
PlayChoice playNotice(const sim::Simulation& sim, const PlayProgress& progress, bool playing, bool riftComing,
                      bool playingAgain, const MapView& view) {
    const sim::Play* play = sim.play();
    if (!play) return PlayChoice::None;
    PlayChoice choice = PlayChoice::None;
    const ImVec2 button{ui(132), 0};
    const ImVec2 size{4 * button.x + 5 * ImGui::GetStyle().ItemSpacing.x,
                      4 * ImGui::GetTextLineHeightWithSpacing() + ImGui::GetFrameHeight() + 2 * ImGui::GetStyle().WindowPadding.y};
    ImGui::SetNextWindowPos({view.left + view.size / 2, view.top + view.size - ui(14)}, ImGuiCond_Always, {0.5f, 1});
    ImGui::SetNextWindowSize(size);
    ImGui::Begin("##play", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
    const float buttons = size.y - ImGui::GetFrameHeight() - ImGui::GetStyle().WindowPadding.y;
    bool missed = false;  // the moment for a rift has passed: this loop can be had again
    if (progress.won) {
        ImGui::TextColored({0.5f, 0.95f, 0.6f, 1}, "Level complete");
        if (playingAgain) ImGui::TextUnformatted("Going again in a moment. Click the map to stay.");
    } else if (progress.hint < play->hints.size()) {
        ImGui::TextDisabled("Step %zu of %zu", progress.hint + 1, play->hints.size());
        ImGui::PushTextWrapPos(0);
        const sim::Hint& hint = play->hints[progress.hint];
        missed = !hint.calm.empty() && !riftComing && !sim.resolving();
        ImGui::TextUnformatted((missed ? hint.calm : hint.say).c_str());
        ImGui::PopTextWrapPos();
    } else if (sim.tick() > 0 || sim.loopsCompleted() > 0) {  // only a bounce comes back before the end
        ImGui::TextUnformatted("Bounce: going over what was recorded. Move to take over.");
    }
    ImGui::SetCursorPosY(buttons);
    if (playing) {
        if (ImGui::Button("Stop autoplay", button)) choice = PlayChoice::StopAutoplay;
    } else if (missed && sim.loopsCompleted() > 0) {
        if (ImGui::Button("Try loop again (Q)", button) || riftKey(ImGuiKey_Q)) choice = PlayChoice::RetryLoop;
        ImGui::SetItemTooltip("Back to the start of this loop. Your Echoes stay.");
    } else if (riftComing && !progress.won) {  // a loop is not left with a rift open or coming
        if (ImGui::Button("End the loop (Q)", button) || riftKey(ImGuiKey_Q)) choice = PlayChoice::EndRefused;
    } else {
        const bool may = !progress.won && mayEndLoop(sim, progress);
        ImGui::BeginDisabled(!may);
        if (ImGui::Button("End the loop (Q)", button) || (may && riftKey(ImGuiKey_Q))) choice = PlayChoice::EndLoop;
        ImGui::EndDisabled();
    }
    ImGui::SameLine();
    if (ImGui::Button("Play again (F5)", button) || riftKey(ImGuiKey_F5)) choice = PlayChoice::Restart;
    ImGui::SameLine();
    const std::uint32_t next = nextLevel(sim);
    ImGui::BeginDisabled(next == 0);
    if (ImGui::Button("Next level", button) || (next != 0 && progress.won && riftKey(ImGuiKey_Enter))) {
        choice = PlayChoice::Continue;
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(playing || play->solution.empty());
    if (ImGui::Button("Autoplay", button)) choice = PlayChoice::Autoplay;
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Loads the level from its start and plays it to the end, at your speed. A movement key takes over.");
    ImGui::End();
    return choice;
}

}  // namespace
