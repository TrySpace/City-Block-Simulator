#pragma once

// The right panel: settings, events and what it asks of the main loop.
// Part of the viewer, which is built as one file: main.cpp includes the last of these parts,
// and each part the one before it.
#include "inspect_panel.h"

namespace {

// Sets a map in the settings, with what it brings: its size, the number it was laid out for and
// perhaps a day length of its own, which leaving it gives back.
void chooseMap(viewer::Settings& draft, const sim::Simulation& sim, const viewer::Settings& defaults, std::uint32_t m) {
    const auto& maps = sim.types().maps();
    draft.sim.map = m;
    const auto before = sim.config().map;
    if (before > 0 && before <= maps.size() && maps[before - 1].daySeconds) {
        draft.sim.loopSeconds = defaults.sim.loopSeconds;
    }
    if (m == 0 || m > maps.size()) return;
    draft.sim.mapSizeMetres = maps[m - 1].sizeMetres;
    draft.sim.entityCount = maps[m - 1].entities;
    if (maps[m - 1].daySeconds) draft.sim.loopSeconds = maps[m - 1].daySeconds;
}

// The right-hand panel, one column: the debug controls, and under them what is looked into.
// `reveal` opens the inspector; the panel is not scrolled.
// What the side panel asks the main loop to do.
struct PanelResult {
    std::optional<std::uint32_t> seek;  // go to this tick
    bool apply = false;  // settings in `draft` should be used
    bool reset = false;  // go back to defaults
    bool setDefault = false;  // what is set now is what resets go back to
    bool factory = false;     // forget that, and reset to what the program came with
    std::optional<int> scenario;
    int blasts = 0;           // random explosions asked for
    bool largeBlasts = false;
    bool save = false, load = false;
    std::uint32_t level = 0;     // a map picked to be loaded anew, as a map number
    std::vector<sim::Command> commands;  // interactions to carry out
};

// A row of buttons with ready values. True if one was clicked.
template <typename T, std::size_t N>
bool presets(const char* id, const std::pair<const char*, T> (&values)[N], T& value) {
    bool clicked = false;
    ImGui::PushID(id);
    for (std::size_t i = 0; i < N; ++i) {
        if (i) ImGui::SameLine();
        const bool on = value == values[i].second;
        if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        if (ImGui::SmallButton(values[i].first) && !on) {
            value = values[i].second;
            clicked = true;
        }
        if (on) ImGui::PopStyleColor();
    }
    ImGui::PopID();
    return clicked;
}

// A section of the panel that stays as it was left, also over restarts of the viewer.
bool section(const char* name, viewer::Section which, viewer::Settings& draft) {
    ImGui::SetNextItemOpen((draft.openSections >> which & 1) != 0, ImGuiCond_Always);
    const bool open = ImGui::CollapsingHeader(name);
    draft.openSections = (draft.openSections & ~(1 << which)) | (open ? 1 << which : 0);
    return open;
}

// Things to do to the world at a click. Each is a command like any other of yours, so it is
// part of your Echo.
void interactionButtons(const sim::Simulation& sim, std::vector<sim::Command>& out) {
    const auto positions = sim.positions();
    const auto entities = sim.entities();
    const sim::Avatar& you = sim.avatars().back();
    const std::int32_t edge = sim.config().mapSizeMetres * 1000;
    const std::int32_t blast = viewer::smallBlast(sim.config());
    const auto alive = [&](std::size_t i) {
        return sim.types()[entities[i].type].living && entities[i].condition != sim::Condition::Dead;
    };
    // Up to `most` of those that fit, picked at random.
    const auto some = [&](std::size_t most, auto fits) {
        std::vector<std::uint32_t> all;
        for (std::size_t i = 0; i < entities.size(); ++i) {
            if (fits(i)) all.push_back(static_cast<std::uint32_t>(i));
        }
        for (std::size_t n = 0; n < all.size() && n < most; ++n) {
            std::swap(all[n], all[n + static_cast<std::size_t>(SDL_rand(static_cast<Sint32>(all.size() - n)))]);
        }
        all.resize(std::min(all.size(), most));
        return all;
    };
    const ImVec2 wide{ui(178), 0};

    ImGui::TextDisabled("More:");
    if (ImGui::Button("Blast around you", wide)) {
        out.push_back(sim::Command::explode(you.position.x, you.position.y, blast, sim::floorOf(you.position)));
    }
    ImGui::SameLine();
    if (ImGui::Button("Blast the busiest spot", wide)) {
        // Of a few hundred of them, the one with the most others close by.
        const auto candidates = some(300, alive);
        std::size_t best = 0, most = 0;
        for (const std::uint32_t c : candidates) {
            std::size_t near = 0;
            for (std::size_t i = 0; i < entities.size(); ++i) {
                near += alive(i) && sim::distance(positions[i], positions[c]) <= blast;
            }
            if (near > most) most = near, best = c;
        }
        if (most) {
            out.push_back(sim::Command::explode(positions[best].x, positions[best].y, blast, sim::floorOf(positions[best])));
        }
    }
    if (ImGui::Button("Drop 5 rocks", wide)) {
        for (int n = 0; n < 5; ++n) {
            out.push_back(sim::Command::drop(SDL_rand(edge), SDL_rand(edge), sim::kRockRadius,
                                             sim::floorOf(you.position)));
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Pick up all rocks", wide)) {
        for (const sim::Obstacle& o : sim.obstacles()) {
            out.push_back(sim::Command::lift(o.at.x, o.at.y, sim::floorOf(o.at)));
        }
    }
    if (ImGui::Button("Hold 5 at random", wide)) {
        for (const std::uint32_t id : some(5, alive)) out.push_back(sim::Command::hold(id));
    }
    ImGui::SameLine();
    if (ImGui::Button("Let everyone go", wide)) {
        for (std::size_t i = 0; i < entities.size(); ++i) {
            if (entities[i].state == sim::EntityState::Held) {
                out.push_back(sim::Command::release(static_cast<std::uint32_t>(i)));
            }
        }
    }
    if (ImGui::Button("Into someone random", wide)) {
        const auto free = [&](std::size_t i) {
            return alive(i) && sim.types()[entities[i].type].possessable && entities[i].state == sim::EntityState::Neutral;
        };
        for (const std::uint32_t id : some(1, free)) {
            if (you.body != sim::kNoBody) out.push_back(sim::Command::leave());
            out.push_back(sim::Command::place(positions[id].x, positions[id].y));
            out.push_back(sim::Command::possess(id));
        }
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(you.body == sim::kNoBody);
    if (ImGui::Button("Leave the body", wide)) out.push_back(sim::Command::leave());
    ImGui::EndDisabled();
}

// The sections above the inspector.
void debugSections(const sim::Simulation& sim, viewer::Settings& draft, const viewer::Settings& active,
                   const viewer::Settings& defaults,
                   const Timings& timings, float zoom, const std::string& sessionNote, PanelResult& result) {
    if (section("Session", viewer::kSession, draft)) {
        result.save = ImGui::Button("Save session");
        ImGui::SameLine();
        result.load = ImGui::Button("Load session");
        ImGui::Spacing();
        result.setDefault = ImGui::Button("Set as default");
        ImGui::SetItemTooltip("Keep the settings as they are now: the Reset buttons return to these");
        ImGui::SameLine();
        result.reset = ImGui::Button("Reset all settings");
        ImGui::SetItemTooltip("Every section back to its defaults, and the world rebuilt");
        result.factory = ImGui::Button("Restore original defaults");
        ImGui::SetItemTooltip("Forget your own defaults and reset to those the program came with");
    }
    if (!sessionNote.empty()) ImGui::TextWrapped("%s", sessionNote.c_str());

    if (section("Controls", viewer::kControls, draft)) {
        ImGui::TextWrapped("%s", "WASD move, Shift: double speed.\nClick: follow or inspect; again for what is under it.\n"
                               "Esc: close what is inspected, then stop following.\n"
                               "Space: pause. Page Up / Down: floor.\nC: camera on your player.\n"
                               "R: drop a rock at the pointer, or pick it up.\n"
                               "Click someone close, or E: possess them. E again: leave.");
        const char* blast = draft.swapMouse ? "middle" : "right";
        const char* pan = draft.swapMouse ? "Right" : "Middle";
        ImGui::Text("Hold %s button: explosion.", blast);
        ImGui::Text("Wheel: zoom (%.1fx). %s drag: move.", zoom, pan);
        ImGui::Checkbox("Move with the right button", &draft.swapMouse);
        ImGui::SetItemTooltip("Swaps the two: right drag moves the map, holding the middle button makes an explosion.");
        if (ImGui::TreeNodeEx("Speed and distances", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::PushItemWidth(ui(170));
            float playerSpeed = static_cast<float>(draft.playerSpeed) / 10;
            if (ImGui::SliderFloat("Player m/s", &playerSpeed, 1, 15, "%.1f")) {
                draft.playerSpeed = static_cast<int>(playerSpeed * 10 + 0.5f);
            }
            const auto metres = [](const char* label, std::int32_t& mm, std::int32_t low, std::int32_t high) {
                float value = static_cast<float>(mm) / 1000;
                if (ImGui::SliderFloat(label, &value, static_cast<float>(low) / 1000, static_cast<float>(high) / 1000, "%.1f m",
                                       ImGuiSliderFlags_AlwaysClamp)) {
                    mm = static_cast<std::int32_t>(value * 10 + 0.5f) * 100;
                }
            };
            metres("Body reach", draft.sim.possessReach, sim::kMinPossessReach, sim::kMaxPossessReach);
            ImGui::SetItemTooltip("How close you have to be to someone to take them over");
            metres("Same spot", draft.sim.sameSpot, sim::kMinSameSpot, sim::kMaxSameSpot);
            ImGui::SetItemTooltip("How far off what an Echo does may be and still be the same, before it is a time rift");
            ImGui::PopItemWidth();
            ImGui::Checkbox("Time rifts", &draft.timeRifts);
            ImGui::SetItemTooltip("Says when what you do changes what an Echo did, and stops the clock for a rift.");
            if (ImGui::Button("Reset to defaults##speeds")) {
                draft.playerSpeed = defaults.playerSpeed;
                draft.timeRifts = defaults.timeRifts;
                draft.sim.possessReach = defaults.sim.possessReach;
                draft.sim.sameSpot = defaults.sim.sameSpot;
            }
            ImGui::TreePop();
        }
    }
    if (section("Performance and determinism", viewer::kPerformance, draft)) {
        ImGui::Text("Time %s / %s   loop %u   Echoes %zu", clockText(sim.tick()).c_str(),
                    clockText(sim.loopTicks()).c_str(), sim.loopsCompleted() + 1, sim.echoTracks().size());
        ImGui::Text("Tick  %u / %u", sim.tick(), sim.loopTicks());
        ImGui::Text("Tick %.3f ms (worst %.2f)", timings.stepMs, timings.worstMs);
        ImGui::Text("Frame %.2f ms", timings.frameMs);
        ImGui::Text("Live inputs %zu", sim.liveTrack().commands.size());
        ImGui::Text("Snapshots %zu (%.1f kB)", sim.snapshotCount(), static_cast<double>(sim.snapshotBytes()) / 1e3);
        if (const auto last = sim.lastLoopChecksum()) {
            ImGui::Text("Loop checksum  %016llx", static_cast<unsigned long long>(*last));
        } else {
            ImGui::TextDisabled("Loop checksum: after the first loop");
        }
    }
    // A replay that went wrong is always shown.
    if (sim.mismatches() != 0) ImGui::TextColored({1, 0.3f, 0.3f, 1}, "%u replay mismatches", sim.mismatches());

    if (section("Visuals", viewer::kVisuals, draft)) {
        ImGui::PushItemWidth(ui(170));
        ImGui::SliderInt("UI size", &draft.uiScale, 75, 200, "%d%%", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Of the panels and text, on top of the Windows scale of this monitor. The map is not scaled.");
        ImGui::SliderInt("Dot size", &draft.dotRadiusPixels, 1, 12);
        ImGui::SliderInt("Path width", &draft.pathWidth, 1, 8);
        ImGui::SliderInt("Echo path width", &draft.echoPathWidth, 1, 8);
        ImGui::SliderInt("Focused dot size", &draft.focusDotSize, 1, 16);
        ImGui::SliderInt("Focused path width", &draft.focusPathWidth, 1, 12);
        ImGui::PopItemWidth();
        ImGui::Checkbox("Symbols when zoomed in", &draft.mapIcons);
        ImGui::SetNextItemWidth(ui(170));
        ImGui::SliderInt("Symbol shrink", &draft.iconShrink, 0, 60, "%d%%", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("How much slower than the map dots and symbols grow as you zoom in. 0: in proportion.");
        ImGui::Checkbox("Mark the followed one's buildings", &draft.relatedBuildings);
        ImGui::Checkbox("Labelled dotted lines to them", &draft.relatedLines);
        ImGui::TextDisabled("Planned paths of:");
        ImGui::Checkbox("NPCs", &draft.allPaths);
        ImGui::SameLine();
        ImGui::Checkbox("Creatures", &draft.creaturePaths);
        ImGui::SameLine();
        ImGui::Checkbox("Objects", &draft.movingPaths);
        ImGui::SameLine();
        ImGui::Checkbox("Your trail", &draft.ownTrail);
        ImGui::SetItemTooltip("Where your present self has been this loop, as wide as the focused path");
        ImGui::SameLine();
        ImGui::Checkbox("Echoes", &draft.echoPaths);
        ImGui::Checkbox("Whole paths, not only as far as walked", &draft.wholePaths);
        ImGui::Checkbox("Highlight a path under the pointer", &draft.pathHover);
        ImGui::Checkbox("Whole path of what is highlighted", &draft.highlightWhole);
        ImGui::SetItemTooltip("Followed, pointed at, or a selection of up to 100: the part still to come, fainter.");
        if (draft.echoPaths && sim.echoTracks().empty()) ImGui::TextDisabled("No Echoes yet: finish a loop.");
        ImGui::Checkbox("VSync", &draft.vsync);
        if (ImGui::Button("Reset to defaults##visuals")) {
            draft.uiScale = defaults.uiScale;
            draft.dotRadiusPixels = defaults.dotRadiusPixels;
            draft.pathWidth = defaults.pathWidth;
            draft.echoPathWidth = defaults.echoPathWidth;
            draft.focusDotSize = defaults.focusDotSize;
            draft.focusPathWidth = defaults.focusPathWidth;
            draft.allPaths = defaults.allPaths;
            draft.creaturePaths = defaults.creaturePaths;
            draft.movingPaths = defaults.movingPaths;
            draft.echoPaths = defaults.echoPaths;
            draft.ownTrail = defaults.ownTrail;
            draft.wholePaths = defaults.wholePaths;
            draft.pathHover = defaults.pathHover;
            draft.highlightWhole = defaults.highlightWhole;
            draft.iconShrink = defaults.iconShrink;
            draft.vsync = defaults.vsync;
        }
    }

    // Enter in a field does the same as the Apply button, and so does a ready value.
    bool entered = false;
    const auto noteEnter = [&] {
        entered |= ImGui::IsItemDeactivated() && (ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                                                  ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false));
    };
    if (section("World and map", viewer::kWorld, draft)) {
        const auto pick = [&](std::uint32_t m) {
            chooseMap(draft, sim, defaults, m);
            result.level = m;
            entered = true;
        };
        ImGui::PushItemWidth(ui(210));
        const auto& maps = sim.types().maps();
        const char* current = draft.sim.map == sim::kRandomMap                    ? "Random layout (from the seed)"
                              : draft.sim.map == 0 || draft.sim.map > maps.size() ? "Open ground (random places)"
                                                                                 : maps[draft.sim.map - 1].name.c_str();
        if (ImGui::BeginCombo("Map", current)) {
            for (std::uint32_t m = 0; m <= maps.size(); ++m) {
                const char* name = m == 0 ? "Open ground (random places)" : maps[m - 1].name.c_str();
                if (ImGui::Selectable(name, draft.sim.map == m) && draft.sim.map != m) pick(m);
            }
            if (ImGui::Selectable("Random layout (from the seed)", draft.sim.map == sim::kRandomMap) &&
                draft.sim.map != sim::kRandomMap) {
                draft.sim.map = sim::kRandomMap;  // of whatever size is set, laid out by the seed
                entered = true;
            }
            ImGui::EndCombo();
        }
        // The levels to play, a click away.
        bool first = true;
        for (std::uint32_t m = 1; m <= maps.size(); ++m) {
            if (maps[m - 1].button.empty()) continue;
            if (!first) ImGui::SameLine();
            first = false;
            if (ImGui::Button(maps[m - 1].button.c_str())) pick(m);
        }
        ImGui::Checkbox("Autoplay a level when picked", &draft.autoplay);
        ImGui::SetItemTooltip("Also the one open when the viewer starts. A movement key takes over.");
        // A level says who is there and brings its own seed.
        const bool level = draft.sim.map > 0 && draft.sim.map <= maps.size() && !maps[draft.sim.map - 1].cast.empty();
        if (level) ImGui::TextDisabled("A level: people and seed are in its file.");
        ImGui::BeginDisabled(level);
        ImGui::PushItemWidth(ui(140));
        ImGui::InputScalar("##seed", ImGuiDataType_U64, &draft.sim.seed);
        noteEnter();
        ImGui::PopItemWidth();
        ImGui::SameLine();
        if (ImGui::Button("Random")) {
            draft.sim.seed = 1 + static_cast<std::uint64_t>(SDL_rand(999'999));  // short enough to retype
            entered = true;  // used at once
        }
        ImGui::SameLine();
        ImGui::TextUnformatted("Seed");

        ImGui::TextDisabled("People (restarts the world):");
        if (ImGui::RadioButton("Daily schedule", draft.sim.routine == sim::kDailyRoutine) &&
            draft.sim.routine != sim::kDailyRoutine) {
            draft.sim.routine = sim::kDailyRoutine;
            entered = true;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("Stress test (back and forth)", draft.sim.routine == sim::kStressRoutine) &&
            draft.sim.routine != sim::kStressRoutine) {
            draft.sim.routine = sim::kStressRoutine;
            entered = true;
        }

        ImGui::EndDisabled();
        ImGui::BeginDisabled(level);
        ImGui::InputScalar("Entities", ImGuiDataType_U32, &draft.sim.entityCount);
        noteEnter();
        static constexpr std::pair<const char*, std::uint32_t> kCounts[] = {
            {"100", 100}, {"300", 300}, {"1,000", 1000}, {"3,000", 3000}, {"10,000", 10000}};
        entered |= presets("entities", kCounts, draft.sim.entityCount);
        ImGui::EndDisabled();

        ImGui::InputScalar("Day (s)", ImGuiDataType_U32, &draft.sim.loopSeconds);
        noteEnter();
        static constexpr std::pair<const char*, std::uint32_t> kLoops[] = {
            {"10 s", 10}, {"60 s", 60}, {"5 min", 300}, {"15 min", 900}, {"30 min", 1800}};
        entered |= presets("loop", kLoops, draft.sim.loopSeconds);
        const std::uint32_t one = 1, most = sim::kMaxDays;
        ImGui::SliderScalar("Days", ImGuiDataType_U32, &draft.sim.days, &one, &most, "%u", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("In-game days before the loop starts again, each as long as above. Restarts the world.");
        entered |= ImGui::IsItemDeactivatedAfterEdit();
        ImGui::InputScalar("Routes a tick", ImGuiDataType_U32, &draft.sim.searchesPerTick);
        ImGui::SetItemTooltip("New paths searched on one tick; the rest wait. It changes what happens, so it restarts the world.");
        noteEnter();
        static constexpr std::pair<const char*, std::uint32_t> kRoutes[] = {
            {"4", 4}, {"12", 12}, {"24", 24}, {"48", 48}, {"no limit", sim::kMaxSearchesPerTick}};
        entered |= presets("routes", kRoutes, draft.sim.searchesPerTick);

        ImGui::BeginDisabled(draft.sim.map != 0 && draft.sim.map != sim::kRandomMap);
        ImGui::InputScalar("Size (m)", ImGuiDataType_S32, &draft.sim.mapSizeMetres);
        noteEnter();
        static constexpr std::pair<const char*, std::int32_t> kSizes[] = {
            {"50 m", 50}, {"100 m", 100}, {"200 m", 200}, {"300 m", 300}, {"500 m", 500}};
        entered |= presets("size", kSizes, draft.sim.mapSizeMetres);
        ImGui::EndDisabled();
        ImGui::PopItemWidth();
        ImGui::TextDisabled("Map, seed and size restart the world.");
        ImGui::BeginDisabled(draft.sim == active.sim);
        result.apply = ImGui::Button("Apply");
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Reset to defaults##world")) {
            const std::uint32_t events = draft.sim.events;  // set under Events of the day
            draft.sim = defaults.sim;
            draft.sim.events = static_cast<decltype(draft.sim.events)>(events);
            entered = true;
        }
    }
    result.apply |= entered && !(draft.sim == active.sim);

    if (section("Interactions", viewer::kTemplates, draft)) {
        ImGui::TextDisabled("Scenarios (restart the world):");
        for (int i = 0; i < viewer::kScenarioCount; ++i) {
            if (i % 2 != 0) ImGui::SameLine();
            if (ImGui::Button(viewer::kScenarioNames[i], {ui(178), 0})) result.scenario = i;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", viewer::kScenarioHelp[i]);
        }
        ImGui::TextDisabled("Random blasts:");
        if (ImGui::Button("One small")) result.blasts = 1;
        ImGui::SameLine();
        if (ImGui::Button("One large")) result.blasts = 1, result.largeBlasts = true;
        ImGui::SameLine();
        if (ImGui::Button("Eight in a row")) result.blasts = 8;
        interactionButtons(sim, result.commands);
    }

}

// What happens by itself. Hovering a row marks where and who; clicking it tells about it.
void eventList(const sim::Simulation& sim, const Inspect& look, viewer::Settings& draft, PanelResult& result) {
    if (!section("Events of the day", viewer::kEvents, draft)) return;
    bool on = draft.sim.events != 0;
    if (ImGui::Checkbox("Things happen (restarts the world)", &on)) {
        draft.sim.events = on ? 1 : 0;
        result.apply = true;
    }
    if (look.happened) {
        std::vector<std::size_t> changed;
        for (std::size_t i = 0; i < look.affected.size(); ++i) {
            if (look.affected[i] != 0 && look.affected[i] <= sim.tick()) changed.push_back(i);
        }
        if (ImGui::TreeNode("changed", "Changed so far (%zu)", changed.size())) {
            entityLinks(sim, look, changed);
            ImGui::TreePop();
        }
    }
    if (sim.incidents().empty()) {
        ImGui::TextDisabled(draft.sim.routine == sim::kStressRoutine ? "None in a stress test." : "None.");
    }
    for (std::size_t n = 0; n < sim.incidents().size(); ++n) {
        const sim::Incident& incident = sim.incidents()[n];
        const bool past = hasHappened(sim, incident);
        const auto* affected = sim.affectedBy(n);
        const std::string text = std::string(!past ? "     " : affected && affected->empty() ? "none " : "done ") +
                                 clockText(incident.tick) + "  " + incidentText(sim, incident);
        const int number = static_cast<int>(n);
        ImGui::PushID(number);
        const bool picked = look.event == number;
        if (ImGui::Selectable(text.c_str(), picked || look.litEvent == number)) look.event = picked ? -1 : number;
        if (ImGui::IsItemHovered()) look.hoveredEvent = number;
        ImGui::PopID();
    }
    if (look.event < 0 || look.event >= static_cast<int>(sim.incidents().size())) return;

    const auto n = static_cast<std::size_t>(look.event);
    const sim::Incident& incident = sim.incidents()[n];
    const bool past = hasHappened(sim, incident);
    ImGui::SeparatorText(incidentText(sim, incident).c_str());
    ImGui::TextWrapped("%s", incidentStory(incident.kind));
    const std::uint32_t apart = past ? sim.tick() - incident.tick : incident.tick - sim.tick();
    ImGui::Text(past ? "When: %s (%s ago)" : "When: %s (in %s)", clockText(incident.tick).c_str(),
                clockText(apart).c_str());
    const int site = incident.place < 0 ? -1 : viewer::siteOfPlace(sim, incident.place);
    if (site >= 0) {
        ImGui::TextUnformatted("Where:");
        ImGui::SameLine();
        if (ImGui::SmallButton(viewer::siteName(sim, site).c_str())) look.chooseSite(site);
    } else {
        ImGui::Text("Where: a spot at %.0f, %.0f", incident.where.x / 1000.0, incident.where.y / 1000.0);
    }
    if (ImGui::Button("Go to just before")) {
        constexpr std::uint32_t kLead = 2 * sim::kTicksPerSecond;
        result.seek = incident.tick > kLead ? incident.tick - kLead : 0;
    }
    const auto people = incidentPeople(sim, n);
    const bool known = past && sim.affectedBy(n);
    if (known && people.empty()) {
        ImGui::TextUnformatted("It was prevented: nobody was hurt.");
        return;
    }
    ImGui::Text("%s (%zu)", known ? "Affected" : "The plan has in it", people.size());
    entityLinks(sim, look, std::vector<std::size_t>(people.begin(), people.end()));
}

PanelResult sidePanel(const sim::Simulation& sim, viewer::Settings& draft, const viewer::Settings& active,
                      const viewer::Settings& defaults,
                      const Inspect& look, SiteRegulars& regulars, bool reveal, const Timings& timings,
                      bool recovered, float zoom, const std::string& sessionNote, float x, float height,
                      const std::vector<std::string>& icons) {
    PanelResult result;
    beginPanel("Panel", x, kPanelWidth, height);
    ImGui::TextColored({0.4f, 1, 0.5f, 1}, "Version %s  -  %s build", CHRONO_VERSION, CHRONO_BUILD);
    if (recovered) ImGui::TextColored({1, 0.6f, 0.3f, 1}, "Last run ended unexpectedly: defaults loaded.");
    // Above the sections, so that it is always at hand.
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Highlight changes:");
    ImGui::SameLine();
    ImGui::Checkbox("Mine", &draft.fadeOthers);
    ImGui::SetItemTooltip("Once you have done something, fades everyone you have not affected");
    ImGui::SameLine();
    ImGui::Checkbox("All so far", &look.happened);
    ImGui::SetItemTooltip("Rings every event so far this loop and everyone changed, by it or by you");
    debugSections(sim, draft, active, defaults, timings, zoom, sessionNote, result);
    eventList(sim, look, draft, result);
    if (reveal) draft.openSections |= 1 << viewer::kInspect;
    if (section("Inspect", viewer::kInspect, draft)) inspectTab(sim, look, regulars, icons);
    // The panel never scrolls by itself: where the content got shorter than what is in view,
    // blank space makes up for it.
    const float keep = ImGui::GetScrollY() + ImGui::GetWindowHeight() - ImGui::GetCursorPosY() -
                       ImGui::GetStyle().WindowPadding.y;
    if (keep > 0) ImGui::Dummy({1, keep});
    ImGui::End();
    return result;
}

}  // namespace
