#pragma once

// Looking into one entity or building: the followed one and what is inspected.
// Part of the viewer, which is built as one file: main.cpp includes the last of these parts,
// and each part the one before it.
#include "left_column.h"

namespace {

struct Timings {
    double worstMs = 0;  // slowest tick since the last restart or rewind
    double stepMs = 0;   // cost of one simulation tick, smoothed
    double frameMs = 0;  // whole frame, smoothed
    static void smooth(double& value, double sample) { value = value == 0 ? sample : value * 0.95 + sample * 0.05; }
};

// What is looked into. Two things at once: `selected` is the one followed (something that
// moves), and beside it either `site`, a building or thing, or `object`, an entity that
// stays put. Looking at one of those never lets go of the followed one. The hovered ones are what the pointer is on this frame, in a list or on the map.
struct Inspect {
    const sim::Simulation& sim;
    std::optional<std::size_t>& selected;
    std::optional<std::size_t>& object;
    int& site;
    std::optional<std::size_t>& hovered;
    int& hoveredSite;
    std::optional<sim::Vec3i>& spot;
    int lit = -1;  // the site hovered last frame, to mark the rows that mean it
    Filter& picked;
    std::optional<sim::Command>& command;
    std::vector<std::size_t>& crowd;  // filled by hovering the head of a list
    std::vector<int>& crowdSites;
    const sim::Taxonomy& types;
    const viewer::Comers& comers;  // to the selected place
    viewer::Settings& view;        // the draft: what of them is painted
    int& event;                    // the incident picked in the list, -1 none
    int& hoveredEvent;             // the one under the mouse in the list, -1 none
    int litEvent = -1;             // the one under the mouse on the timeline
    bool& happened;                // everything so far is highlighted
    const std::vector<std::uint32_t>& affected;  // per entity, the tick something first changed it
    int hoverStop = -1;  // for screenshots
    bool hoverFirst = false;  // likewise: as if the first list were hovered
    int* coming = nullptr;    // which group on its way is hovered: 1 next, 2 later

    void choose(std::size_t entity) const {
        if (followable(sim, entity)) selected = entity;
        else object = entity, site = -1;
    }
    void chooseSite(int chosen) const { site = chosen, object.reset(); }
};

// Residents and regulars of a building take a while to find, so they are kept.
struct SiteRegulars {
    sim::SimConfig world;
    int site = -1;
    std::vector<std::size_t> residents, workers, students;

    void find(const sim::Simulation& sim, int wanted) {
        if (wanted == site && world == sim.config()) return;
        world = sim.config();
        site = wanted;
        residents.clear();
        workers.clear();
        students.clear();
        const sim::Role role = sim.types()[viewer::siteType(sim, site)].role;
        for (std::size_t i = 0; i < sim.entities().size(); ++i) {
            if (sim.entities()[i].kind != sim::EntityKind::Npc) continue;
            if (role == sim::Role::Home && viewer::homeSiteOf(sim, i) == site) residents.push_back(i);
            if (role == sim::Role::Work && viewer::regularSiteOf(sim, i, sim::Role::Work) == site) workers.push_back(i);
            if (role == sim::Role::Study && viewer::regularSiteOf(sim, i, sim::Role::Study) == site) {
                students.push_back(i);
            }
        }
    }
};

std::string clockText(std::uint32_t tick) {
    const std::uint32_t seconds = tick / sim::kTicksPerSecond;
    char text[16];
    std::snprintf(text, sizeof text, "%u:%02u", seconds / 60, seconds % 60);
    return text;
}

void entityLink(const sim::Simulation& sim, const Inspect& look, std::size_t i, const char* before = "") {
    ImGui::PushID(static_cast<int>(i));
    const std::string text = before + sim.nameOf(i);
    if (ImGui::Selectable(text.c_str(), look.selected == i || look.object == i)) look.choose(i);
    if (ImGui::IsItemHovered()) look.hovered = i;
    ImGui::PopID();
}

void siteLink(const sim::Simulation& sim, const Inspect& look, int site, const char* before) {
    ImGui::PushID(before);
    const std::string text = before + viewer::siteName(sim, site);
    if (ImGui::Selectable(text.c_str(), look.lit == site || look.site == site)) look.chooseSite(site);
    if (ImGui::IsItemHovered()) look.hoveredSite = site;
    ImGui::PopID();
}

// A long list of entities; only the visible rows are built.
// A long list scrolls by itself, so that the panel under it stays where it is.
constexpr std::size_t kListRows = 10;
bool beginList(const char* id, std::size_t rows) {
    if (rows <= kListRows) return false;
    ImGui::BeginChild(id, {0, kListRows * ImGui::GetTextLineHeightWithSpacing()}, ImGuiChildFlags_Borders);
    return true;
}

void entityLinks(const sim::Simulation& sim, const Inspect& look, const std::vector<std::size_t>& which) {
    const bool boxed = beginList("##entities", which.size());
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(which.size()));
    while (clipper.Step()) {
        for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
            entityLink(sim, look, which[static_cast<std::size_t>(row)]);
        }
    }
    if (boxed) ImGui::EndChild();
}

