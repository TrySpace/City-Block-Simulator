#pragma once

// The left column: the legend and the list of entities.
// Part of the viewer, which is built as one file: main.cpp includes the last of these parts,
// and each part the one before it.
#include "draw_map.h"

namespace {

// Pins an ImGui window to a fixed rectangle.
void beginPanel(const char* title, float x, float width, float height, float top = 0) {
    ImGui::SetNextWindowPos({x, top});
    ImGui::SetNextWindowSize({width, height});
    ImGui::Begin(title, nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
}

// A large X against the right edge of the current line, closing what the panel shows.
bool closeCross(const char* tooltip) {
    const float side = ui(30);
    ImGui::SetCursorPosX(ImGui::GetContentRegionMax().x - side);
    const bool clicked = ImGui::Button("X##close", {side, side});
    ImGui::SetItemTooltip("%s", tooltip);
    return clicked;
}

// The left column, from the top: the legend, the list of entities, and the followed one.
float legendHeight(float window) { return std::max(ui(300), window * 0.40f); }
float listHeight(float window) { return std::max(ui(180), window * 0.22f); }

// How many entities each legend row stands for.
struct Counts {
    std::vector<int> types;                  // including everything under the type
    std::vector<std::vector<int>> variants;  // per type
    int condition[3] = {};
    int state[12] = {};
    int mood[4] = {};
    int activity[sim::kActivityCount] = {};
};

// The kinds of thing are counted over the whole world. Each status is counted among what is
// picked already: how many there would be with it added to the selection.
Counts countAll(const sim::Simulation& sim, const Filter& filter) {
    const sim::Taxonomy& types = sim.types();
    Counts counts;
    counts.types.assign(types.size(), 0);
    counts.variants.resize(types.size());
    for (std::size_t t = 0; t < types.size(); ++t) {
        counts.variants[t].assign(types[static_cast<std::uint8_t>(t)].variants.size(), 0);
    }
    for (std::size_t i = 0; i < sim.entities().size(); ++i) {
        const sim::Entity& e = sim.entities()[i];
        ++counts.types[e.type];
        const auto variant = types.variantOf(e.type, e.id);
        for (std::size_t v = 0; v < counts.variants[e.type].size(); ++v) {
            if (types[e.type].variants[v] == variant) ++counts.variants[e.type][v];
        }
        // A pick takes the place of one it cannot go with, so that one is left out of the
        // count for it; feelings add up, so they count within each other.
        const auto within = [&](By by) {
            return std::all_of(filter.picks.begin(), filter.picks.end(), [&](const Pick& pick) {
                return (pick.by == by && by != By::Mood) || matches(sim, i, pick);
            });
        };
        if (types[e.type].living && within(By::Condition)) ++counts.condition[static_cast<int>(e.condition)];
        if (types[e.type].living && within(By::State)) ++counts.state[static_cast<int>(e.state)];
        if (within(By::Mood)) {
            for (int m = 0; m < kMoodCount; ++m) counts.mood[m] += (sim.moodOf(i) & kMoodStyles[m].mood) != 0;
        }
        if (e.kind == sim::EntityKind::Npc && within(By::Activity)) ++counts.activity[static_cast<int>(sim.activityOf(i))];
    }
    // A map lists everything that stands on it; open ground has only its places.
    if (sim.map()) {
        for (const sim::MapThing& thing : sim.map()->things) ++counts.types[thing.type];
    } else {
        for (const sim::Place& place : sim.places()) ++counts.types[place.type];
    }
    // Children come after their parents, so one pass from the end adds everything up.
    for (std::size_t t = types.size(); t-- > 1;) {
        counts.types[types[static_cast<std::uint8_t>(t)].parent] += counts.types[t];
    }
    return counts;
}

// The legend is also the filter: a tree of everything there is, with its symbol and count.
// Clicking a row highlights what it stands for; clicking it again shows everything.
class Legend {
public:
    // True if "Reset selection" was pressed. `looking` says something is selected on the map.
    bool draw(const sim::Simulation& sim, Filter& filter, float top, float height, bool looking) {
        sim_ = &sim;
        ImGui::SetNextWindowPos({0, top});
        ImGui::SetNextWindowSize({kListWidth, height});
        ImGui::Begin("Entities list", nullptr,
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
        const Counts counts = countAll(sim, filter);
        const sim::Taxonomy& types = sim.types();
        // Always in the same place: takes off the tags and lets go of what is selected.
        ImGui::BeginDisabled(!filter.active() && !looking);
        const bool reset = ImGui::Button("Reset selection", {-FLT_MIN, 0});
        ImGui::EndDisabled();
        if (reset) filter = {};
        // A place of a fixed height for what is picked, so that nothing under it moves when
        // something is picked or let go. More than fits scrolls.
        ImGui::BeginChild("tags", {0, 2 * ImGui::GetTextLineHeightWithSpacing()});
        selectionTags(sim, filter);
        ImGui::EndChild();
        if (hideEmpty) ImGui::Checkbox("Hide rows with 0", hideEmpty);
        ImGui::Separator();
        // The kinds of thing, and under them, apart, what a selection can be narrowed by: only
        // where there is more than one to tell apart.
        std::size_t living = 0;
        for (const sim::Entity& e : sim.entities()) living += types[e.type].living;
        const bool narrowing = living > 1 || std::any_of(filter.picks.begin(), filter.picks.end(), [](const Pick& p) {
                                   return p.by != By::Type && p.by != By::Variant && p.by != By::Avatar;
                               });
        ImGui::BeginChild("tree", {0, ImGui::GetContentRegionAvail().y * (narrowing ? 0.52f : 1.0f)});

        // Dynamic: what can change place by itself, and you. Fixed: what stays where it is.
        std::vector<std::uint8_t> dynamic, fixed;
        const auto moves = [&](std::uint8_t t) {
            return types[t].simulated && types[t].kind != sim::EntityKind::StaticObject;
        };
        for (const std::uint8_t child : types[0].children) {
            const auto& under = types[child].children;
            if (moves(child)) dynamic.push_back(child);
            else if (std::none_of(under.begin(), under.end(), moves)) fixed.push_back(child);
            else for (const std::uint8_t c : under) (moves(c) ? dynamic : fixed).push_back(c);
        }
        const bool dynamicOpen = branch("dynamic", "Dynamic", filter, std::nullopt, true);
        if (dynamicOpen && branch("You", "You and your Echoes", filter, std::nullopt, true)) {
            const auto avatars = sim.avatars().size();
            const ImU32 live = IM_COL32(255, 77, 230, 255), echo = IM_COL32(190, 140, 255, 190);
            leaf("Present you", filter, {By::Avatar, static_cast<int>(avatars) - 1}, DiamondMark{live}, 1);
            for (std::size_t e = 0; e + 1 < avatars; ++e) {
                const std::string name = "Echo " + std::to_string(e + 1);
                leaf(name.c_str(), filter, {By::Avatar, static_cast<int>(e)}, DiamondMark{echo}, 1);
            }
            ImGui::TreePop();
        }
        if (dynamicOpen) {
            for (const std::uint8_t t : dynamic) typeNode(types, counts, t, filter, true);
            ImGui::TreePop();
        }
        if (branch("fixed", "Fixed", filter, std::nullopt, true)) {
            for (const std::uint8_t t : fixed) typeNode(types, counts, t, filter, true);
            ImGui::TreePop();
        }
        if (toEnd) ImGui::SetScrollHereY(1);
        ImGui::EndChild();
        if (!narrowing) {
            ImGui::End();
            return reset;
        }

        ImGui::SeparatorText("Narrow it down");
        ImGui::BeginChild("narrow");
        // A section is shown if it has a row to show.
        static constexpr sim::EntityState kPhysical[] = {sim::EntityState::Held, sim::EntityState::Knocked,
                                                         sim::EntityState::Displaced};
        static constexpr sim::EntityState kBehaviour[] = {
            sim::EntityState::Neutral, sim::EntityState::Returning, sim::EntityState::SeekingCare,
            sim::EntityState::Resting, sim::EntityState::CallingAmbulance, sim::EntityState::CallingFriend,
            sim::EntityState::GoingHome, sim::EntityState::Possessed, sim::EntityState::Confused};
        const auto any = [&](By by, int value, int count) {
            const Pick pick{by, value};
            return !outOfReach(types, filter, pick) && (count > 0 || !hidden() || filter.has(pick));
        };
        const auto anyState = [&](std::span<const sim::EntityState> states) {
            return std::any_of(states.begin(), states.end(), [&](sim::EntityState state) {
                return any(By::State, static_cast<int>(state), counts.state[static_cast<int>(state)]);
            });
        };
        bool physical = anyState(kPhysical) || any(By::Mood, sim::kSick, counts.mood[3]);
        for (int c = 0; c < 3; ++c) physical = physical || any(By::Condition, c, counts.condition[c]);
        bool emotional = false, activity = false;
        for (int m = 0; m < 3; ++m) emotional = emotional || any(By::Mood, kMoodStyles[m].mood, counts.mood[m]);
        for (int a = 0; a < sim::kActivityCount; ++a) activity = activity || any(By::Activity, a, counts.activity[a]);
        const bool behaviour = anyState(kBehaviour);
        if (!physical && !emotional && !behaviour && !activity) ImGui::TextDisabled("Nothing to narrow this by.");

        if (physical && branch("Physical", "Physical status", filter, std::nullopt, true)) {
            static constexpr const char* kNames[] = {"healthy", "injured", "dead"};
            for (int c = 0; c < 3; ++c) {
                leaf(counted(kNames[c], counts.condition[c]).c_str(), filter, {By::Condition, c}, [c](ImVec2 at) {
                    if (c == 1) lines(viewer::plusMark(), at, ui(6), kInjuredMark);
                    if (c == 2) lines(viewer::crossMark(), at, ui(6), kDeadMark);
                }, counts.condition[c]);
            }
            leaf(counted(kMoodStyles[3].name, counts.mood[3]).c_str(), filter, {By::Mood, sim::kSick},
                 [](ImVec2 at) {
                     ImGui::GetWindowDrawList()->AddRectFilled({at.x - 3, at.y - 3}, {at.x + 3, at.y + 3},
                                                               colour(kMoodStyles[3].colour));
                 }, counts.mood[3]);
            for (const auto state : kPhysical) {
                stateLeaf(counts, state, filter);
            }
            ImGui::TreePop();
        }
        if (emotional && branch("Emotional", "Emotional status", filter, std::nullopt, true)) {
            for (int m = 0; m < 3; ++m) {
                leaf(counted(kMoodStyles[m].name, counts.mood[m]).c_str(), filter,
                     {By::Mood, kMoodStyles[m].mood}, [m](ImVec2 at) {
                         ImGui::GetWindowDrawList()->AddRectFilled({at.x - 3, at.y - 3}, {at.x + 3, at.y + 3},
                                                                   colour(kMoodStyles[m].colour));
                     }, counts.mood[m]);
            }
            ImGui::TreePop();
        }
        if (behaviour && branch("Behaviour", "Current behaviour", filter, std::nullopt, true)) {
            for (const auto state : kBehaviour) {
                stateLeaf(counts, state, filter);
            }
            ImGui::TreePop();
        }
        if (activity && branch("Activity", "Activity (their plan)", filter, std::nullopt, true)) {
            for (int a = 0; a < sim::kActivityCount; ++a) {
                leaf(counted(kActivityNames[a], counts.activity[a]).c_str(), filter, {By::Activity, a},
                     [](ImVec2) {}, counts.activity[a]);
            }
            ImGui::TreePop();
        }
        if (toEnd) ImGui::SetScrollHereY(1);
        ImGui::EndChild();
        ImGui::End();
        return reset;
    }

private:
    static ImU32 colour(SDL_Color c) { return IM_COL32(c.r, c.g, c.b, c.a); }
    static void lines(const viewer::Pattern& pattern, ImVec2 c, float radius, SDL_Color tint) {
        for (const viewer::Segment& s : pattern) {
            ImGui::GetWindowDrawList()->AddLine({c.x + s.x1 * radius, c.y + s.y1 * radius},
                                                {c.x + s.x2 * radius, c.y + s.y2 * radius}, colour(tint));
        }
    }
    static std::string counted(const char* name, int count) { return std::string(name) + "  " + std::to_string(count); }
    struct DiamondMark {
        ImU32 tint;
        void operator()(ImVec2 c) const {
            ImGui::GetWindowDrawList()->AddQuadFilled({c.x, c.y - ui(6)}, {c.x + ui(6), c.y}, {c.x, c.y + ui(6)}, {c.x - ui(6), c.y}, tint);
        }
    };

    // A row that opens and closes. Clicking its text picks it, if it stands for something.
    bool branch(const char* id, const std::string& text, Filter& filter, const std::optional<Pick>& pick, bool open) {
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth;
        if (pick) flags |= ImGuiTreeNodeFlags_OpenOnArrow;
        if (pick && filter.has(*pick)) flags |= ImGuiTreeNodeFlags_Selected;
        if (open) flags |= ImGuiTreeNodeFlags_DefaultOpen;
        const bool expanded = ImGui::TreeNodeEx(id, flags, "%s", text.c_str());
        if (pick) {
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", pickEffect(*sim_, filter, *pick).c_str());
            if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
                choose(sim_->types(), filter, *pick);
                // A picked row opens; letting go of it leaves it as it is.
                if (filter.has(*pick)) ImGui::GetStateStorage()->SetInt(ImGui::GetItemID(), 1);
            }
            pickMark(sim_->types(), filter, *pick);
        }
        return expanded;
    }

    bool hidden() const { return hideEmpty && *hideEmpty; }

    template <typename Symbol>
    void leaf(const char* text, Filter& filter, const Pick& pick, Symbol symbol, int count) {
        if (outOfReach(sim_->types(), filter, pick)) return;
        if (hidden() && count == 0 && !filter.has(pick)) return;  // a picked one can always be let go
        const float indent = ImGui::GetTreeNodeToLabelSpacing();
        const ImVec2 at = ImGui::GetCursorScreenPos();
        ImGui::PushID(static_cast<int>(pick.by) * 100000 + pick.value * 100 + pick.variant);
        if (ImGui::Selectable("##row", filter.has(pick))) choose(sim_->types(), filter, pick);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", pickEffect(*sim_, filter, pick).c_str());
        pickMark(sim_->types(), filter, pick);
        ImGui::PopID();
        symbol(ImVec2{at.x + indent / 2 + ui(2), at.y + ImGui::GetTextLineHeight() / 2});
        ImGui::GetWindowDrawList()->AddText({at.x + indent + ui(4), at.y}, ImGui::GetColorU32(ImGuiCol_Text), text);
    }

    void stateLeaf(const Counts& counts, sim::EntityState state, Filter& filter) {
        const StatusStyle& style = styleOf(state);
        const char* name = state == sim::EntityState::Neutral     ? "following plan"
                           : state == sim::EntityState::Returning ? "returning (new route)"
                                                                  : style.name;
        leaf(counted(name, counts.state[static_cast<int>(state)]).c_str(), filter,
             {By::State, static_cast<int>(state)},
             [&style](ImVec2 at) { lines(style.pattern, at, ui(5), style.colour); },
             counts.state[static_cast<int>(state)]);
    }

    void typeNode(const sim::Taxonomy& types, const Counts& counts, std::uint8_t number, Filter& filter,
                         bool open = false) {
        const sim::TypeInfo& type = types[number];
        const Pick pick{By::Type, number};
        const std::string text = counted(type.name.c_str(), counts.types[number]);
        const auto symbol = [&type](ImVec2 at) {
            if (type.simulated) {
                ImGui::GetWindowDrawList()->AddCircleFilled(at, ui(4), colour(colourOf(type)));
            } else {
                lines(placeMark(type.role), at, ui(5), colourOf(type));
                if (medicalRole(type.role)) lines(viewer::plusMark(), at, ui(5), colourOf(type));
            }
        };
        if (type.children.empty() && type.variants.empty()) {
            leaf(text.c_str(), filter, pick, symbol, counts.types[number]);
            return;
        }
        if (hidden() && counts.types[number] == 0 && !filter.has(pick)) return;
        if (!branch(type.id.c_str(), text, filter, pick, open)) return;
        for (const std::uint8_t child : type.children) typeNode(types, counts, child, filter);
        for (std::size_t v = 0; v < type.variants.size(); ++v) {
            leaf(counted(type.variants[v].c_str(), counts.variants[number][v]).c_str(), filter,
                 {By::Variant, number, static_cast<int>(v)}, symbol, counts.variants[number][v]);
        }
        ImGui::TreePop();
    }

    const sim::Simulation* sim_ = nullptr;  // the world being drawn

public:
    bool toEnd = false;  // scrolled to the bottom, for screenshots
    bool* hideEmpty = nullptr;  // the setting, which its box changes
};

enum ListColumn { kColumnName, kColumnX, kColumnY, kColumnZ, kColumnStatus };

// What the list remembers between frames. The order is rebuilt a few times a second, not
// every frame, so that rows can be clicked while entities move.
enum class ListTab : std::uint8_t { All, Npcs, Creatures, Selection };
struct ListView {
    ListTab tab = ListTab::All;
    Filter picked;           // in the legend
    Filter seen;             // the legend's picks last frame, to notice a new one
    int column = kColumnName;
    bool descending = false;
    bool stale = true;
    Uint64 builtAt = 0;
    std::vector<std::uint32_t> rows;  // entity indices in display order
};

void sortRows(const sim::Simulation& sim, ListView& view) {
    // One sort key per row, made once: a text part and a number part.
    struct Key {
        std::string text;
        std::int64_t number;
        std::uint32_t index;
    };
    std::vector<Key> keys;
    keys.reserve(view.rows.size());
    for (const std::uint32_t i : view.rows) {
        const sim::Entity& e = sim.entities()[i];
        Key key{{}, 0, i};
        switch (view.column) {
            case kColumnName: {
                // By name, then by number as a number: "Ada 16" before "Ada 128".
                const std::string name = sim.nameOf(i);
                key.text = name.substr(0, name.rfind(' '));
                key.number = e.id;
                break;
            }
            case kColumnX: key.number = sim.positions()[i].x; break;
            case kColumnY: key.number = sim.positions()[i].y; break;
            case kColumnZ: key.number = sim.positions()[i].z + sim.liftOf(i); break;
            default: key.number = static_cast<int>(e.condition) * 100 + static_cast<int>(e.state); break;
        }
        keys.push_back(std::move(key));
    }
    const auto before = [](const Key& a, const Key& b) {
        if (a.text != b.text) return a.text < b.text;
        if (a.number != b.number) return a.number < b.number;
        return a.index < b.index;
    };
    if (view.descending) std::sort(keys.rbegin(), keys.rend(), before);
    else std::sort(keys.begin(), keys.end(), before);
    for (std::size_t row = 0; row < keys.size(); ++row) view.rows[row] = keys[row].index;
}

// Everything that is wrong or unusual with an entity, in one line.
std::string statusText(const sim::Simulation& sim, std::size_t i) {
    const sim::Entity& e = sim.entities()[i];
    if (e.condition == sim::Condition::Dead) return "dead";
    std::string text = e.condition == sim::Condition::Injured ? "hurt" : "";
    const auto add = [&](const char* word) {
        if (!text.empty()) text += ", ";
        text += word;
    };
    if (e.state != sim::EntityState::Neutral) add(styleOf(e.state).name);
    for (const MoodStyle& style : kMoodStyles) {
        if (sim.moodOf(i) & style.mood) add(style.name);
    }
    return text;
}

void entityList(const sim::Simulation& sim, ListView& view, const Filter& picked,
                std::optional<std::size_t>& selected, std::optional<std::size_t>& object, int& site,
                std::optional<std::size_t>& hovered, float height, std::optional<std::size_t>& echo) {
    beginPanel("Entity table", 0, kListWidth, listHeight(height), legendHeight(height));

    // A new pick in the legend brings up the Selection tab; dropping the last goes back.
    std::optional<bool> show;
    if (!(picked == view.seen)) show = picked.active();
    view.seen = picked;
    int chosen = 0;
    if (picked.active()) {
        for (std::size_t i = 0; i < sim.entities().size(); ++i) chosen += matches(sim, i, picked);
    }
    std::size_t npcs = 0, creatures = 0;
    for (const sim::Entity& e : sim.entities()) {
        npcs += e.kind == sim::EntityKind::Npc;
        creatures += e.kind == sim::EntityKind::Creature;
    }
    ListTab tab = view.tab;
    if (ImGui::BeginTabBar("list")) {
        const auto item = [&](const char* name, std::size_t count, ListTab which, bool bring) {
            char label[64];
            std::snprintf(label, sizeof label, "%s %zu###%s", name, count, name);
            if (ImGui::BeginTabItem(label, nullptr, bring ? ImGuiTabItemFlags_SetSelected : 0)) {
                tab = which;
                ImGui::EndTabItem();
            }
        };
        item("All", sim.entities().size(), ListTab::All, show == false);
        item("NPCs", npcs, ListTab::Npcs, false);
        item("Creatures", creatures, ListTab::Creatures, false);
        item("Selection", static_cast<std::size_t>(chosen), ListTab::Selection, show == true);
        ImGui::EndTabBar();
    }
    if (tab == ListTab::Selection && !picked.active()) {
        ImGui::TextWrapped("Nothing selected. Click rows in the legend above.");
    }

    constexpr ImGuiTableFlags kFlags = ImGuiTableFlags_Sortable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg |
                                       ImGuiTableFlags_BordersInnerV;
    if (ImGui::BeginTable("entities", 5, kFlags)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort, ui(100));
        ImGui::TableSetupColumn("X", ImGuiTableColumnFlags_WidthFixed, ui(42));
        ImGui::TableSetupColumn("Y", ImGuiTableColumnFlags_WidthFixed, ui(42));
        ImGui::TableSetupColumn("Z", ImGuiTableColumnFlags_WidthFixed, ui(30));
        ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();

        if (ImGuiTableSortSpecs* specs = ImGui::TableGetSortSpecs(); specs && specs->SpecsDirty) {
            if (specs->SpecsCount > 0) {
                view.column = specs->Specs[0].ColumnIndex;
                view.descending = specs->Specs[0].SortDirection == ImGuiSortDirection_Descending;
            }
            specs->SpecsDirty = false;
            view.stale = true;
        }
        const Uint64 now = SDL_GetTicks();
        if (view.stale || tab != view.tab || !(picked == view.picked) || now - view.builtAt > 250) {
            view.picked = picked;
            view.tab = tab;
            view.rows.clear();
            for (std::uint32_t i = 0; i < sim.entities().size(); ++i) {
                const sim::EntityKind kind = sim.entities()[i].kind;
                const bool listed = tab == ListTab::All ||
                                    (tab == ListTab::Npcs && kind == sim::EntityKind::Npc) ||
                                    (tab == ListTab::Creatures && kind == sim::EntityKind::Creature) ||
                                    (tab == ListTab::Selection && picked.active() && matches(sim, i, picked));
                if (listed) view.rows.push_back(i);
            }
            sortRows(sim, view);
            view.stale = false;
            view.builtAt = now;
        }

        // Your Echoes first; they are not entities, so they are not sorted among them.
        const auto avatars = sim.avatars();
        for (std::size_t e = 0; tab == ListTab::All && e + 1 < avatars.size(); ++e) {
            const sim::Vec3i p = avatars[e].position;
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            const std::string name = "Echo " + std::to_string(e + 1);
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(190, 140, 255, 255));
            if (ImGui::Selectable(name.c_str(), echo == e, ImGuiSelectableFlags_SpanAllColumns)) {
                echo = echo == e ? std::nullopt : std::optional<std::size_t>(e);
            }
            ImGui::PopStyleColor();
            ImGui::TableNextColumn();
            ImGui::Text("%.1f", p.x / 1000.0);
            ImGui::TableNextColumn();
            ImGui::Text("%.1f", p.y / 1000.0);
            ImGui::TableNextColumn();
            ImGui::Text("%.1f", p.z / 1000.0);
            ImGui::TableNextColumn();
        }

        ImGuiListClipper clipper;  // only the visible rows are built, so the list stays cheap
        clipper.Begin(static_cast<int>(view.rows.size()));
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const std::size_t i = view.rows[static_cast<std::size_t>(row)];
                const sim::Vec3i p = sim.positions()[i];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::PushID(static_cast<int>(i));
                if (ImGui::Selectable(sim.nameOf(i).c_str(), selected == i || object == i,
                                      ImGuiSelectableFlags_SpanAllColumns)) {
                    if (followable(sim, i)) {
                        selected = selected == i ? std::nullopt : std::optional<std::size_t>(i);
                    } else {
                        object = object == i ? std::nullopt : std::optional<std::size_t>(i);
                        site = -1;
                    }
                }
                if (ImGui::IsItemHovered()) hovered = i;
                ImGui::PopID();
                ImGui::TableNextColumn();
                ImGui::Text("%.1f", p.x / 1000.0);
                ImGui::TableNextColumn();
                ImGui::Text("%.1f", p.y / 1000.0);
                ImGui::TableNextColumn();
                ImGui::Text("%.1f", (p.z + sim.liftOf(i)) / 1000.0);  // metres up
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(statusText(sim, i).c_str());
            }
        }
        ImGui::EndTable();
    }
    ImGui::End();
}

}  // namespace
