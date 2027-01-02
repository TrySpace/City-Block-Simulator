#pragma once

// The bar under the map: transport buttons and the timeline.
// Part of the viewer, which is built as one file: main.cpp includes the last of these parts,
// and each part the one before it.
#include "side_panel.h"

namespace {

// The transport buttons are drawn, so that they do not depend on the font having symbols.
enum class Icon { Start, Back, Play, Pause, Forward, Restart };

bool iconButton(const char* id, Icon icon, const char* tooltip, float width = 34) {
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const ImVec2 size{ui(width), ui(28)};
    const bool clicked = ImGui::Button(id, size);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tooltip);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImU32 ink = IM_COL32(235, 240, 250, 255);
    const ImVec2 c{at.x + size.x / 2, at.y + size.y / 2};
    // A triangle pointing right (+1) or left (-1), its middle at x.
    const auto arrow = [&](float x, float towards) {
        draw->AddTriangleFilled({x - ui(4) * towards, c.y - ui(7)}, {x + ui(5) * towards, c.y},
                                {x - ui(4) * towards, c.y + ui(7)}, ink);
    };
    const auto bar = [&](float x) { draw->AddRectFilled({x - ui(2), c.y - ui(7)}, {x + ui(2), c.y + ui(7)}, ink); };
    switch (icon) {
        case Icon::Start: bar(c.x - ui(6)); arrow(c.x + ui(3), -1); break;
        case Icon::Back: arrow(c.x - ui(5), -1); arrow(c.x + ui(5), -1); break;
        case Icon::Play: arrow(c.x, 1); break;
        case Icon::Pause: bar(c.x - ui(4)); bar(c.x + ui(4)); break;
        case Icon::Forward: arrow(c.x - ui(5), 1); arrow(c.x + ui(5), 1); break;
        case Icon::Restart:  // a circle with an arrow head
            draw->PathArcTo(c, ui(7), -0.6f, 4.3f, 20);
            draw->PathStroke(ink, 0, ui(2));
            draw->AddTriangleFilled({c.x + ui(2), c.y - ui(10)}, {c.x + ui(9), c.y - ui(5)}, {c.x + ui(2), c.y - ui(1)},
                                    ink);
            break;
    }
    return clicked;
}

// What the time bar asks the main loop to do.
struct Transport {
    std::optional<std::uint32_t> seek;
    bool restart = false;
    int event = -1;  // the incident whose mark is under the mouse
    int echo = -1;   // the Echo whose line was clicked
};

constexpr std::size_t kEchoRows = 4;  // on show; the rest scroll
constexpr float kEchoRow = 15;

// How much taller the bar is for the Echoes' own lines.
float echoLinesHeight(const sim::Simulation& sim) {
    const std::size_t rows = std::min(sim.echoTracks().size(), kEchoRows);
    return rows ? ui(kEchoRow) * static_cast<float>(rows) + ui(6) : 0;
}

// When an Echo's loop was ended: when it was told to, or where the loop ran out.
std::uint32_t endOf(const sim::Track& track) {
    for (const sim::Command& command : track.commands) {
        if (command.type == sim::CommandType::EndLoop) return command.tick;
    }
    return track.length;
}

constexpr ImU32 kEndMark = IM_COL32(255, 77, 230, 255);