// A button that picks something in the legend, and shows whether it is picked.
void pickButton(const Inspect& look, const char* text, const Pick& pick) {
    const bool on = look.picked.has(pick);
    if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
    ImGui::PushID(static_cast<int>(pick.by) * 1000 + pick.value);
    // Buttons fill the row and go on to the next one.
    const float wide = ImGui::CalcTextSize(text).x + 2 * ImGui::GetStyle().FramePadding.x;
    if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + wide <
        ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x) {
        ImGui::SameLine();
    }
    if (ImGui::SmallButton(text)) choose(look.types, look.picked, pick);
    ImGui::SetItemTooltip("%s", on ? "Picked in the legend: click to drop it" : "Pick this in the legend");
    ImGui::PopID();
    if (on) ImGui::PopStyleColor();
}

// Where a type sits in the tree, from the top down, each level a button that picks it.
void typeButtons(const sim::Simulation& sim, const Inspect& look, std::uint8_t number) {
    std::vector<std::uint8_t> path;
    for (std::uint8_t at = number; at != sim::kNoType && at != 0; at = sim.types()[at].parent) path.push_back(at);
    ImGui::TextDisabled("Group:");
    for (auto at = path.rbegin(); at != path.rend(); ++at) {
        pickButton(look, sim.types()[*at].name.c_str(), {By::Type, *at});
    }
}

// The name, large, beside the symbol of what it is.
void profileTitle(const std::string& name, const std::string& symbol, const sim::TypeInfo& type) {
    if (gFonts.symbols && !symbol.empty()) {
        ImGui::PushFont(gFonts.symbols, 34.0f);
        ImGui::TextColored({type.colour[0] / 255.0f, type.colour[1] / 255.0f, type.colour[2] / 255.0f, 1}, "%s",
                           symbol.c_str());
        ImGui::PopFont();
        ImGui::SameLine();
    }
    ImGui::BeginGroup();
    ImGui::PushFont(gFonts.bold, 21.0f);
    ImGui::TextUnformatted(name.c_str());
    ImGui::PopFont();
    ImGui::PushFont(gFonts.text, 14.0f);
    ImGui::TextDisabled("%s", type.name.c_str());
    ImGui::PopFont();
    ImGui::EndGroup();
}

