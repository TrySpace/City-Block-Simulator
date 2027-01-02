#pragma once

// What is picked in the legend, and which entities that means.
// Part of the viewer, which is built as one file: main.cpp includes the last of these parts,
// and each part the one before it.
#include "options.h"

namespace {

// What was clicked in the legend. One pick can be made in each group (what it is, and each
// kind of status); an entity has to match all of them, and the rest is faded and left out of
// the list.
enum class By { Type, Variant, Avatar, Condition, State, Mood, Activity };
struct Pick {
    By by = By::Type;
    int value = 0;    // type, condition, state, mood bit, activity or avatar number
    int variant = 0;  // Variant: which of the type's variants
    friend bool operator==(const Pick&, const Pick&) = default;
    // Type, breed and player are one group: they all say what is meant.
    int group() const { return by <= By::Avatar ? 0 : static_cast<int>(by); }
};
struct Filter {
    std::vector<Pick> picks;
    friend bool operator==(const Filter&, const Filter&) = default;
    bool active() const { return !picks.empty(); }
    bool has(const Pick& pick) const { return std::find(picks.begin(), picks.end(), pick) != picks.end(); }
    // Picking again takes it off. Every pick has to be met, so each one narrows the selection.
    void toggle(const Pick& pick) {
        if (std::erase(picks, pick) == 0) picks.push_back(pick);
    }
    // True if the picks speak only of types and every one takes in this one: then the
    // buildings and things of that type are part of the selection.
    bool covers(const sim::Taxonomy& types, std::uint8_t type) const {
        return active() && std::all_of(picks.begin(), picks.end(), [&](const Pick& pick) {
                   return pick.by == By::Type && types.isA(type, static_cast<std::uint8_t>(pick.value));
               });
    }
};

bool matches(const sim::Simulation& sim, std::size_t i, const Pick& pick) {
    const sim::Entity& e = sim.entities()[i];
    const auto value = static_cast<std::uint8_t>(pick.value);
    switch (pick.by) {
        case By::Type: return sim.types().isA(e.type, value);
        case By::Variant:
            return e.type == value && sim.types().variantOf(e.type, e.id) ==
                                          sim.types()[value].variants[static_cast<std::size_t>(pick.variant)];
        case By::Avatar: return false;  // players are not entities
        // Health, feelings and plans are only said of the living.
        case By::Condition: return sim.types()[e.type].living && static_cast<int>(e.condition) == pick.value;
        case By::State: return sim.types()[e.type].living && static_cast<int>(e.state) == pick.value;
        case By::Mood: return (sim.moodOf(i) & value) != 0;
        case By::Activity: return e.kind == sim::EntityKind::Npc && static_cast<int>(sim.activityOf(i)) == pick.value;
    }
    return true;
}
bool matches(const sim::Simulation& sim, std::size_t i, const Filter& filter) {
    return std::all_of(filter.picks.begin(), filter.picks.end(),
                       [&](const Pick& pick) { return matches(sim, i, pick); });
}

std::string pickName(const sim::Simulation& sim, const Pick& pick) {
    switch (pick.by) {
        case By::Type: return sim.types()[static_cast<std::uint8_t>(pick.value)].name;
        case By::Variant:
            return sim.types()[static_cast<std::uint8_t>(pick.value)].variants[static_cast<std::size_t>(pick.variant)];
        case By::Avatar:
            return pick.value + 1 == static_cast<int>(sim.avatars().size()) ? "Present you"
                                                                            : "Echo " + std::to_string(pick.value + 1);
        case By::Condition: return nameOf(static_cast<sim::Condition>(pick.value));
        case By::State: return styleOf(static_cast<sim::EntityState>(pick.value)).name;
        case By::Mood:
            for (const MoodStyle& style : kMoodStyles) {
                if (style.mood == pick.value) return style.name;
            }
            break;
        case By::Activity: return kActivityNames[pick.value];
    }
    return "?";
}

// What is picked, as tags that can be taken off one by one.
void selectionTags(const sim::Simulation& sim, Filter& filter) {
    std::vector<Pick> picks = filter.picks;
    std::stable_sort(picks.begin(), picks.end(), [](const Pick& a, const Pick& b) { return a.group() < b.group(); });
    const float edge = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    for (std::size_t i = 0; i < picks.size(); ++i) {
        const std::string text = pickName(sim, picks[i]) + "  x";
        const char* joint = i == 0 ? nullptr : "and";
        const float wide = ImGui::CalcTextSize(text.c_str()).x + 2 * ImGui::GetStyle().FramePadding.x +
                           (joint ? ImGui::CalcTextSize(joint).x + gap : 0);
        if (i != 0 && ImGui::GetItemRectMax().x + gap + wide < edge) ImGui::SameLine();
        if (joint) {
            ImGui::TextDisabled("%s", joint);
            ImGui::SameLine();
        }
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::SmallButton(text.c_str())) filter.toggle(picks[i]);
        ImGui::SetItemTooltip("Take this off the selection");
        ImGui::PopID();
    }
}