// A line for each Echo under the bar, on the same scale; a click follows that Echo.
int echoLines(const sim::Simulation& sim, int followed, float left, float width, std::uint32_t total) {
    const auto tracks = sim.echoTracks();
    if (tracks.empty()) return -1;
    int clicked = -1;
    ImGui::SetCursorScreenPos({left, ImGui::GetCursorScreenPos().y + ui(4)});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 0});
    const float height = ui(kEchoRow) * static_cast<float>(std::min(tracks.size(), kEchoRows));
    // The scroll bar takes room on the right; the lines keep the scale of the bar above.
    ImGui::BeginChild("echoes", {width + ImGui::GetStyle().ScrollbarSize, height});
    const auto xAt = [&](std::uint32_t tick) {
        return left + width * static_cast<float>(tick) / static_cast<float>(total);
    };
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(tracks.size()), ui(kEchoRow));
    while (clipper.Step()) {
        for (int e = clipper.DisplayStart; e < clipper.DisplayEnd; ++e) {
            const sim::Track& track = tracks[static_cast<std::size_t>(e)];
            const ImVec2 at = ImGui::GetCursorScreenPos();
            ImGui::PushID(e);
            if (ImGui::InvisibleButton("echo", {width, ui(kEchoRow)})) clicked = e;
            ImGui::PopID();
            const bool on = e == followed, over = ImGui::IsItemHovered();
            ImDrawList* draw = ImGui::GetWindowDrawList();
            const float top = at.y + ui(2), bottom = at.y + ui(kEchoRow) - ui(1), end = xAt(endOf(track));
            draw->AddRectFilled({left, top}, {left + width, bottom}, IM_COL32(45, 50, 60, over ? 255 : 170));
            draw->AddRectFilled({left, top}, {end, bottom}, IM_COL32(150, 110, 220, on ? 230 : over ? 170 : 110));
            if (on) draw->AddRect({left, top}, {left + width, bottom}, IM_COL32(255, 255, 255, 230));
            for (const sim::Command& command : track.commands) {
                if (!command.touchesWorld()) continue;
                const float px = xAt(command.tick);
                draw->AddLine({px, top}, {px, bottom}, IM_COL32(255, 90, 90, 255), ui(2));
            }
            draw->AddRectFilled({end - ui(2), at.y}, {end + ui(2), at.y + ui(kEchoRow)}, kEndMark);
            draw->AddLine({xAt(sim.tick()), at.y}, {xAt(sim.tick()), at.y + ui(kEchoRow)}, IM_COL32(255, 255, 255, 200));
            char name[24];
            std::snprintf(name, sizeof name, "Echo %d", e + 1);
            draw->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 0.85f, {left + ui(4), top}, IM_COL32(245, 240, 255, 255), name);
            if (over) {
                ImGui::SetTooltip("%s: loop ended at %.2f s. Click to %s.", name,
                                  static_cast<double>(endOf(track)) / sim::kTicksPerSecond, on ? "let go" : "follow");
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    return clicked;
}

// The player under the map: transport buttons and playback speed, then the loop as a bar
// with seconds above, ticks below and red marks where a player changed the world.
Transport timeBar(const sim::Simulation& sim, bool& paused, float& speed, bool& autoplay, bool& bounce, float x, float width, float top,
                  int hoverEvent, int followedEcho) {
    Transport result;
    std::optional<std::uint32_t>& target = result.seek;
    ImGui::SetNextWindowPos({x, top});
    ImGui::SetNextWindowSize({width, kTimeBarHeight});
    ImGui::Begin("Time", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                                      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar);
    const std::uint32_t total = sim.loopTicks(), now = sim.tick(), last = total - 1;
    constexpr std::uint32_t kSecond = sim::kTicksPerSecond;
    if (iconButton("##restart", Icon::Restart, "Restart the world (clears Echoes)")) result.restart = true;
    ImGui::SameLine(0, ui(16));
    if (iconButton("##start", Icon::Start, "Back to the start of the loop")) target = 0;
    ImGui::SameLine();
    if (iconButton("##back", Icon::Back, "Back 1 s")) target = now > kSecond ? now - kSecond : 0;
    ImGui::SameLine();
    if (iconButton("##play", paused ? Icon::Play : Icon::Pause, paused ? "Play (space)" : "Pause (space)", 48)) {
        paused = !paused;
    }
    ImGui::SameLine();
    if (iconButton("##forward", Icon::Forward, "Forward 1 s")) target = std::min(now + kSecond, last);
    ImGui::SameLine(0, ui(16));
    ImGui::SetNextItemWidth(ui(90));
    ImGui::SliderFloat("##speed", &speed, 0.5f, 32, speed < 1 ? "speed 0.5x" : "speed %.0fx", ImGuiSliderFlags_Logarithmic);
    speed = viewer::playbackSpeed(speed);
    ImGui::SameLine(0, ui(12));
    ImGui::Checkbox("autoplay", &autoplay);
    ImGui::SetItemTooltip("Whatever loads the world again (opening, picking a level, F5, restart, changed settings) runs on by itself,\nplaying a level's solution where it has one. Off: it loads paused.");
    ImGui::SameLine(0, ui(12));
    ImGui::Checkbox("bounce", &bounce);
    ImGui::SetItemTooltip("At the end of the loop, or of a level, plays backwards to the start, then forwards, over and over.\nMoving takes over.");
    ImGui::SameLine(0, ui(16));
    const std::uint32_t days = sim.config().days, allSeconds = sim.config().loopSeconds * days;
    if (days > 1) {  // first, so that a narrow window does not cut it off
        ImGui::Text("day %u/%u", now / (total / days) + 1, days);
        ImGui::SameLine(0, ui(12));
    }
    // What the clock shows at a second of the loop, for a level that has one.
    const sim::MapData* level = sim.map();
    const bool clock = level && level->clockStart >= 0;
    const auto hourText = [&](char* text, std::size_t room, double second) {
        const double day = sim.config().loopSeconds;
        const auto into = static_cast<int>((second - day * static_cast<int>(second / day)) / day * level->clockMinutes);
        const int minutes = (level->clockStart + into) % (24 * 60);
        std::snprintf(text, room, "%02d:%02d", minutes / 60, minutes % 60);
    };
    if (clock) {
        char text[8];
        hourText(text, sizeof text, static_cast<double>(now) / kSecond);
        ImGui::TextColored({1, 0.9f, 0.35f, 1}, "%s", text);
        ImGui::SameLine(0, ui(12));
    }
    ImGui::Text("%.2f / %u s    tick %u / %u    loop %u", static_cast<double>(now) / kSecond, allSeconds, now, total,
                sim.loopsCompleted() + 1);
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float scrollRoom = sim.echoTracks().size() > kEchoRows ? ImGui::GetStyle().ScrollbarSize : 0;
    const ImVec2 size{std::max(ui(50), ImGui::GetContentRegionAvail().x - scrollRoom), ui(54)};
    ImGui::InvisibleButton("bar", size);
    const auto tickAt = [&](float mouseX) {
        const float part = std::clamp((mouseX - at.x) / size.x, 0.0f, 1.0f);
        return std::min(static_cast<std::uint32_t>(part * static_cast<float>(total) + 0.5f), last);
    };
    const auto xAt = [&](std::uint32_t tick) {
        return at.x + size.x * static_cast<float>(tick) / static_cast<float>(total);
    };
    if (target) paused = true;  // stepping through time stops it
    // A click or drag on the bar leaves it playing, and held still it plays on from there.
    if (ImGui::IsItemActivated() || (ImGui::IsItemActive() && ImGui::GetIO().MouseDelta.x != 0)) {
        target = tickAt(ImGui::GetIO().MousePos.x);
    } else if (ImGui::IsItemHovered()) {
        const std::uint32_t t = tickAt(ImGui::GetIO().MousePos.x);
        ImGui::SetTooltip("%.2f s, tick %u", static_cast<double>(t) / kSecond, t);
    }

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float barTop = at.y + ui(15), barBottom = at.y + ui(37);
    draw->AddRectFilled({at.x, barTop}, {at.x + size.x, barBottom}, IM_COL32(45, 50, 60, 255));
    draw->AddRectFilled({at.x, barTop}, {xAt(now), barBottom}, IM_COL32(60, 110, 180, 255));

    // Label every so many seconds that the numbers do not run into each other.
    std::uint32_t every = 600;
    for (const std::uint32_t seconds : {1u, 2u, 5u, 10u, 15u, 30u, 60u, 120u, 300u}) {
        if (xAt(seconds * kSecond) - at.x >= ui(45)) {
            every = seconds;
            break;
        }
    }
    const bool everySecond = xAt(kSecond) - at.x >= ui(4);
    for (std::uint32_t second = 0; second <= allSeconds; ++second) {
        const bool labelled = second % every == 0;
        if (!labelled && !everySecond) continue;
        const float px = xAt(second * kSecond);
        draw->AddLine({px, labelled ? barTop : barBottom - ui(6)}, {px, barBottom}, IM_COL32(150, 155, 165, 160));
        if (!labelled || px + ui(30) > at.x + size.x) continue;
        char text[24];
        if (clock) hourText(text, sizeof text, second);
        else std::snprintf(text, sizeof text, "%us", second);
        draw->AddText({px + ui(2), at.y}, IM_COL32(200, 200, 205, 255), text);
        std::snprintf(text, sizeof text, "%u", second * kSecond);
        draw->AddText({px + ui(2), barBottom + ui(2)}, IM_COL32(140, 140, 150, 255), text);
    }

    // Where each later day begins.
    for (std::uint32_t day = 1; day < days; ++day) {
        const float px = xAt(total / days * day);
        draw->AddLine({px, at.y}, {px, barBottom}, IM_COL32(255, 230, 90, 255), ui(2));
        char text[16];
        std::snprintf(text, sizeof text, "Day %u", day + 1);
        const ImVec2 room = ImGui::CalcTextSize(text);
        draw->AddRectFilled({px + ui(3), barTop + ui(3)}, {px + ui(7) + room.x, barTop + ui(3) + room.y}, IM_COL32(20, 22, 28, 220));
        draw->AddText({px + ui(5), barTop + ui(3)}, IM_COL32(255, 230, 90, 255), text);
    }
    const auto mark = [&](const sim::Track& track) {
        for (const sim::Command& command : track.commands) {
            if (!command.touchesWorld()) continue;
            const float px = xAt(command.tick);
            draw->AddTriangleFilled({px - ui(4), barTop}, {px + ui(4), barTop}, {px, barTop + ui(7)}, IM_COL32(255, 90, 90, 255));
        }
    };
    for (const sim::Track& track : sim.echoTracks()) mark(track);
    mark(sim.liveTrack());
    // Orange: what happens by itself, told and shown when the mouse is on its mark. A click
    // there moves through time like anywhere else on the bar.
    float nearest = ui(7);
    for (std::size_t n = 0; n < sim.incidents().size(); ++n) {
        const float px = xAt(sim.incidents()[n].tick);
        draw->AddTriangleFilled({px - ui(6), barBottom}, {px + ui(6), barBottom}, {px, barBottom - ui(10)},
                                IM_COL32(255, 170, 40, 255));
        const ImVec2 mouse = ImGui::GetMousePos();
        if (mouse.y >= barBottom - ui(12) && mouse.y <= barBottom && std::abs(mouse.x - px) < nearest) {
            nearest = std::abs(mouse.x - px);
            result.event = static_cast<int>(n);
        }
    }
    if (hoverEvent >= 0 && hoverEvent < static_cast<int>(sim.incidents().size())) result.event = hoverEvent;
    if (result.event >= 0) {
        const auto n = static_cast<std::size_t>(result.event);
        const sim::Incident& incident = sim.incidents()[n];
        const float px = xAt(incident.tick);
        draw->AddTriangle({px - ui(9), barBottom + ui(2)}, {px + ui(9), barBottom + ui(2)}, {px, barBottom - ui(14)},
                          IM_COL32(255, 255, 255, 255), ui(2));
        const auto* affected = sim.affectedBy(n);
        const std::string after = !hasHappened(sim, incident) ? "not yet"
                                  : !affected                 ? "happened"
                                  : affected->empty()         ? "prevented"
                                                              : std::to_string(affected->size()) + " affected";
        ImGui::SetTooltip("%s  %s\n%s", clockText(incident.tick).c_str(), incidentText(sim, incident).c_str(),
                          after.c_str());
    }

    // Pink: where each Echo ended its loop.
    for (const sim::Track& track : sim.echoTracks()) {
        const float px = xAt(endOf(track));
        draw->AddLine({px, barTop}, {px, barBottom}, kEndMark, ui(2));
        draw->AddQuadFilled({px, barTop - ui(1)}, {px + ui(4), barTop + ui(4)}, {px, barTop + ui(9)},
                            {px - ui(4), barTop + ui(4)}, kEndMark);
    }
    draw->AddLine({xAt(now), barTop - ui(2)}, {xAt(now), barBottom + ui(2)}, IM_COL32(255, 255, 255, 255), ui(2));
    ImGui::SetCursorScreenPos({at.x, at.y + size.y});
    result.echo = echoLines(sim, followedEcho, at.x, size.x, total);
    ImGui::End();
    return result;
}

}  // namespace