void entityProfile(const sim::Simulation& sim, const Inspect& look, std::size_t i) {
    const sim::Entity& entity = sim.entities()[i];
    const sim::TypeInfo& type = sim.types()[entity.type];
    const sim::Vec3i p = sim.positions()[i];
    const auto variant = sim.types().variantOf(entity.type, entity.id);
    typeButtons(sim, look, entity.type);
    if (!variant.empty()) ImGui::Text("Kind: %.*s", static_cast<int>(variant.size()), variant.data());
    const bool held = entity.state == sim::EntityState::Held;
    if (ImGui::Button(held ? "Release" : "Hold", {ui(100), 0})) {
        look.command = held ? sim::Command::release(entity.id) : sim::Command::hold(entity.id);
    }

    ImGui::TextDisabled("Status:");
    if (type.living) {
        pickButton(look, nameOf(entity.condition), {By::Condition, static_cast<int>(entity.condition)});
        for (const MoodStyle& style : kMoodStyles) {
            if (sim.moodOf(i) & style.mood) pickButton(look, style.name, {By::Mood, style.mood});
        }
    }
    pickButton(look, entity.state == sim::EntityState::Neutral ? "following plan" : styleOf(entity.state).name,
               {By::State, static_cast<int>(entity.state)});
    if (entity.kind == sim::EntityKind::Npc) {
        const auto activity = static_cast<int>(sim.activityOf(i));
        pickButton(look, kActivityNames[activity], {By::Activity, activity});
    }

    if (const std::string room = roomAt(sim, p); !room.empty()) ImGui::Text("Now in: %s", room.c_str());

    const auto stops = viewer::itinerary(sim, i);
    const sim::Vec3i house = sim.homeOf(i);
    const int homeSite = viewer::homeSiteOf(sim, i);
    const auto spotRow = [&](const char* text, const sim::Vec3i& where) {
        ImGui::Selectable(text);
        if (ImGui::IsItemHovered()) look.spot = where;
    };
    if (type.living) {
        heading("Places");
        if (homeSite >= 0) {
            siteLink(sim, look, homeSite, "Lives in: ");
            // Towers have floors to be had: the better paid live higher. (Only said, not walked.)
            const std::uint8_t home = viewer::siteType(sim, homeSite);
            const int floors = sim.types().isA(home, sim.types().find("skyscraper"))   ? 20
                               : sim.types().isA(home, sim.types().find("apartments")) ? 6
                                                                                       : 0;
            if (floors > 0 && entity.kind == sim::EntityKind::Npc) {
                const sim::Job* job = sim.jobOf(i);
                const int pay = job ? static_cast<int>(sim::payOf(job->position)) : 0;
                const int third = floors / 3;
                ImGui::Text("Floor %d of %d", 1 + pay * third + static_cast<int>(entity.id % third), floors);
            }
        } else {
            char text[64];
            std::snprintf(text, sizeof text, "Home: a spot at %.0f, %.0f", house.x / 1000.0, house.y / 1000.0);
            spotRow(text, house);
        }
    }
    if (entity.kind == sim::EntityKind::Npc) {
        const int work = viewer::regularSiteOf(sim, i, sim::Role::Work);
        const int school = viewer::regularSiteOf(sim, i, sim::Role::Study);
        if (work >= 0) siteLink(sim, look, work, "Works at: ");
        else if (type.atHome) ImGui::TextUnformatted("Works from home");
        else ImGui::TextDisabled("No workplace");
        if (const sim::Job* job = sim.jobOf(i)) {
            const std::string company = job->company < 0 ? "their own" : sim.companyName(job->company);
            ImGui::Text("Job: %s (%s)", nameOf(job->position), company.c_str());
            ImGui::Text("Pay: %s", kPayNames[static_cast<int>(sim::payOf(job->position))]);
        }
        if (school >= 0) siteLink(sim, look, school, "Studies at: ");

        std::vector<std::size_t> friends;
        for (const std::uint32_t other : sim.friendsOf(i)) {
            if (other != sim::kNoFriend) friends.push_back(other);
        }
        const bool open = ImGui::TreeNodeEx("Friends", ImGuiTreeNodeFlags_DefaultOpen, "Friends (%zu)", friends.size());
        if (ImGui::IsItemHovered() || look.hoverFirst) look.crowd = friends;
        if (open) {
            entityLinks(sim, look, friends);
            if (friends.empty()) ImGui::TextDisabled("None.");
            ImGui::TreePop();
        }
    }

    heading("Their day (the plan)");
    if (stops.size() == 1 && stops.front().home) {
        ImGui::TextDisabled(entity.kind == sim::EntityKind::Npc ? "Stays at home this loop."
                                                                : "Stays around its spot.");
    } else {
        for (const viewer::Stop& stop : stops) {
            if (!stop.home) {
                ImGui::Text("Sets off at %s", clockText(stop.from).c_str());
                break;
            }
        }
    }
    // Changes to the plan: added where they set in, and what they cancel or delay marked.
    const auto changes = sim.changesOf(i);
    const ImVec4 changed{1.0f, 0.5f, 0.8f, 1};
    const std::uint32_t dayTicks = sim.loopTicks() / sim.config().days;
    std::size_t next = 0;  // the first change not yet listed
    const auto listChanges = [&](std::uint32_t upTo) {
        for (; next < changes.size() && changes[next].from < upTo; ++next) {
            const sim::Simulation::PlanChange& change = changes[next];
            static constexpr const char* kWhat[] = {"held back", "knocked down", "stops to call for help",
                                                    "hurt: goes for care and rests", "ill: goes for care, calls in sick",
                                                    "bad news: cancels plans, goes home", "dies: everything is cancelled",
                                                    "finds the way blocked"};
            ImGui::PushStyleColor(ImGuiCol_Text, changed);
            ImGui::TextWrapped("+ %s  %s", clockText(change.from).c_str(), kWhat[static_cast<int>(change.why)]);
            if (change.why != sim::Simulation::Upset::Died && change.until < sim.loopTicks()) {
                if (change.over) ImGui::Text("   back on plan at %s", clockText(change.until).c_str());
                else if (change.until > sim.tick() + 1) ImGui::Text("   expected back on day %u", change.until / dayTicks + 1);
            }
            ImGui::PopStyleColor();
        }
    };
    std::uint32_t listedDay = 0;
    for (std::size_t s = 0; s < stops.size(); ++s) {
        const viewer::Stop& stop = stops[s];
        if (sim.config().days > 1 && (s == 0 || stop.from / dayTicks != listedDay)) {
            listedDay = stop.from / dayTicks;
            ImGui::TextDisabled("Day %u", listedDay + 1);
        }
        listChanges(stop.from + 1);
        // Off: most of it falls in a change. Late: part of it does.
        std::uint32_t lost = 0;
        const char* reason = nullptr;
        for (const sim::Simulation::PlanChange& change : changes) {
            const std::uint32_t from = std::max(change.from, stop.from), to = std::min(change.until, stop.to);
            if (to <= from) continue;
            static constexpr const char* kWhy[] = {"held", "knocked down", "calling", "hurt", "ill", "bad news", "dead", "way blocked"};
            lost += to - from;
            reason = kWhy[static_cast<int>(change.why)];
        }
        const bool cancelled = viewer::calledOff(sim, i, stop);
        const bool now = sim.tick() >= stop.from && sim.tick() < stop.to;
        // A place too far to get to and back from in the time there is is only headed towards.
        const bool errand = stop.activity == sim::Activity::Working || stop.activity == sim::Activity::Studying ||
                            stop.activity == sim::Activity::Shopping;
        std::string where = stop.home       ? "home"
                            : stop.site >= 0 ? viewer::siteName(sim, stop.site)
                            : errand         ? "somewhere"
                                             : "out and about";
        if (!stop.reached) where = "towards " + where + ", turns back";
        if (entity.kind != sim::EntityKind::Npc && !stop.home) where = "around";
        std::string text = std::string(now ? "> " : "  ") + clockText(stop.from) + "-" + clockText(stop.to) + "  ";
        if (entity.kind == sim::EntityKind::Npc) {
            text += std::string(kActivityNames[static_cast<int>(stop.activity)]) + ": ";
        }
        text += where;
        if (reason) text += std::string(cancelled ? "  - cancelled, " : "  - changed, ") + reason;
        if (reason) ImGui::PushStyleColor(ImGuiCol_Text, cancelled ? ImVec4{0.75f, 0.4f, 0.6f, 1} : changed);
        ImGui::PushID(static_cast<int>(s));
        const bool marked = (stop.site >= 0 && look.lit == stop.site) || look.hoverStop == static_cast<int>(s);
        if (ImGui::Selectable(text.c_str(), marked) && stop.site >= 0) look.chooseSite(stop.site);
        if (reason) ImGui::PopStyleColor();
        if (reason && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", text.c_str());
        if (ImGui::IsItemHovered() || look.hoverStop == static_cast<int>(s)) {
            if (stop.site >= 0) look.hoveredSite = stop.site;
            else look.spot = stop.where;
        }
        ImGui::PopID();
    }
    listChanges(sim.loopTicks());

    // What the day has in store for them, if nobody interferes.
    for (std::size_t n = 0; n < sim.incidents().size(); ++n) {
        const sim::Incident& incident = sim.incidents()[n];
        if (std::find(incident.involved.begin(), incident.involved.end(), i) == incident.involved.end()) continue;
        const std::string text = "! " + clockText(incident.tick) + "  " + incidentText(sim, incident);
        ImGui::PushID(static_cast<int>(n));
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 170, 40, 255));
        ImGui::Selectable(text.c_str());
        ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) look.spot = incident.where;
        ImGui::PopID();
    }

    heading("Details");
    ImGui::Text("At %.1f, %.1f  floor %d  (id %u)", p.x / 1000.0, p.y / 1000.0, sim::floorOf(p), entity.id);
    // Every corner of the way: seldom wanted, so closed to begin with.
    if (ImGui::TreeNode("route", "Waypoints and ticks (%u)", entity.waypointCount)) {
        for (const sim::Waypoint& w : sim.routeOf(i)) {
            ImGui::Text("tick %5u  %7.1f %7.1f", w.tick, w.position.x / 1000.0, w.position.y / 1000.0);
        }
        ImGui::TreePop();
    }
}