// The rules of picking, so that the selection can never be empty by contradiction:
// - what something is (a type, a breed, one of you): one at a time;
// - physical state, behaviour, activity: one of each; feelings add up;
// - a status and a type that it cannot be said of do not go together.
// Picking something that cannot go with a tag takes that tag's place.
bool saysWhat(const Pick& p) { return p.group() == 0; }

// Whether a status can be said of anything of the type picked.
bool applies(const sim::Taxonomy& types, const Pick& what, const Pick& status) {
    if (what.by == By::Avatar) return false;
    const auto number = static_cast<std::uint8_t>(what.value);
    if (status.by == By::Activity) {
        const std::uint8_t npc = types.find("npc");
        return types.isA(number, npc) || types.isA(npc, number);
    }
    for (std::size_t t = 0; t < types.size(); ++t) {
        const auto type = static_cast<std::uint8_t>(t);
        if (types[type].simulated && types[type].living && types.isA(type, number)) return true;
    }
    return false;
}

bool goTogether(const sim::Taxonomy& types, const Pick& a, const Pick& b) {
    if (saysWhat(a) && saysWhat(b)) return false;
    if (saysWhat(a)) return applies(types, a, b);
    if (saysWhat(b)) return applies(types, b, a);
    return a.by != b.by || a.by == By::Mood;
}

// Adds a pick, in place of any it cannot go with; picking it again takes it off.
void choose(const sim::Taxonomy& types, Filter& filter, const Pick& pick) {
    if (!filter.has(pick)) {
        std::erase_if(filter.picks, [&](const Pick& other) { return !goTogether(types, other, pick); });
    }
    filter.toggle(pick);
}

// A status is left out of the legend while the living thing picked can never have it (what
// creatures are about, say). With something picked that has no status at all, such as a
// building, they all stay, and picking one takes its place.
bool outOfReach(const sim::Taxonomy& types, const Filter& filter, const Pick& status) {
    if (saysWhat(status)) return false;
    for (const Pick& what : filter.picks) {
        if (!saysWhat(what)) continue;
        const Pick living{By::Condition, 0};
        return applies(types, what, living) && !applies(types, what, status);
    }
    return false;
}

// What picking this would do to the selection, in words.
std::string pickEffect(const sim::Simulation& sim, const Filter& filter, const Pick& pick) {
    if (filter.has(pick)) return "Click to take this off";
    if (!filter.active()) return "Click to select";
    std::string replaced;
    for (const Pick& other : filter.picks) {
        if (!goTogether(sim.types(), other, pick)) replaced += (replaced.empty() ? "" : ", ") + pickName(sim, other);
    }
    return replaced.empty() ? "Click to add to the selection" : "Click to swap out: " + replaced;
}

// Once something is selected, rows that add to it carry a "+" at their right edge; the
// others take a tag's place, and say "swap" when the mouse is on them.
void pickMark(const sim::Taxonomy& types, const Filter& filter, const Pick& pick) {
    if (!filter.active() || filter.has(pick)) return;
    const bool swaps = std::any_of(filter.picks.begin(), filter.picks.end(),
                                   [&](const Pick& other) { return !goTogether(types, other, pick); });
    if (swaps && !ImGui::IsItemHovered()) return;
    const char* text = swaps ? "swap" : "+";
    const float edge = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    ImGui::GetWindowDrawList()->AddText({edge - ImGui::CalcTextSize(text).x - ui(4), ImGui::GetItemRectMin().y},
                                        swaps ? IM_COL32(255, 180, 70, 255) : IM_COL32(120, 220, 140, 255), text);
}

}  // namespace