void siteProfile(const sim::Simulation& sim, const Inspect& look, SiteRegulars& regulars, int site) {
    const std::uint8_t number = viewer::siteType(sim, site);
    const sim::TypeInfo& type = sim.types()[number];
    typeButtons(sim, look, number);
    if (type.role == sim::Role::Work) ImGui::Text("Company: %s", sim.companyName(site).c_str());
    const sim::MapThing* thing = sim.map() ? &sim.map()->things[static_cast<std::size_t>(site)] : nullptr;
    if (thing && thing->floors) ImGui::Text("Floors: %d", thing->floors);
    if (type.solid) ImGui::TextUnformatted("Cannot be walked through.");
    if (type.paved) ImGui::TextUnformatted("A road: preferred by walkers.");
    if (type.climb) ImGui::Text("Joins floor %d and %d.", thing ? thing->level : 0, thing ? thing->level + 1 : 1);

    regulars.find(sim, site);
    for (std::size_t place = 0; place < sim.interiors().size(); ++place) {
        const sim::Interior& in = sim.interiors()[place];
        if (in.chambers.empty() || viewer::siteOfPlace(sim, static_cast<int>(place)) != site) continue;
        if (ImGui::TreeNodeEx("rooms", 0, "Rooms (%zu)", in.chambers.size())) {
            for (std::size_t n = 0; n < in.chambers.size(); ++n) {
                std::vector<std::size_t> inside;
                for (std::size_t i = 0; i < sim.entities().size(); ++i) {
                    if (in.chamberAt(sim.positions()[i]) == static_cast<int>(n)) inside.push_back(i);
                }
                ImGui::PushID(static_cast<int>(n));
                char text[64];
                std::snprintf(text, sizeof text, "%s  (%zu here)", nameOf(in.chambers[n].kind), inside.size());
                ImGui::Selectable(text);
                if (ImGui::IsItemHovered()) look.spot = in.chambers[n].centre, look.crowd = inside;
                ImGui::PopID();
            }
            ImGui::TreePop();
        }
        break;
    }
    const auto list = [&](const char* name, const std::vector<std::size_t>& which) {
        if (which.empty()) return;
        const bool open = ImGui::TreeNodeEx(name, which.size() <= 12 ? ImGuiTreeNodeFlags_DefaultOpen : 0,
                                            "%s (%zu)", name, which.size());
        // Hovering the head of a list marks everyone in it.
        if (ImGui::IsItemHovered() || (look.hoverFirst && look.crowd.empty())) look.crowd = which;
        if (open) {
            entityLinks(sim, look, which);
            ImGui::TreePop();
        }
    };
    if (type.role != sim::Role::None && sim.map()) {
        const auto coming = [&](const char* name, const std::vector<viewer::Comer>& who, bool& painted,
                                SDL_Color colour) {
            ImGui::PushID(name);
            ImGui::PushStyleColor(ImGuiCol_CheckMark, IM_COL32(colour.r, colour.g, colour.b, 255));
            ImGui::Checkbox("##paint", &painted);
            ImGui::PopStyleColor();
            ImGui::SetItemTooltip("Paint them and their way there on the map");
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(colour.r, colour.g, colour.b, 255));
            const bool open = ImGui::TreeNodeEx("list", who.size() <= 8 ? ImGuiTreeNodeFlags_DefaultOpen : 0,
                                                "%s (%zu)", name, who.size());
            ImGui::PopStyleColor();
            if (ImGui::IsItemHovered() || (look.hoverFirst && look.crowd.empty())) {  // all of them, and their ways
                for (const viewer::Comer& comer : who) look.crowd.push_back(comer.entity);
                if (look.coming) *look.coming = &who == &look.comers.next ? 1 : 2;
            }
            if (open) {
                const bool boxed = beginList("##comers", who.size());
                for (const viewer::Comer& comer : who) {
                    const std::string text = (comer.offPlan ? "now, off plan  " : clockText(comer.arrive) + "  ");
                    entityLink(sim, look, comer.entity, text.c_str());
                }
                if (boxed) ImGui::EndChild();
                ImGui::TreePop();
            }
            ImGui::PopID();
        };
        coming("Coming here next", look.comers.next, look.view.comingNext, kNextColour);
        coming("Coming later this loop", look.comers.later, look.view.comingLater, kLaterColour);
    }
    list("Lives here", regulars.residents);
    if (!regulars.workers.empty()) {
        // By position, the head of the company first.
        std::vector<std::size_t> workers = regulars.workers;
        std::stable_sort(workers.begin(), workers.end(), [&](std::size_t a, std::size_t b) {
            const sim::Job *x = sim.jobOf(a), *y = sim.jobOf(b);
            return x && y && x->position < y->position;
        });
        const bool open = ImGui::TreeNodeEx("Works here", workers.size() <= 12 ? ImGuiTreeNodeFlags_DefaultOpen : 0,
                                            "Works here (%zu)", workers.size());
        if (ImGui::IsItemHovered()) look.crowd = workers;
        if (open) {
            const bool boxed = beginList("##workers", workers.size());
            for (const std::size_t i : workers) {
                const sim::Job* job = sim.jobOf(i);
                const std::string before = job ? std::string(nameOf(job->position)) + "  " : std::string();
                entityLink(sim, look, i, before.c_str());
            }
            if (boxed) ImGui::EndChild();
            ImGui::TreePop();
        }
    }
    list("Studies here", regulars.students);
    if (type.role != sim::Role::None) {
        std::vector<std::size_t> here;
        const sim::Vec3i centre = viewer::siteCentre(sim, site);
        for (std::size_t i = 0; i < sim.entities().size(); ++i) {
            if (!sim.types()[sim.entities()[i].type].living) continue;
            const sim::Vec3i p = sim.positions()[i];
            const bool inside = thing ? viewer::distanceToThing(*thing, p) <= 2'000 &&
                                            (thing->floors ? sim::floorOf(p) >= 0 && sim::floorOf(p) < thing->floors
                                                          : sim::floorOf(p) == thing->level)
                                      : sim::distance(centre, p) <= viewer::kAtPlace;
            if (inside) here.push_back(i);
        }
        list("Here now", here);
        if (here.empty()) ImGui::TextDisabled("Nobody here now.");
    }
}

// Everything the legend's picks stand for: buildings and things first, then entities.
void groupList(const sim::Simulation& sim, const Inspect& look) {
    ImGui::SeparatorText("Selected");
    selectionTags(sim, look.picked);
    if (!look.picked.active()) return;
    std::vector<int> sites;
    for (int s = 0; s < viewer::siteCount(sim); ++s) {
        if (look.picked.covers(sim.types(), viewer::siteType(sim, s))) sites.push_back(s);
    }
    std::vector<std::size_t> members;
    for (std::size_t i = 0; i < sim.entities().size(); ++i) {
        if (matches(sim, i, look.picked)) members.push_back(i);
    }
    ImGui::Text("%zu selected. Click one to look into it.", sites.size() + members.size());
    ImGui::Selectable("Hover here to mark them all");
    if (ImGui::IsItemHovered() || look.hoverFirst) look.crowd = members, look.crowdSites = sites;
    const bool boxed = beginList("##group", sites.size() + members.size());
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(sites.size() + members.size()));
    while (clipper.Step()) {
        for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
            if (static_cast<std::size_t>(row) >= sites.size()) {
                entityLink(sim, look, members[static_cast<std::size_t>(row) - sites.size()]);
                continue;
            }
            const int site = sites[static_cast<std::size_t>(row)];
            ImGui::PushID(site);
            siteLink(sim, look, site, "");
            ImGui::PopID();
        }
    }
    if (boxed) ImGui::EndChild();
}

void inspectTab(const sim::Simulation& sim, const Inspect& look, SiteRegulars& regulars,
                const std::vector<std::string>& icons) {
    if (look.object || look.site >= 0) {
        bool close = look.picked.active() && ImGui::SmallButton("< Back to the group");
        if (look.picked.active()) ImGui::SameLine();
        close |= closeCross("Close (Esc)");
        if (close) {
            look.object.reset();
            look.site = -1;
            return;
        }
    }
    if (look.object) {
        const std::size_t i = *look.object;
        const std::uint8_t type = sim.entities()[i].type;
        profileTitle(sim.nameOf(i), icons[type], sim.types()[type]);
        entityProfile(sim, look, i);
    } else if (look.site >= 0) {
        const std::uint8_t type = viewer::siteType(sim, look.site);
        profileTitle(viewer::siteName(sim, look.site), icons[type], sim.types()[type]);
        siteProfile(sim, look, regulars, look.site);
    } else if (look.picked.active() && std::none_of(look.picked.picks.begin(), look.picked.picks.end(),
                                                    [](const Pick& p) { return p.by == By::Avatar; })) {  // you are no group
        groupList(sim, look);
    } else {
        ImGui::TextWrapped("Click a building or a thing to inspect it here. What moves is selected "
                           "at the bottom left, and stays there while you inspect. Clicking the same spot again "
                           "picks what lies under it. A legend row lists its whole group here.");
    }
}

// Buildings and things, in a place of their own at the bottom right, so nothing above them moves.
void inspectPanel(const sim::Simulation& sim, const Inspect& look, SiteRegulars& regulars,
                  const std::vector<std::string>& icons, float x, float width, float top, float height) {
    static std::optional<std::size_t> seen;
    static int seenSite = -1;
    if (seen != look.object || seenSite != look.site) ImGui::SetNextWindowScroll({0, 0});
    seen = look.object;
    seenSite = look.site;
    beginPanel("Inspect (buildings and things)", x, width, height, top);
    inspectTab(sim, look, regulars, icons);
    ImGui::End();
}

// One of you, selected: where they are, what body they are in, and the camera on them.
void avatarProfile(const sim::Simulation& sim, std::size_t number, bool& camera) {
    const auto avatars = sim.avatars();
    const bool present = number + 1 == avatars.size();
    const sim::Avatar& avatar = avatars[number];
    const std::string name = present ? "Present you" : "Echo " + std::to_string(number + 1);
    ImGui::TextColored({0.85f, 0.6f, 1, 1}, "%s", name.c_str());
    ImGui::Text("At %.1f, %.1f m, %.1f m up", avatar.position.x / 1000.0, avatar.position.y / 1000.0,
                avatar.position.z / 1000.0);
    if (avatar.body != sim::kNoBody) ImGui::Text("In the body of %s", sim.nameOf(avatar.body).c_str());
    if (!present && number < sim.echoTracks().size()) {
        const sim::Track& track = sim.echoTracks()[number];
        std::uint32_t end = track.length;
        for (const sim::Command& command : track.commands) {
            if (command.type == sim::CommandType::EndLoop) end = command.tick;
        }
        ImGui::Text("Ended its loop at %.2f s", static_cast<double>(end) / sim::kTicksPerSecond);
    }
    if (ImGui::Button(camera ? "Camera: following" : "Camera: follow")) camera = !camera;
}

// The selected one of those that move (someone, a creature, a thing that moves, or one of you),
// always in the same place at the bottom left. Following it with the camera is a button in it.
void selectedPanel(const sim::Simulation& sim, const Inspect& look, const std::vector<std::string>& icons,
                   const std::vector<std::size_t>& history, bool& follow, float height,
                   std::optional<std::size_t>& echo, bool& ghostCamera, bool& selectedYou, bool& followPlayer) {
    const float top = legendHeight(height) + listHeight(height);
    // A new one is read from the top.
    static std::optional<std::size_t> seen;
    const bool changed = seen != look.selected;
    seen = look.selected;
    if (changed) ImGui::SetNextWindowScroll({0, 0});
    beginPanel("Selected", 0, kListWidth, height - top, top);
    // In the corner whatever is scrolled to, and first, so that nothing else takes its clicks.
    const bool avatar = (echo && *echo + 1 < sim.avatars().size()) || selectedYou;
    if (avatar && !look.selected) {
        const ImVec2 at = ImGui::GetCursorPos();
        if (closeCross("Let go (Esc)")) echo.reset(), selectedYou = false;
        ImGui::SetCursorPos(at);
        if (echo) avatarProfile(sim, *echo, ghostCamera);
        else if (selectedYou) avatarProfile(sim, sim.avatars().size() - 1, followPlayer);
        ImGui::End();
        return;
    }
    if (look.selected) {
        const ImVec2 at = ImGui::GetCursorPos();
        ImGui::SetCursorPosY(at.y + ImGui::GetScrollY());
        if (closeCross("Let go (Esc, once nothing else is inspected)")) look.selected.reset();
        ImGui::SetCursorPos(at);
    }
    const float crossWide = look.selected ? ui(30) + ImGui::GetStyle().ItemSpacing.x : 0;
    // Those followed before, to get back one let go of by a slip.
    bool any = false;
    for (const std::size_t i : history) {
        if (look.selected == i || i >= sim.entities().size()) continue;
        if (!any) ImGui::TextDisabled("Back to:");
        const std::string name = sim.nameOf(i);
        const float wide = ImGui::CalcTextSize(name.c_str()).x + 2 * ImGui::GetStyle().FramePadding.x;
        if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + wide <
            ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x - crossWide) {
            ImGui::SameLine();
        }
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::SmallButton(name.c_str())) look.selected = i;
        if (ImGui::IsItemHovered()) look.hovered = i;
        ImGui::PopID();
        any = true;
    }
    if (!look.selected) {
        std::size_t moving = 0, still = 0;
        for (std::size_t i = 0; look.picked.active() && i < sim.entities().size(); ++i) {
            if (!matches(sim, i, look.picked)) continue;
            ++(followable(sim, i) ? moving : still);
        }
        if (moving > 1) ImGui::TextWrapped("%zu in this group move: pick one in the list above.", moving);
        else if (still && !moving) ImGui::TextWrapped("Nothing in this group moves: see Inspect at the bottom right.");
        else ImGui::TextWrapped("Nothing selected. Click a person, a creature, anything else that moves, or one of you.");
        ImGui::End();
        return;
    }
    const std::size_t i = *look.selected;
    const std::uint8_t number = sim.entities()[i].type;
    ImGui::Separator();
    profileTitle(sim.nameOf(i), icons[number], sim.types()[number]);

    // What they are at, and what comes after.
    const auto stops = viewer::itinerary(sim, i);
    const auto what = [&](const viewer::Stop& stop) {
        std::string text = sim.entities()[i].kind == sim::EntityKind::Npc
                               ? kActivityNames[static_cast<int>(stop.activity)]
                               : "moving";
        if (stop.home) return text + ", home";
        if (stop.site >= 0) return text + ", " + viewer::siteName(sim, stop.site);
        return text + ", out and about";
    };
    ImGui::PushFont(gFonts.text, 16.0f);
    for (std::size_t s = 0; s < stops.size(); ++s) {
        if (sim.tick() < stops[s].from || sim.tick() >= stops[s].to) continue;
        const bool off = sim.entities()[i].state != sim::EntityState::Neutral;
        const std::string now = off ? styleOf(sim.entities()[i].state).name : what(stops[s]);
        ImGui::TextWrapped("Now: %s", now.c_str());
        std::size_t n = s + 1;
        while (n < stops.size() && viewer::calledOff(sim, i, stops[n])) ++n;
        if (n < stops.size()) {
            ImGui::TextWrapped("Next: %s at %s", what(stops[n]).c_str(), clockText(stops[n].from).c_str());
        } else if (s + 1 < stops.size()) {
            ImGui::TextWrapped("Next: nothing, the rest is cancelled");
        }
        break;
    }
    // What they have to do with the building looked at.
    if (look.site >= 0) {
        std::string tie;
        for (const auto& [site, words] : relatedSites(sim, i)) {
            if (site == look.site) tie += (tie.empty() ? "" : ", ") + std::string(words);
        }
        for (const viewer::Stop& stop : stops) {
            if (stop.home || stop.site != look.site || !stop.reached || stop.to <= sim.tick()) continue;
            tie += (tie.empty() ? "" : ", ") +
                   (stop.arrive <= sim.tick() ? std::string("is there now") : "arrives " + clockText(stop.arrive));
            break;
        }
        const std::string place = viewer::siteName(sim, look.site);
        ImGui::TextColored({1, 0.9f, 0.35f, 1}, "%s: %s", place.c_str(),
                           tie.empty() ? "nothing to do with it" : tie.c_str());
    }
    ImGui::PopFont();

    if (ImGui::Button(follow ? "Camera: following" : "Camera: follow")) follow = !follow;
    ImGui::SetItemTooltip("Keeps the view on them. Dragging the map lets go.");
    if (look.selected) entityProfile(sim, look, i);
    // As on the right: content getting shorter does not move what is in view.
    const float keep = ImGui::GetScrollY() + ImGui::GetWindowHeight() - ImGui::GetCursorPosY() -
                       ImGui::GetStyle().WindowPadding.y;
    if (keep > 0 && !changed) ImGui::Dummy({1, keep});
    ImGui::End();
}

}  // namespace
