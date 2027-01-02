// Debug viewer: a top-down map of the simulation with an entity list, details of the
// selected entity and a settings panel. It reads the simulation, tells it to step or
// rewind, and passes the user's actions to it as commands.
//
// WASD moves the player, with Shift at double speed. Hovering an entity shows its path. Left click holds or releases an entity. Hold the right button
// for an explosion: the longer, the larger. Space pauses. The mouse wheel zooms the map,
// dragging with the middle button moves it (a setting swaps those two buttons). The bar under the map seeks within the loop.
//
// Command line (all optional, used for checking without clicking):
//   --settings-dir <dir>   keep settings and crash marker there instead of the user folder
//   --frames <n>           quit after n frames and print frame timings
//   --screenshot <file>    with --frames: save the last frame as a BMP
//   --select <index>       start with this entity selected
//   --demo 1               feed a fixed script of player commands; 2: only one big blast
//   --map-only 1           a benchmark window: only the map, labelled, not taking the keyboard
//   --panels-hidden 1      a benchmark window with its panels, placed off the screen
//   --paced 1              at normal speed and 60 frames a second, for what the CPU is asked for
//   --fixed-step 1         one frame is one tick (times the speed), for comparable timings
//   --hover <index>        show this entity as if the mouse were over it
//   --zoom <factor>        start zoomed in on the middle of the map

#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstring>
#include <future>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include "icons.h"
#include "demo.h"
#include "inspect.h"
#include "measure.h"
#include "pick.h"
#include "reshape.h"
#include "scenarios.h"
#include "session.h"
#include "settings.h"
#include "sim/simulation.h"
#include "symbols.h"

namespace fs = std::filesystem;

namespace {

// The interface is drawn this many times its size at 100%: the monitor's Windows scale times
// the "UI size" setting. The map itself is always in the monitor's own pixels.
float gUi = 1;
float ui(float size) { return size * gUi; }
// What is drawn on the map in pixels (dots, path widths, outlines, marks, labels) follows the
// monitor's scale only, so that one setting looks the same on two screens.
float gMap = 1;
float mapPx(float size) { return size * gMap; }
float kListWidth = 340.0f;
float kPanelWidth = 390.0f;
float kTimeBarHeight = 108.0f;
constexpr float kIconScale = 11.0f;  // pixels a metre from which the map has symbols, not dots
constexpr int kMaxTicksPerFrame = 5;  // beyond this the sim slows down instead of freezing

struct Options {
    fs::path settingsDir;
    fs::path screenshot;
    long frames = 0;
    std::optional<std::size_t> select;
    int demo = 0;
    bool mapOnly = false, offScreen = false, paced = false;  // benchmark windows
    bool fixedStep = false;
    std::optional<std::size_t> hover;
    float displayScale = 0;  // of the monitor, for screenshots; 0: ask it
    std::optional<SDL_FPoint> pointer;  // stands in for the mouse, for screenshots
    float zoom = 1;
    int floor = 0;  // the floor looked at, for screenshots
    std::optional<int> site;   // a building to select, for screenshots
    std::string group;         // a type to pick in the legend
    bool debugTab = false;     // keep the panel at the top whatever is selected
    bool hoverList = false;    // as if the first list of entities were hovered
    bool legendEnd = false;    // the legend scrolled to its end
    int event = -1;            // an event picked in the list
    int hoverEvent = -1;       // as if its mark on the timeline were hovered
    bool happened = false;     // everything so far highlighted
    int hoverStop = -1;        // an itinerary row to hover
    bool follow = false;       // the camera stays on the followed one
    bool followPlayer = false;  // the camera stays on you
};

// SDL hands out UTF-8 paths; std::filesystem needs to be told so.
fs::path fromUtf8(const char* text) { return fs::path(reinterpret_cast<const char8_t*>(text)); }

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string_view key = argv[i];
        if (key == "--settings-dir") options.settingsDir = fromUtf8(argv[i + 1]);
        else if (key == "--pointer") {
            char* end = nullptr;
            const float x = std::strtof(argv[i + 1], &end);
            options.pointer = SDL_FPoint{x, *end == ',' ? std::strtof(end + 1, nullptr) : 0.0f};
        }
        else if (key == "--display-scale") options.displayScale = std::strtof(argv[i + 1], nullptr);
        else if (key == "--screenshot") options.screenshot = fromUtf8(argv[i + 1]);
        else if (key == "--frames") options.frames = std::strtol(argv[i + 1], nullptr, 10);
        else if (key == "--select") options.select = std::strtoull(argv[i + 1], nullptr, 10);
        else if (key == "--fixed-step") options.fixedStep = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--demo") options.demo = static_cast<int>(std::strtol(argv[i + 1], nullptr, 10));
        else if (key == "--map-only") options.mapOnly = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--panels-hidden") options.offScreen = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--paced") options.paced = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--hover") options.hover = std::strtoull(argv[i + 1], nullptr, 10);
        else if (key == "--zoom") options.zoom = std::strtof(argv[i + 1], nullptr);
        else if (key == "--floor") options.floor = static_cast<int>(std::strtol(argv[i + 1], nullptr, 10));
        else if (key == "--site") options.site = static_cast<int>(std::strtol(argv[i + 1], nullptr, 10));
        else if (key == "--group") options.group = argv[i + 1];
        else if (key == "--legend-end") options.legendEnd = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--event") options.event = static_cast<int>(std::strtol(argv[i + 1], nullptr, 10));
        else if (key == "--hover-event") options.hoverEvent = static_cast<int>(std::strtol(argv[i + 1], nullptr, 10));
        else if (key == "--follow-player") options.followPlayer = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--follow") options.follow = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--happened") options.happened = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--hover-list") options.hoverList = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--debug-tab") options.debugTab = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--hover-stop") options.hoverStop = static_cast<int>(std::strtol(argv[i + 1], nullptr, 10));
    }
    if (options.settingsDir.empty()) {
        char* folder = SDL_GetPrefPath("Chronography", "Prototype");
        options.settingsDir = folder ? fromUtf8(folder) : fs::path(".");
        SDL_free(folder);
    }
    return options;
}

// A white disc, tinted when drawn. Drawing one texture per entity lets SDL batch them.
SDL_Texture* makeDisc(SDL_Renderer* renderer) {
    constexpr int kSize = 32;
    Uint32 pixels[kSize * kSize];
    for (int y = 0; y < kSize; ++y) {
        for (int x = 0; x < kSize; ++x) {
            const int dx = 2 * x + 1 - kSize, dy = 2 * y + 1 - kSize;
            pixels[y * kSize + x] = dx * dx + dy * dy <= kSize * kSize ? 0xFFFFFFFFu : 0x00FFFFFFu;
        }
    }
    SDL_Texture* disc = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, kSize, kSize);
    if (!disc) return nullptr;
    SDL_UpdateTexture(disc, nullptr, pixels, kSize * sizeof(Uint32));
    SDL_SetTextureBlendMode(disc, SDL_BLENDMODE_BLEND);
    return disc;
}

constexpr float kMaxZoom = 40.0f;

// Which part of the map is on screen. The centre is a fraction of the map's width.
struct Camera {
    float zoom = 1;
    float x = 0.5f, y = 0.5f;

    // Never shows anything beyond the map's edges.
    void clamp() {
        zoom = std::clamp(zoom, 1.0f, kMaxZoom);
        const float half = 0.5f / zoom;
        x = std::clamp(x, half, 1 - half);
        y = std::clamp(y, half, 1 - half);
    }
    // Zooms while the point at (u, v), fractions of the view, stays where it is.
    void zoomAt(float u, float v, float factor) {
        const float next = std::clamp(zoom * factor, 1.0f, kMaxZoom);
        x += (u - 0.5f) * (1 / zoom - 1 / next);
        y += (v - 0.5f) * (1 / zoom - 1 / next);
        zoom = next;
        clamp();
    }
};

// The square area of the window that shows the map, between the two side panels.
struct MapView {
    float left = 0, top = 0, size = 1;
    float pixelsPerMillimetre = 1;
    float originX = 0, originY = 0;  // the map position at the top left corner, mm
    int floor = 0;    // the one looked at
    int floors = 1;   // how many the map has; with one, everything is shown

    static MapView fit(float width, float height, std::int32_t mapSizeMetres, const Camera& camera) {
        constexpr float kMargin = 12.0f;
        const float free = width - kListWidth - kPanelWidth;
        const float size = std::max(1.0f, std::min(free, height - kTimeBarHeight) - 2 * kMargin);
        const float mapMm = static_cast<float>(mapSizeMetres) * 1000.0f;
        const float half = 0.5f / camera.zoom;
        return {kListWidth + (free - size) / 2, (height - kTimeBarHeight - size) / 2, size, size * camera.zoom / mapMm,
                (camera.x - half) * mapMm, (camera.y - half) * mapMm};
    }
    SDL_FPoint toScreen(const sim::Vec3i& p) const {
        return {left + (static_cast<float>(p.x) - originX) * pixelsPerMillimetre,
                top + (static_cast<float>(p.y) - originY) * pixelsPerMillimetre};
    }
    // The map position under a point of the window.
    sim::Vec3i toMap(float x, float y) const {
        return {static_cast<std::int32_t>(originX + (x - left) / pixelsPerMillimetre),
                static_cast<std::int32_t>(originY + (y - top) / pixelsPerMillimetre), floor * sim::kFloorHeight};
    }
    bool contains(float x, float y) const {
        return x >= left && x <= left + size && y >= top && y <= top + size;
    }
};

// Dot colour says what an entity is (from its type). What is happening to it is shown by the
// line pattern around it, so the two never hide each other.
SDL_Color colourOf(const sim::TypeInfo& type) { return {type.colour[0], type.colour[1], type.colour[2], 255}; }
constexpr SDL_Color kDeadColour{90, 60, 60, 255};

struct StatusStyle {
    const char* name;
    SDL_Color colour;
    viewer::Pattern pattern;
};

// One entry per EntityState, in enum order. Neutral has no pattern.
const std::vector<StatusStyle>& statusStyles() {
    static const std::vector<StatusStyle> styles = {
        {"neutral", {160, 160, 160, 255}, {}},
        {"held", {255, 255, 255, 255}, viewer::solidRing()},
        {"knocked", {255, 80, 80, 255}, viewer::spikes()},
        {"returning", {255, 190, 70, 255}, viewer::circularArrow()},
        {"displaced", {170, 170, 180, 255}, viewer::square()},
        {"seeking care", {255, 110, 170, 255}, viewer::dashedRing()},
        {"resting", {90, 220, 210, 255}, viewer::doubleRing()},
        {"calling ambulance", {255, 240, 80, 255}, viewer::triangle()},
        {"calling a friend", {200, 240, 120, 255}, viewer::diamond()},
        {"going home (bad news)", {190, 140, 255, 255}, viewer::threeArcs()},
    };
    return styles;
}
const StatusStyle& styleOf(sim::EntityState state) { return statusStyles()[static_cast<std::size_t>(state)]; }
const SDL_Color kInjuredMark{255, 60, 60, 255};
const SDL_Color kDeadMark{255, 60, 60, 255};

// Feelings are small dots above and to the right of an entity, one per feeling.
struct MoodStyle {
    sim::Mood mood;
    const char* name;
    SDL_Color colour;
};
constexpr MoodStyle kMoodStyles[] = {{sim::kShaken, "shaken", {255, 225, 90, 255}},
                                     {sim::kDistressed, "distressed", {255, 140, 40, 255}},
                                     {sim::kGrieving, "grieving", {190, 110, 255, 255}},
                                     {sim::kSick, "sick", {140, 220, 60, 255}}};
constexpr int kMoodCount = 4;

constexpr const char* kActivityNames[sim::kActivityCount] = {"at home", "working", "studying", "shopping",
                                                             "free time"};

const char* nameOf(sim::Condition condition) {
    static constexpr const char* kNames[] = {"healthy", "injured", "dead"};
    return kNames[static_cast<int>(condition)];
}

std::string incidentText(const sim::Simulation& sim, const sim::Incident& incident) {
    const auto place = [&] {
        const int site = incident.place < 0 ? -1 : viewer::siteOfPlace(sim, incident.place);
        return site < 0 ? std::string() : " at " + viewer::siteName(sim, site);
    };
    const auto who = [&] { return sim.nameOf(incident.subject); };
    switch (incident.kind) {
        case sim::IncidentKind::CarCrash: return "Car crash (" + who() + ")";
        case sim::IncidentKind::GasExplosion: return "Gas explosion" + place();
        case sim::IncidentKind::FoodPoisoning: return "Bad lunch" + place();
        case sim::IncidentKind::Collapse: return who() + " collapses";
        case sim::IncidentKind::BadNews: return who() + " gets bad news";
    }
    return "?";
}

const char* incidentStory(sim::IncidentKind kind) {
    switch (kind) {
        case sim::IncidentKind::CarCrash: return "A car hits whoever is near it.";
        case sim::IncidentKind::GasExplosion: return "Gas goes up in a busy room.";
        case sim::IncidentKind::FoodPoisoning: return "Those who ate there fall sick and seek care.";
        case sim::IncidentKind::Collapse: return "They drop; people nearby call an ambulance.";
        case sim::IncidentKind::BadNews: return "A phone call; they give up the day and go home.";
    }
    return "";
}

bool hasHappened(const sim::Simulation& sim, const sim::Incident& incident) { return sim.tick() > incident.tick; }

// Who an incident is about: whom it really changed once it is past, else whom the plan has in it.
std::span<const std::uint32_t> incidentPeople(const sim::Simulation& sim, std::size_t n) {
    const sim::Incident& incident = sim.incidents()[n];
    if (hasHappened(sim, incident)) {
        if (const auto* affected = sim.affectedBy(n)) return *affected;
    }
    return incident.involved;
}

constexpr const char* kPositionNames[] = {"CEO", "Manager", "Specialist", "Staff", "Assistant"};
constexpr const char* kPayNames[] = {"low", "middle", "high"};
const char* nameOf(sim::Position position) { return kPositionNames[static_cast<int>(position)]; }

constexpr const char* kRoomNames[sim::kRoomKinds] = {"Reception",   "Emergency", "Ward",     "Intensive care",
                                                     "Living room", "Kitchen",   "Bedroom",  "Bathroom",
                                                     "Open office", "Manager office", "Meeting room"};
const char* nameOf(sim::RoomKind kind) { return kRoomNames[static_cast<int>(kind)]; }

// The building and room a point is in, as "Bedroom" or "corridor"; empty outdoors.
std::string roomAt(const sim::Simulation& sim, const sim::Vec3i& p) {
    for (const sim::Interior& in : sim.interiors()) {
        if (in.chambers.empty() || p.z != in.centre.z) continue;
        const std::int32_t hx = in.alongX ? in.halfLength : in.halfWidth, hy = in.alongX ? in.halfWidth : in.halfLength;
        if (std::abs(p.x - in.centre.x) > hx || std::abs(p.y - in.centre.y) > hy) continue;
        const int room = in.chamberAt(p);
        return room < 0 ? "corridor" : nameOf(in.chambers[static_cast<std::size_t>(room)].kind);
    }
    return {};
}

// Set once at the start; read by whatever writes in another face or size.
viewer::Fonts gFonts;

void heading(const char* text) {
    ImGui::PushFont(gFonts.bold, 16.0f);
    ImGui::SeparatorText(text);
    ImGui::PopFont();
}

bool followable(const sim::Simulation& sim, std::size_t i) {
    return sim.entities()[i].kind != sim::EntityKind::StaticObject;
}

// The buildings that are someone's own, and what they are to them.
std::vector<std::pair<int, const char*>> relatedSites(const sim::Simulation& sim, std::size_t i) {
    std::vector<std::pair<int, const char*>> related;
    if (sim.entities()[i].kind != sim::EntityKind::Npc) return related;
    const auto note = [&](int site, const char* what) {
        if (site >= 0) related.push_back({site, what});
    };
    note(viewer::homeSiteOf(sim, i), "lives here");
    note(viewer::regularSiteOf(sim, i, sim::Role::Work), "works here");
    note(viewer::regularSiteOf(sim, i, sim::Role::Study), "studies here");
    return related;
}
const SDL_Color kRelatedColour{140, 255, 150, 255};
const SDL_Color kPlanColour{255, 165, 90, 255};  // somewhere they only visit

// How many times their size seen from far off dots and symbols are at this view. Close up a
// dot of the default size stands for someone 0.8 m across, and grows and shrinks with the map;
// further out it stays the size set, to be seen at all.
// gIconShrink holds them back a little the further the map is zoomed in.
float gIconShrink = 1;
float growthOf(float pixelsPerMillimetre) { return std::max(1.0f, 400 * pixelsPerMillimetre / mapPx(3) * gIconShrink); }
// What is written beside the mouse for someone or something on the map.
std::string entityLabel(const sim::Simulation& sim, std::size_t i) {
    const std::string name = sim.nameOf(i);
    const std::string& type = sim.types()[sim.entities()[i].type].name;
    return name.rfind(type + " ", 0) == 0 ? name : name + " (" + type + ")";
}
std::string siteLabel(const sim::Simulation& sim, int site) {
    std::string label = viewer::siteName(sim, site);
    if (sim.map()) {
        const sim::MapThing& thing = sim.map()->things[static_cast<std::size_t>(site)];
        const sim::Role role = sim.types()[thing.type].role;
        if (role == sim::Role::Work) label += ": " + sim.companyName(site);
    }
    return label;
}
// A symbol's size, in steps, so that zooming does not make the font be drawn at every size.
float symbolSize(float wanted) {
    const float step = std::exp2(std::floor(std::log2(std::max(wanted, 8.0f)) * 4) / 4);
    return std::min(step, 256.0f);
}

// A symbol in the middle of a point, over the map.
void drawSymbol(const std::string& symbol, SDL_FPoint at, float size, SDL_Color colour) {
    const ImVec2 extent = gFonts.symbols->CalcTextSizeA(size, FLT_MAX, 0, symbol.c_str());
    ImGui::GetBackgroundDrawList()->AddText(gFonts.symbols, size, {at.x - extent.x / 2, at.y - extent.y / 2},
                                            IM_COL32(colour.r, colour.g, colour.b, colour.a), symbol.c_str());
}

// The symbol of a building, by what it is for.
const viewer::Pattern& placeMark(sim::Role role) {
    static const viewer::Pattern marks[sim::kRoleCount] = {
        viewer::square(),   viewer::square(),    viewer::square(),     viewer::triangle(),
        viewer::diamond(),  viewer::dashedRing(), viewer::square(),    viewer::square()};
    return marks[static_cast<int>(role)];
}
bool medicalRole(sim::Role role) { return role == sim::Role::Hospital || role == sim::Role::Clinic; }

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

// One-pixel lines of the map, as thick as the monitor's scale asks, in the current colour.
void mapLines(SDL_Renderer* renderer, const SDL_FPoint* points, int count) {
    if (gMap <= 1.01f) {
        SDL_RenderLines(renderer, points, count);
        return;
    }
    SDL_FColor tint{};
    SDL_GetRenderDrawColorFloat(renderer, &tint.r, &tint.g, &tint.b, &tint.a);
    for (int i = 1; i < count; ++i) {
        const SDL_FPoint from = points[i - 1], to = points[i];
        const float dx = to.x - from.x, dy = to.y - from.y;
        const float length = SDL_sqrtf(dx * dx + dy * dy);
        if (length <= 0) continue;
        // Half the width, along the line (so that corners close) and across it.
        const float ax = dx / length * gMap / 2, ay = dy / length * gMap / 2;
        const SDL_Vertex corners[4] = {{{from.x - ax - ay, from.y - ay + ax}, tint, {}},
                                       {{to.x + ax - ay, to.y + ay + ax}, tint, {}},
                                       {{to.x + ax + ay, to.y + ay - ax}, tint, {}},
                                       {{from.x - ax + ay, from.y - ay - ax}, tint, {}}};
        const int order[6] = {0, 1, 2, 0, 2, 3};
        SDL_RenderGeometry(renderer, nullptr, corners, 4, order, 6);
    }
}
void mapLine(SDL_Renderer* renderer, float x1, float y1, float x2, float y2) {
    const SDL_FPoint points[2] = {{x1, y1}, {x2, y2}};
    mapLines(renderer, points, 2);
}
void mapRect(SDL_Renderer* renderer, const SDL_FRect* r) {
    const SDL_FPoint points[5] = {{r->x, r->y}, {r->x + r->w, r->y}, {r->x + r->w, r->y + r->h}, {r->x, r->y + r->h},
                                  {r->x, r->y}};
    mapLines(renderer, points, 5);
}

void drawPattern(SDL_Renderer* renderer, const viewer::Pattern& pattern, SDL_FPoint c, float radius, SDL_Color colour) {
    SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, colour.a);
    for (const viewer::Segment& s : pattern) {
        mapLine(renderer, c.x + s.x1 * radius, c.y + s.y1 * radius, c.x + s.x2 * radius, c.y + s.y2 * radius);
    }
}

// A filled diamond, the shape reserved for the player.
void drawDiamond(SDL_Renderer* renderer, SDL_FPoint c, float r, SDL_FColor colour) {
    const SDL_Vertex corners[4] = {{{c.x, c.y - r}, colour, {}}, {{c.x + r, c.y}, colour, {}},
                                   {{c.x, c.y + r}, colour, {}}, {{c.x - r, c.y}, colour, {}}};
    const int order[6] = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(renderer, nullptr, corners, 4, order, 6);
}

void drawCircle(SDL_Renderer* renderer, SDL_FPoint c, float r) {
    constexpr int kSides = 48;
    SDL_FPoint points[kSides + 1];
    for (int i = 0; i <= kSides; ++i) {
        const float angle = 6.2831853f * static_cast<float>(i) / kSides;
        points[i] = {c.x + r * SDL_cosf(angle), c.y + r * SDL_sinf(angle)};
    }
    mapLines(renderer, points, kSides + 1);
}

// Collects lines of a chosen width and draws them all in one call.
class ThickLines {
public:
    void add(SDL_FPoint a, SDL_FPoint b, float width, SDL_Color colour) {
        const float dx = b.x - a.x, dy = b.y - a.y;
        const float length = SDL_sqrtf(dx * dx + dy * dy);
        if (length <= 0) return;
        // Half the width, at right angles to the line.
        const float nx = -dy / length * width / 2, ny = dx / length * width / 2;
        const SDL_FColor tint{colour.r / 255.0f, colour.g / 255.0f, colour.b / 255.0f, colour.a / 255.0f};
        const int first = static_cast<int>(vertices_.size());
        vertices_.push_back({{a.x + nx, a.y + ny}, tint, {}});
        vertices_.push_back({{b.x + nx, b.y + ny}, tint, {}});
        vertices_.push_back({{b.x - nx, b.y - ny}, tint, {}});
        vertices_.push_back({{a.x - nx, a.y - ny}, tint, {}});
        for (const int corner : {0, 1, 2, 0, 2, 3}) indices_.push_back(first + corner);
    }
    void draw(SDL_Renderer* renderer) {
        if (!indices_.empty()) {
            SDL_RenderGeometry(renderer, nullptr, vertices_.data(), static_cast<int>(vertices_.size()),
                               indices_.data(), static_cast<int>(indices_.size()));
        }
        vertices_.clear();
        indices_.clear();
    }
    std::size_t size() const { return vertices_.size() / 4; }

private:
    std::vector<SDL_Vertex> vertices_;
    std::vector<int> indices_;
};

// The stretches of an entity's way between two ticks, as they are to be shown: `leg(a, b,
// detour)`. The plan to its end if the whole is wanted; otherwise only what has been walked of
// it. Detours, walked while off the plan, come on top of either.
template <typename Leg>
void eachLeg(const sim::Simulation& sim, std::size_t i, std::uint32_t from, std::uint32_t to, bool whole, Leg leg, bool planned = true) {
    const auto route = sim.routeOf(i);
    const auto trail = sim.trailOf(i);
    const std::uint32_t now = sim.tick();
    auto first = static_cast<std::size_t>(
        std::upper_bound(route.begin(), route.end(), from,
                         [](std::uint32_t t, const sim::Waypoint& w) { return t < w.tick; }) -
        route.begin());
    std::size_t next = 0;  // the first trail point that may matter from here on
    for (std::size_t w = std::max<std::size_t>(first, 1); planned && w < route.size() && route[w - 1].tick < to; ++w) {
        const sim::Waypoint &a = route[w - 1], &b = route[w];
        if (whole) {
            if (!(a.position == b.position)) leg(a.position, b.position, false);
            continue;
        }
        if (a.tick >= now) break;
        const std::uint32_t end = std::min(b.tick, now);
        const auto walked = [&](std::uint32_t x, std::uint32_t y) {
            x = std::max(x, from);  // only what came after `from`
            if (x >= y || a.position == b.position) return;
            leg(sim::tween(a, b, x), sim::tween(a, b, y), false);
        };
        // Cut out the times they were elsewhere.
        std::uint32_t at = a.tick;
        while (next < trail.size() && trail[next].tick <= at && (next + 1 >= trail.size() || trail[next + 1].starts)) ++next;
        for (std::size_t k = next; k < trail.size() && trail[k].tick < end; ++k) {
            if (k + 1 >= trail.size() || trail[k + 1].starts) continue;
            const std::uint32_t off = trail[k].tick, back = trail[k + 1].tick;
            if (back <= at) continue;
            walked(at, std::min(off, end));
            at = std::max(at, back);
        }
        walked(at, end);
    }
    for (std::size_t k = 1; k < trail.size(); ++k) {
        const auto &p = trail[k - 1], &q = trail[k];
        if (q.starts || q.tick <= from) continue;
        if (p.tick >= std::min(to, now)) break;
        if (p.at == q.at) continue;
        const sim::Vec3i end = q.tick > now ? sim::tween({p.tick, p.at}, {q.tick, q.at}, now) : q.at;
        const sim::Vec3i begin = from > p.tick ? sim::tween({p.tick, p.at}, {q.tick, q.at}, std::min(from, q.tick)) : p.at;
        if (!(begin == end)) leg(begin, end, true);
    }
}

// A detour is drawn dashed; `gone` carries the pattern on from one stretch to the next.
void addDashed(ThickLines& lines, SDL_FPoint a, SDL_FPoint b, float width, SDL_Color colour, float& gone) {
    const float dash = mapPx(7), period = mapPx(12);
    const float length = std::hypot(b.x - a.x, b.y - a.y);
    if (length <= 0) return;
    const auto at = [&](float d) { return SDL_FPoint{a.x + (b.x - a.x) * d / length, a.y + (b.y - a.y) * d / length}; };
    for (float start = -std::fmod(gone, period); start < length; start += period) {
        const float from = std::max(0.0f, start), to = std::min(length, start + dash);
        if (to > from) lines.add(at(from), at(to), width, colour);
    }
    gone += length;
}

// An entity's route, its detours dashed, and with the whole of it the line to where one off
// the plan is heading.
// The part of a planned path that is still to come, fainter than what has been walked.
void addAhead(ThickLines& lines, const MapView& view, const sim::Simulation& sim, std::size_t index, SDL_Color colour,
              float width) {
    colour.a = static_cast<Uint8>(colour.a * 2 / 5);
    eachLeg(sim, index, sim.tick(), sim.loopTicks(), true, [&](const sim::Vec3i& a, const sim::Vec3i& b, bool detour) {
        if (!detour) lines.add(view.toScreen(a), view.toScreen(b), width, colour);
    });
}

void drawPath(SDL_Renderer* renderer, const MapView& view, const sim::Simulation& sim, std::size_t index,
              SDL_Color planned, float width, bool whole, bool ahead) {
    ThickLines lines;
    float gone = 0;
    if (ahead && !whole) addAhead(lines, view, sim, index, planned, width);
    eachLeg(sim, index, 0, sim.loopTicks(), whole, [&](const sim::Vec3i& a, const sim::Vec3i& b, bool detour) {
        if (detour) addDashed(lines, view.toScreen(a), view.toScreen(b), width, planned, gone);
        else lines.add(view.toScreen(a), view.toScreen(b), width, planned);
    });
    const sim::EntityState state = sim.entities()[index].state;
    if ((whole || ahead) && (state == sim::EntityState::Returning || state == sim::EntityState::SeekingCare ||
                  state == sim::EntityState::GoingHome)) {
        float gap = 0;
        addDashed(lines, view.toScreen(sim.positions()[index]), view.toScreen(sim.motionOf(index).to.position), width,
                  styleOf(state).colour, gap);
    }
    lines.draw(renderer);
}

// A picture the size of the window that lines are added to over several frames. Between
// begin() and end() everything drawn goes into it; end() lays it over what is on screen.
class PathLayer {
public:
    std::uint32_t drawnTo = 0;  // the tick up to which it is drawn

    // True if it is empty and has to be drawn in full: at once for another `key`, but for other
    // `shades` of the same lines only now and then where drawing takes long, as in
    // a cascade they change with every frame.
    bool begin(SDL_Renderer* renderer, std::uint64_t key, std::uint64_t shades, std::uint32_t now) {
        int width = 0, height = 0;
        SDL_GetCurrentRenderOutputSize(renderer, &width, &height);
        bool anew = key != key_ || now < drawnTo || (shades != shades_ && SDL_GetTicksNS() - drawnAt_ >= wait());
        if (!texture_ || width != width_ || height != height_ || renderer != owner_) {
            if (texture_ && renderer == owner_) SDL_DestroyTexture(texture_);
            texture_ = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, width, height);
            width_ = width, height_ = height, owner_ = renderer;
            SDL_SetTextureBlendMode(texture_, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
            anew = true;
        }
        key_ = key;
        if (anew) shades_ = shades;
        SDL_GetRenderClipRect(renderer, &clip_);
        before_ = SDL_GetRenderTarget(renderer);
        SDL_SetRenderTarget(renderer, texture_);
        SDL_SetRenderClipRect(renderer, nullptr);
        if (anew) {
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
            SDL_RenderClear(renderer);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        return anew;
    }
    // Nothing for a picture that is quickly drawn; else so long that it is under 1 frame in 100.
    std::uint64_t wait() const { return cost_ < 8'000'000 ? 0 : 300 * cost_; }
    void took(std::uint64_t nanoseconds) { cost_ = nanoseconds, drawnAt_ = SDL_GetTicksNS(); }
    // `strength` fades the picture as a whole: lines drawn into it at full strength then do not
    // add up where they cross.
    void end(SDL_Renderer* renderer, int strength = 255) {
        SDL_SetRenderTarget(renderer, before_);
        SDL_SetRenderClipRect(renderer, SDL_RectEmpty(&clip_) ? nullptr : &clip_);
        const auto faded = static_cast<Uint8>(strength);
        SDL_SetTextureColorMod(texture_, faded, faded, faded);  // premultiplied, so both
        SDL_SetTextureAlphaMod(texture_, faded);
        SDL_RenderTexture(renderer, texture_, nullptr, nullptr);
    }

private:
    SDL_Texture* texture_ = nullptr;
    SDL_Texture* before_ = nullptr;
    SDL_Renderer* owner_ = nullptr;
    SDL_Rect clip_{};
    std::uint64_t key_ = 0, shades_ = 0, cost_ = 0, drawnAt_ = 0;
    int width_ = 0, height_ = 0;
};

// Every blast of the current loop so far, whoever caused it: a bright flash that settles
// into a faint circle. Read from the input logs, so it is right after any seek.
void drawBlasts(SDL_Renderer* renderer, const MapView& view, const sim::Simulation& sim, int floor) {
    constexpr std::uint32_t kFlashTicks = sim::kTicksPerSecond;
    constexpr int kSides = 64;
    // Drawn aside, each circle replacing what is under it, and laid over the map once: so that
    // many blasts are no darker than one.
    static SDL_Texture* wash = nullptr;
    static int washWidth = 0, washHeight = 0;
    static SDL_Renderer* washOwner = nullptr;
    int width = 0, height = 0;
    SDL_GetCurrentRenderOutputSize(renderer, &width, &height);
    if (!wash || width != washWidth || height != washHeight || renderer != washOwner) {
        if (wash && renderer == washOwner) SDL_DestroyTexture(wash);
        wash = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, width, height);
        washWidth = width, washHeight = height, washOwner = renderer;
        if (!wash) return;
        SDL_SetTextureBlendMode(wash, SDL_BLENDMODE_BLEND);
    }
    SDL_Rect clip{};
    SDL_GetRenderClipRect(renderer, &clip);
    SDL_Texture* before = SDL_GetRenderTarget(renderer);
    SDL_SetRenderTarget(renderer, wash);
    SDL_SetRenderClipRect(renderer, nullptr);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    const auto draw = [&](const sim::Track& track) {
        for (const sim::Command& command : track.commands) {
            if (command.type != sim::CommandType::Explode || command.tick > sim.tick() || command.moveX != floor) continue;
            const std::uint32_t age = std::min(sim.tick() - command.tick, kFlashTicks);
            const float fresh = 1.0f - static_cast<float>(age) / kFlashTicks;  // 1 at the blast, 0 once faded
            const SDL_FPoint c = view.toScreen({command.a, command.b, 0});
            const float radius = static_cast<float>(command.c) * view.pixelsPerMillimetre;
            const SDL_FColor fill{1.0f, 0.45f, 0.3f, 0.06f + 0.22f * fresh};
            SDL_Vertex vertices[kSides + 1];
            SDL_FPoint rim[kSides + 1];
            int indices[3 * kSides];
            vertices[kSides] = {c, fill, {}};
            for (int i = 0; i < kSides; ++i) {
                const float angle = 6.2831853f * static_cast<float>(i) / kSides;
                rim[i] = {c.x + radius * SDL_cosf(angle), c.y + radius * SDL_sinf(angle)};
                vertices[i] = {rim[i], fill, {}};
                indices[3 * i] = kSides;
                indices[3 * i + 1] = i;
                indices[3 * i + 2] = (i + 1) % kSides;
            }
            rim[kSides] = rim[0];
            SDL_RenderGeometry(renderer, nullptr, vertices, kSides + 1, indices, 3 * kSides);
            SDL_SetRenderDrawColor(renderer, 255, 110, 80, static_cast<Uint8>(55 + 110 * fresh));
            mapLines(renderer, rim, kSides + 1);
        }
    };
    for (const sim::Track& track : sim.echoTracks()) draw(track);
    draw(sim.liveTrack());
    // And those that go off by themselves. A car that was stopped in time does not.
    sim::Track own;
    for (const sim::Incident& incident : sim.incidents()) {
        if (incident.kind == sim::IncidentKind::CarCrash) {
            if (sim.entities()[incident.subject].state == sim::EntityState::Held) continue;
        } else if (incident.kind != sim::IncidentKind::GasExplosion) {
            continue;
        }
        const sim::Vec3i where = incident.where;
        sim::Command blast = sim::Command::explode(where.x, where.y, incident.radius, sim::floorOf(where));
        blast.tick = incident.tick;
        own.commands.push_back(blast);
    }
    draw(own);
    SDL_SetRenderTarget(renderer, before);
    SDL_SetRenderClipRect(renderer, SDL_RectEmpty(&clip) ? nullptr : &clip);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_RenderTexture(renderer, wash, nullptr, nullptr);
}

using Path = std::vector<sim::Vec3i>;

// Drops the points of a walked path that lie on the straight line between their neighbours,
// so that a long loop costs lines per turn and not per step.
Path corners(const Path& path) {
    Path result;
    for (const sim::Vec3i& next : path) {
        if (!result.empty() && result.back() == next) continue;
        if (result.size() >= 2) {
            const sim::Vec3i &a = result[result.size() - 2], &b = result.back();
            const std::int64_t abx = b.x - a.x, aby = b.y - a.y, bcx = next.x - b.x, bcy = next.y - b.y;
            if (abx * bcy == aby * bcx && abx * bcx + aby * bcy > 0) {
                result.back() = next;
                continue;
            }
        }
        result.push_back(next);
    }
    return result;
}

// Which extra paths the map shows.
constexpr std::size_t kMostAhead = 100;  // picked in the legend and still drawn to the end

struct Paths {
    bool allNpcs = false;
    const std::vector<Path>* echoes = nullptr;  // null when switched off
    float width = 3;      // of planned routes
    float echoWidth = 3;  // of Echo paths
    // The tick each entity was first affected by a player (0 = not), when the others are
    // to be faded; null otherwise.
    const std::vector<std::uint32_t>* affected = nullptr;
    Filter filter;  // what was picked in the legend; when set it decides what is faded
    bool creatures = false, moving = false;  // their planned routes too
    int selectedSite = -1, hoveredSite = -1;
    std::optional<sim::Vec3i> spot;  // a point looked at in the inspector
    const std::vector<std::size_t>* crowd = nullptr;  // everyone a hovered list stands for
    const std::vector<int>* crowdSites = nullptr;
    float focusRadius = 6, focusWidth = 5;  // of the one entity looked at
    const viewer::Comers* comers = nullptr;  // who is on the way to the selected place
    bool showNext = true, showLater = false;
    bool happened = false;  // ring whatever has happened so far
    const std::vector<std::string>* icons = nullptr;  // per type; null draws dots
    const std::vector<std::string>* siteIcons = nullptr;  // of buildings, at any zoom
    float growth = 1;  // of dots and symbols, by the zoom
    std::optional<std::size_t> object;                // the thing inspected
    bool relatedBuildings = false, relatedLines = false;  // of the selected entity
    bool whole = false;  // paths to their end, not only as far as walked
    bool highlightWhole = false;  // those of what stands out to their end, the rest of the way fainter
};

// Who gets to the selected place next, and who only after somewhere else.
const SDL_Color kNextColour{70, 240, 215, 255};
const SDL_Color kLaterColour{255, 130, 205, 150};

// The rooms of every building that has them, faintly; those of the selected one clearly and,
// where there is space, with their names.
void drawInteriors(SDL_Renderer* renderer, const MapView& view, const sim::Simulation& sim, int selectedSite) {
    static constexpr const char* kShort[sim::kRoomKinds] = {"Recep", "ER",    "Ward", "ICU",     "Living", "Kitch",
                                                            "Bed",   "Bath",  "Desks", "Manag",  "Meet"};
    const auto interiors = sim.interiors();
    for (std::size_t place = 0; view.floor == 0 && place < interiors.size(); ++place) {
        const sim::Interior& in = interiors[place];
        if (in.chambers.empty()) continue;
        const bool picked = selectedSite >= 0 && viewer::siteOfPlace(sim, static_cast<int>(place)) == selectedSite;
        const SDL_Color colour{230, 232, 240, static_cast<Uint8>(picked ? 200 : 55)};
        SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, colour.a);
        for (const sim::Chamber& room : in.chambers) {
            const std::int32_t hx = room.halfX + 200, hy = room.halfY + 200;
            const SDL_FPoint low = view.toScreen({room.centre.x - hx, room.centre.y - hy, 0});
            const SDL_FRect walls{low.x, low.y, 2 * hx * view.pixelsPerMillimetre, 2 * hy * view.pixelsPerMillimetre};
            mapRect(renderer, &walls);
            // The doorway: a short bright stroke in the wall to the corridor.
            const SDL_FPoint door = view.toScreen(room.door);
            const SDL_FRect way{door.x - mapPx(2), door.y - mapPx(2), mapPx(4), mapPx(4)};
            SDL_RenderFillRect(renderer, &way);
            const char* name = kShort[static_cast<int>(room.kind)];
            if (picked && walls.w >= mapPx(std::strlen(name) * 8.0f) && walls.h >= mapPx(10)) {
                SDL_SetRenderScale(renderer, gMap, gMap);
                SDL_RenderDebugText(renderer, (walls.x + walls.w / 2) / gMap - std::strlen(name) * 4.0f,
                                    (walls.y + walls.h / 2) / gMap - 4, name);
                SDL_SetRenderScale(renderer, 1, 1);
            }
        }
        const SDL_FPoint from = view.toScreen(in.entrance), to = view.toScreen(in.end);
        SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, static_cast<Uint8>(colour.a / 2));
        mapLine(renderer, from.x, from.y, to.x, to.y);
    }
}

// The ground of a predefined map: parks, roads and water first, then what stands on them.
void drawThings(SDL_Renderer* renderer, SDL_Texture* disc, const MapView& view, const sim::Simulation& sim,
                const Filter& filter, const std::vector<std::string>* icons,
                const std::vector<std::string>* siteIcons) {
    const sim::Taxonomy& types = sim.types();
    static ThickLines lines;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    // The ground in layers (landscape, water, surfaces), then what stands on it.
    for (int layer = 0; layer < 4; ++layer) {
        for (const sim::MapThing& thing : sim.map()->things) {
            const sim::TypeInfo& type = types[thing.type];
            if (layer != type.layer) continue;
            const bool ground = type.layer < 3 && type.role == sim::Role::None;
            SDL_Color colour = colourOf(type);
            const bool building = type.role != sim::Role::None;
            colour.a = building ? 90 : type.solid ? 210 : 150;
            if (ground) {  // opaque, and dim, so that what moves about on it stands out
                const float shade = type.layer == 1 ? 0.7f : 0.55f;
                colour = {static_cast<Uint8>(colour.r * shade), static_cast<Uint8>(colour.g * shade),
                          static_cast<Uint8>(colour.b * shade), 255};
            }
            // Seen from an upper floor, the rest of the world is further down.
            const bool stairs = type.climb;
            const bool here = stairs          ? thing.level == view.floor || thing.level + 1 == view.floor
                              : thing.floors  ? view.floor < thing.floors
                                              : view.floor == 0;
            if (stairs) colour.a = 230;
            if (thing.floors) colour.a = 50;
            if (!here) colour.a = static_cast<Uint8>(colour.a / 3);
            if (filter.active()) {
                const bool picked = filter.covers(types, thing.type);
                colour.a = picked ? (thing.floors ? 120 : 255) : static_cast<Uint8>(colour.a / 4);
            }
            if (thing.shape == sim::Shape::Box) {
                const SDL_FPoint low = view.toScreen({thing.at.x - thing.half.x, thing.at.y - thing.half.y, 0});
                const SDL_FPoint high = view.toScreen({thing.at.x + thing.half.x, thing.at.y + thing.half.y, 0});
                const SDL_FRect area{low.x, low.y, high.x - low.x, high.y - low.y};
                SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, colour.a);
                SDL_RenderFillRect(renderer, &area);
                if (thing.floors && here) {  // its walls, with the doorways on the ground floor
                    const float wall = std::max(mapPx(1.5f), sim::kWall * view.pixelsPerMillimetre);
                    const float gap = view.floor == 0 ? sim::kDoorWidth / 2 * view.pixelsPerMillimetre : 0.0f;
                    const float middle = (low.x + high.x) / 2;
                    const SDL_Color solid{colour.r, colour.g, colour.b, 255};
                    lines.add(low, {low.x, high.y}, wall, solid);
                    lines.add({high.x, low.y}, high, wall, solid);
                    for (const float y : {low.y, high.y}) {
                        lines.add({low.x, y}, {middle - gap, y}, wall, solid);
                        lines.add({middle + gap, y}, {high.x, y}, wall, solid);
                    }
                }
            } else if (thing.shape == sim::Shape::Circle) {
                const SDL_FPoint centre = view.toScreen(thing.at);
                const float size = std::max(mapPx(2), static_cast<float>(thing.radius) * view.pixelsPerMillimetre);
                const SDL_FRect area{centre.x - size, centre.y - size, 2 * size, 2 * size};
                SDL_SetTextureColorMod(disc, colour.r, colour.g, colour.b);
                SDL_SetTextureAlphaMod(disc, colour.a);
                SDL_RenderTexture(renderer, disc, nullptr, &area);
            } else {
                const float width =
                    std::max(mapPx(1), 2 * static_cast<float>(thing.radius) * view.pixelsPerMillimetre);
                for (std::size_t p = 1; p < thing.points.size(); ++p) {
                    const SDL_FPoint from = view.toScreen(thing.points[p - 1]), to = view.toScreen(thing.points[p]);
                    lines.add(from, to, width, {colour.r, colour.g, colour.b, colour.a});
                    const float length = std::hypot(to.x - from.x, to.y - from.y);
                    if (type.over && length > 0) {  // a bridge has a rail along each side
                        const float x = (from.y - to.y) / length * width / 2, y = (to.x - from.x) / length * width / 2;
                        for (const float side : {-1.0f, 1.0f}) {
                            lines.add({from.x + side * x, from.y + side * y}, {to.x + side * x, to.y + side * y},
                                      std::max(mapPx(1.5f), width / 10), {210, 190, 150, colour.a});
                        }
                    }
                }
            }
            const std::vector<std::string>* symbols = building ? siteIcons : icons;
            if (symbols && !ground && thing.shape != sim::Shape::Line && !(*symbols)[thing.type].empty() && here) {
                // As large as fits in what it stands on; small things keep a size that reads.
                const std::int32_t across = thing.shape == sim::Shape::Box ? 2 * std::min(thing.half.x, thing.half.y)
                                                                           : 2 * thing.radius;
                const float fits = static_cast<float>(building ? across : std::max(across, 2000)) * view.pixelsPerMillimetre;
                const float size = symbolSize(std::max((building ? 0.8f * fits : fits) * gIconShrink, mapPx(14)));
                // A large one is seen through, so that who is inside stays in sight.
                float alpha = static_cast<float>(std::min(255, colour.a * 3));
                if (building) {
                    alpha = std::clamp(255 * mapPx(20) / size, 60.0f, 150.0f) * std::min(1.0f, colour.a / 50.0f);
                }
                drawSymbol((*symbols)[thing.type], view.toScreen(thing.at), size,
                           {colour.r, colour.g, colour.b, static_cast<Uint8>(alpha)});
            } else if (building) {
                colour.a = static_cast<Uint8>(std::min(255, colour.a * 2));
                const float size = mapPx(type.role == sim::Role::Hospital ? 9.0f : 5.0f);
                colour.a = std::max<Uint8>(colour.a, filter.active() ? 45 : 150);
                drawPattern(renderer, placeMark(type.role), view.toScreen(thing.at), size, colour);
                if (medicalRole(type.role)) drawPattern(renderer, viewer::plusMark(), view.toScreen(thing.at), size, colour);
            }
        }
        lines.draw(renderer);
    }
}

void drawMap(SDL_Renderer* renderer, SDL_Texture* disc, const MapView& view, const sim::Simulation& sim,
             float radius, std::optional<std::size_t> selected, std::optional<std::size_t> hovered,
             const Paths& paths) {
    const SDL_FRect ground{view.left, view.top, view.size, view.size};
    SDL_SetRenderDrawColor(renderer, 34, 38, 46, 255);
    SDL_RenderFillRect(renderer, &ground);
    // Zoomed in, much of the map lies outside the square.
    const SDL_Rect clip{static_cast<int>(view.left), static_cast<int>(view.top), static_cast<int>(view.size),
                        static_cast<int>(view.size)};
    SDL_SetRenderClipRect(renderer, &clip);

    const float r = radius;
    const auto dot = [&](const sim::Vec3i& position, float size, SDL_Color colour) {
        const SDL_FPoint centre = view.toScreen(position);
        const SDL_FRect target{centre.x - size, centre.y - size, 2 * size, 2 * size};
        SDL_SetTextureColorMod(disc, colour.r, colour.g, colour.b);
        SDL_SetTextureAlphaMod(disc, colour.a);
        SDL_RenderTexture(renderer, disc, nullptr, &target);
    };
    // Symbols lie over everything SDL draws, and stay inside the map.
    ImGui::GetBackgroundDrawList()->PushClipRect({view.left, view.top}, {view.left + view.size, view.top + view.size});
    if (sim.map()) drawThings(renderer, disc, view, sim, paths.filter, paths.icons, paths.siteIcons);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    drawInteriors(renderer, view, sim, paths.selectedSite);
    drawBlasts(renderer, view, sim, view.floor);
    const auto elsewhere = [&](const sim::Vec3i& p) { return view.floors > 1 && sim::floorOf(p) != view.floor; };
    // Noted ticks later than now (after a seek back) do not count yet.
    const auto faded = [&](std::size_t i) {
        if (paths.filter.active()) return !matches(sim, i, paths.filter);
        return paths.affected && ((*paths.affected)[i] == 0 || (*paths.affected)[i] > sim.tick());
    };
    // Paths lie under everything else.
    static ThickLines lines;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    if (paths.allNpcs || paths.creatures || paths.moving) {
        // Fainter the more there are, so that they do not fill the map.
        const int alpha = sim.entities().size() > 5000 ? 18 : sim.entities().size() > 200 ? 45 : 110;
        const auto colourOf = [&](std::size_t i) -> std::optional<SDL_Color> {
            const sim::EntityKind kind = sim.entities()[i].kind;
            const bool wanted = kind == sim::EntityKind::Npc            ? paths.allNpcs
                                : kind == sim::EntityKind::Creature     ? paths.creatures
                                : kind == sim::EntityKind::MovingObject ? paths.moving
                                                                        : false;
            if (!wanted) return std::nullopt;
            SDL_Color colour = kind == sim::EntityKind::Npc        ? SDL_Color{120, 200, 255, 255}
                               : kind == sim::EntityKind::Creature ? SDL_Color{130, 230, 130, 255}
                                                                   : SDL_Color{240, 170, 90, 255};
            return colour;
        };
        // For the few lines drawn over the pictures.
        const auto strengthOf = [&](std::size_t i) {
            const bool grouped = paths.filter.active() || paths.affected;
            if (faded(i) || (selected && !grouped)) return alpha / 2;
            return grouped ? std::min(255, alpha * 4) : alpha;
        };
        // With something to look at, every path is one faint picture, and over it those picked
        // or affected are another: crossing lines get no brighter however many there are. With
        // nothing to look at, faint lines add up and show where the traffic is.
        const bool grouped = paths.filter.active() || paths.affected;
        const bool focus = grouped || selected.has_value();
        // A long loop is hundreds of thousands of lines. They are kept as pictures: drawn anew
        // when the view or what is shown changes or time goes back, otherwise only added to.
        static PathLayer layer, strong;
        std::uint64_t key = 1469598103934665603ull;
        const auto note = [&](std::uint64_t value) { key = (key ^ value) * 1099511628211ull; };
        const SDL_FPoint origin = view.toScreen({0, 0, 0}), unit = view.toScreen({100'000, 100'000, 0});
        for (const float value : {origin.x, origin.y, unit.x, unit.y, paths.width}) note(std::bit_cast<std::uint32_t>(value));
        const sim::SimConfig& config = sim.config();
        for (const std::uint64_t value : {std::uint64_t{config.seed}, std::uint64_t{config.map}, std::uint64_t{config.entityCount},
                                          std::uint64_t{config.loopSeconds}, std::uint64_t{config.days},
                                          std::uint64_t{sim.loopsCompleted()}, std::uint64_t{paths.whole},
                                          std::uint64_t{paths.allNpcs}, std::uint64_t{paths.creatures},
                                          std::uint64_t{paths.moving}, std::uint64_t{focus}}) {
            note(value);
        }
        const std::uint32_t now = paths.whole ? 0 : sim.tick();
        // Adds what has been walked since a picture was last drawn, for those `from` gives a
        // tick to start at.
        const auto walked = [&](const auto& from) {
            ThickLines kept;
            for (std::size_t i = 0; i < sim.entities().size(); ++i) {
                auto colour = colourOf(i);
                if (!colour) continue;
                const std::optional<std::uint32_t> since = from(i);
                if (!since) continue;
                if (!focus) colour->a = static_cast<Uint8>(alpha);
                eachLeg(sim, i, *since, sim.loopTicks(), paths.whole, [&](const sim::Vec3i& a, const sim::Vec3i& b, bool detour) {
                    const SDL_FPoint u = view.toScreen(a), v = view.toScreen(b);
                    if (!detour) {
                        kept.add(u, v, paths.width, *colour);
                    } else if (!paths.whole) {
                        // The dashes are placed by where the line lies, so that a stretch added
                        // later carries the pattern on.
                        const float length = std::hypot(v.x - u.x, v.y - u.y);
                        if (length <= 0) return;
                        float gone = std::fmod((u.x * (v.x - u.x) + u.y * (v.y - u.y)) / length, mapPx(12));
                        if (gone < 0) gone += mapPx(12);
                        addDashed(kept, u, v, paths.width, *colour, gone);
                    }
                });
                if (kept.size() > 60'000) kept.draw(renderer);
            }
            kept.draw(renderer);
        };
        {
            const bool anew = layer.begin(renderer, key, 0, now);
            const std::uint64_t started = SDL_GetTicksNS();
            if (anew || now > layer.drawnTo) {
                const std::uint32_t since = anew ? 0 : layer.drawnTo;
                walked([&](std::size_t) { return std::optional<std::uint32_t>{since}; });
                layer.drawnTo = now;
                if (anew) layer.took(SDL_GetTicksNS() - started);
            }
            layer.end(renderer, focus ? std::min(255, alpha * 3 / 4 + 8) : 255);
        }
        if (grouped) {
            // Who is in the upper picture. Someone new is added to it, whole; only when someone
            // has to come out is it drawn again.
            static std::vector<char> inside;
            static std::uint64_t drawnKey = 0, redrawn = 0;
            inside.resize(sim.entities().size());
            bool again = drawnKey != key || now < strong.drawnTo;
            for (std::size_t i = 0; i < inside.size() && !again; ++i) again = inside[i] && faded(i);
            if (again) ++redrawn, drawnKey = key;
            const bool anew = strong.begin(renderer, key ^ (redrawn * 1099511628211ull), 0, now);
            if (anew) std::fill(inside.begin(), inside.end(), char{0});
            const std::uint32_t since = strong.drawnTo;
            walked([&](std::size_t i) -> std::optional<std::uint32_t> {
                if (faded(i)) return std::nullopt;
                if (!inside[i]) {
                    inside[i] = 1;
                    return 0;
                }
                if (now > since) return since;
                return std::nullopt;
            });
            strong.drawnTo = now;
            strong.end(renderer, std::min(255, alpha * 4));
        }
        // A small pick from the legend also shows where it is still going; a large one would
        // be a tangle, and is not cached like the walked paths.
        if (paths.highlightWhole && !paths.whole && paths.filter.active()) {
            std::vector<std::size_t> picked;
            for (std::size_t i = 0; i < sim.entities().size() && picked.size() <= kMostAhead; ++i) {
                if (colourOf(i) && matches(sim, i, paths.filter)) picked.push_back(i);
            }
            if (picked.size() <= kMostAhead) {
                for (const std::size_t i : picked) {
                    SDL_Color colour = *colourOf(i);
                    colour.a = static_cast<Uint8>(strengthOf(i));
                    addAhead(lines, view, sim, i, colour, paths.width);
                }
            }
        }
        // With whole paths the pictures are not added to as time goes, so what has been walked
        // of the detours is drawn over them every time.
        for (std::size_t i = 0; paths.whole && i < sim.entities().size(); ++i) {
            if (sim.trailOf(i).empty()) continue;
            auto colour = colourOf(i);
            if (!colour) continue;
            colour->a = static_cast<Uint8>(strengthOf(i));
            float gone = 0;
            eachLeg(sim, i, 0, sim.loopTicks(), paths.whole, [&](const sim::Vec3i& a, const sim::Vec3i& b, bool) {
                addDashed(lines, view.toScreen(a), view.toScreen(b), paths.width, *colour, gone);
            }, false);
        }
    }
    if (paths.echoes) {
        for (std::size_t echo = 0; echo < paths.echoes->size(); ++echo) {
            const Path& path = (*paths.echoes)[echo];
            // A legend pick fades every path but that of a picked Echo.
            const bool dim = paths.filter.active() && !paths.filter.has({By::Avatar, static_cast<int>(echo)});
            const SDL_Color colour{190, 140, 255, static_cast<Uint8>(dim ? 45 : selected ? 90 : 255)};
            for (std::size_t p = 1; p < path.size(); ++p) {
                lines.add(view.toScreen(path[p - 1]), view.toScreen(path[p]), paths.echoWidth, colour);
            }
        }
    }
    // The legs that lead to the selected place: from where they are, or where they will set
    // off, to the door.
    if (paths.comers) {
        const auto leg = [&](const viewer::Comer& comer, SDL_Color colour, float width) {
            const std::size_t i = comer.entity;
            if (i >= sim.entities().size()) return;
            if (comer.offPlan) {
                sim::Vec3i from = sim.positions()[i];
                for (const sim::Vec3i& to : sim.wayAhead(i)) {
                    lines.add(view.toScreen(from), view.toScreen(to), width, colour);
                    from = to;
                }
                return;
            }
            const auto route = sim.routeOf(i);
            const std::uint32_t begin = std::max(comer.leave, sim.tick());
            for (std::size_t w = 1; w < route.size() && route[w - 1].tick < comer.arrive; ++w) {
                if (route[w].tick <= begin || route[w - 1].position == route[w].position) continue;
                lines.add(view.toScreen(route[w - 1].position), view.toScreen(route[w].position), width, colour);
            }
        };
        if (paths.showLater) {
            for (const viewer::Comer& comer : paths.comers->later) leg(comer, kLaterColour, std::max(mapPx(1), paths.width - mapPx(1)));
        }
        if (paths.showNext) {
            for (const viewer::Comer& comer : paths.comers->next) leg(comer, kNextColour, paths.width);
        }
    }
    lines.draw(renderer);
    // Buildings: a symbol for what they are for, in their type's colour.
    for (const sim::Place& place : sim.places()) {
        if (sim.map()) break;  // drawn with the map
        const sim::TypeInfo& type = sim.types()[place.type];
        const float size = mapPx(type.role == sim::Role::Hospital ? 11.0f : 7.0f);
        SDL_Color colour = colourOf(type);
        if (paths.filter.active() && !paths.filter.covers(sim.types(), place.type)) {
            colour.a = 45;
        }
        if (paths.siteIcons && !(*paths.siteIcons)[place.type].empty()) {
            drawSymbol((*paths.siteIcons)[place.type], view.toScreen(place.position),
                       symbolSize(std::max(mapPx(18), 4000 * view.pixelsPerMillimetre)), colour);
            continue;
        }
        drawPattern(renderer, placeMark(type.role), view.toScreen(place.position), size, colour);
        if (medicalRole(type.role)) {
            drawPattern(renderer, viewer::plusMark(), view.toScreen(place.position), size, colour);
        }
    }
    static const viewer::Pattern plus = viewer::plusMark(), cross = viewer::crossMark();
    // One entity and everything about it, at a size and strength of its own.
    const auto drawEntity = [&](std::size_t i, float r, Uint8 strength) {
        const float ring = std::max(r + mapPx(3), mapPx(5));
        const sim::Entity& entity = sim.entities()[i];
        const sim::Vec3i& position = sim.positions()[i];
        const bool dead = entity.condition == sim::Condition::Dead;
        SDL_Color colour = dead ? kDeadColour : colourOf(sim.types()[entity.type]);
        colour.a = elsewhere(position) ? std::min<Uint8>(strength, 28) : strength;
        // The marks around a faded entity fade with it.
        const auto shade = [&colour](SDL_Color mark) {
            mark.a = colour.a;
            return mark;
        };
        const std::string* symbol = paths.icons ? &(*paths.icons)[entity.type] : nullptr;
        if (symbol && !symbol->empty()) drawSymbol(*symbol, view.toScreen(position), symbolSize(mapPx(8) * paths.growth + 3 * r), colour);
        else dot(position, r, colour);
        if (dead) {
            drawPattern(renderer, cross, view.toScreen(position), ring, shade(kDeadMark));
            return;  // a dead body needs no further status
        }
        if (entity.condition == sim::Condition::Injured) {
            drawPattern(renderer, plus, view.toScreen(position), ring, shade(kInjuredMark));
        }
        if (entity.state != sim::EntityState::Neutral) {
            const StatusStyle& style = styleOf(entity.state);
            drawPattern(renderer, style.pattern, view.toScreen(position), ring, shade(style.colour));
        }
        if (const std::uint8_t mood = sim.moodOf(i)) {
            SDL_FPoint at = view.toScreen(position);
            at.x += ring;
            at.y -= ring;
            for (const MoodStyle& style : kMoodStyles) {
                if ((mood & style.mood) == 0) continue;
                const float side = std::max(mapPx(2), r);
                const SDL_FRect mark{at.x, at.y - side, side, side};
                SDL_SetRenderDrawColor(renderer, style.colour.r, style.colour.g, style.colour.b, colour.a);
                SDL_RenderFillRect(renderer, &mark);
                at.x += side + mapPx(1);
            }
        }
    };
    // Three levels: the one looked at stands out, what else was picked in the legend is a
    // step back from it, and everything else is faded.
    constexpr Uint8 kFull = 255, kPicked = 150, kRest = 45;
    const std::optional<std::size_t> focus =
        selected && *selected < sim.entities().size() ? selected : std::nullopt;
    // With a place selected and people shown on their way to it, everyone else steps back.
    std::vector<std::uint8_t> coming;
    if (paths.comers) {
        const auto note = [&](const std::vector<viewer::Comer>& list) {
            for (const viewer::Comer& comer : list) {
                if (coming.empty()) coming.assign(sim.entities().size(), 0);
                if (comer.entity < coming.size()) coming[comer.entity] = 1;
            }
        };
        if (paths.showNext) note(paths.comers->next);
        if (paths.showLater) note(paths.comers->later);
    }
    for (std::size_t i = 0; i < sim.entities().size(); ++i) {
        if (focus == i) continue;
        Uint8 strength = faded(i) ? kRest : kFull;
        // A symbol is thinner than a dot, so it is dimmed less.
        if (focus && strength == kFull) strength = paths.filter.active() ? kPicked : paths.icons ? kPicked : kRest + 20;
        if (!focus && !coming.empty() && !coming[i] && strength == kFull) strength = kRest + 30;
        if (hovered == i) strength = kFull;
        drawEntity(i, r, strength);
    }

    if (paths.comers) {
        const auto ring = [&](const std::vector<viewer::Comer>& list, SDL_Color colour) {
            SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, 255);
            for (const viewer::Comer& comer : list) {
                if (comer.entity < sim.entities().size()) {
                    drawCircle(renderer, view.toScreen(sim.positions()[comer.entity]), r + mapPx(4));
                }
            }
        };
        if (paths.showLater) ring(paths.comers->later, kLaterColour);
        if (paths.showNext) ring(paths.comers->next, kNextColour);
    }

    // The building or thing looked at: an outline, yellow when selected.
    const auto outline = [&](int site, SDL_Color colour) {
        if (site < 0 || site >= viewer::siteCount(sim)) return;
        // Not around the landscape: that is the whole map, or most of it.
        if (sim.map() && sim.types()[viewer::siteType(sim, site)].layer == 0) return;
        SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, colour.a);
        const sim::MapThing* thing = sim.map() ? &sim.map()->things[static_cast<std::size_t>(site)] : nullptr;
        if (thing && thing->shape == sim::Shape::Box) {
            const SDL_FPoint low = view.toScreen({thing->at.x - thing->half.x, thing->at.y - thing->half.y, 0});
            const SDL_FPoint high = view.toScreen({thing->at.x + thing->half.x, thing->at.y + thing->half.y, 0});
            for (const float grow : {1.0f, 2.0f, 3.0f}) {
                const float out = mapPx(grow);
                const SDL_FRect area{low.x - out, low.y - out, high.x - low.x + 2 * out, high.y - low.y + 2 * out};
                mapRect(renderer, &area);
            }
        } else if (thing && thing->shape == sim::Shape::Line) {
            // Seen through: a road is wide, and what is on it has to stay visible.
            ThickLines edge;
            colour.a = 70;
            for (std::size_t p = 1; p < thing->points.size(); ++p) {
                edge.add(view.toScreen(thing->points[p - 1]), view.toScreen(thing->points[p]),
                         std::max(mapPx(3), 2 * static_cast<float>(thing->radius) * view.pixelsPerMillimetre + mapPx(2)), colour);
            }
            edge.draw(renderer);
        } else {
            const float size = thing ? static_cast<float>(thing->radius) * view.pixelsPerMillimetre : mapPx(12);
            for (const float grow : {2.0f, 3.0f, 4.0f}) {
                drawCircle(renderer, view.toScreen(viewer::siteCentre(sim, site)), size + mapPx(grow));
            }
        }
    };
    // Everything that has happened so far: where the events struck, and all who are changed.
    if (paths.happened) {
        const SDL_Color orange{255, 170, 40, 255};
        SDL_SetRenderDrawColor(renderer, orange.r, orange.g, orange.b, 255);
        for (const sim::Incident& incident : sim.incidents()) {
            if (!hasHappened(sim, incident)) continue;
            for (const float size : {9.0f, 14.0f}) drawCircle(renderer, view.toScreen(incident.where), mapPx(size));
            if (incident.place >= 0) outline(viewer::siteOfPlace(sim, incident.place), orange);
        }
        SDL_SetRenderDrawColor(renderer, orange.r, orange.g, orange.b, 255);
        for (std::size_t i = 0; paths.affected && i < sim.entities().size(); ++i) {
            const std::uint32_t since = (*paths.affected)[i];
            if (since != 0 && since <= sim.tick()) drawCircle(renderer, view.toScreen(sim.positions()[i]), r + mapPx(4));
        }
    }
    if (paths.crowdSites) {
        for (const int site : *paths.crowdSites) outline(site, {255, 255, 255, 255});
    }
    if (paths.crowd) {
        // At full strength and larger, ringed twice: to be found at a glance, also among faded ones.
        for (const std::size_t i : *paths.crowd) {
            if (i >= sim.entities().size()) continue;
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            drawEntity(i, r * 1.5f, kFull);
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            for (const float grow : {5.0f, 6.0f, 7.0f}) drawCircle(renderer, view.toScreen(sim.positions()[i]), r + mapPx(grow));
        }
    }
    if (paths.hoveredSite != paths.selectedSite) outline(paths.hoveredSite, {255, 255, 255, 255});
    outline(paths.selectedSite, {255, 230, 90, 255});
    if (selected && (paths.relatedBuildings || paths.relatedLines)) {
        const SDL_FPoint from = view.toScreen(sim.positions()[*selected]);
        // Home, work and school, and the other places of the day's plan, been to or still to come.
        struct Link {
            int site;
            std::string words;
            bool own;  // theirs, against one they only visit
        };
        std::vector<Link> links;
        for (const auto& [site, what] : relatedSites(sim, *selected)) links.push_back({site, what, true});
        if (sim.entities()[*selected].kind == sim::EntityKind::Npc) {
            const std::uint32_t day = sim.loopTicks() / sim.config().days;
            const std::uint32_t today = sim.tick() / day;
            for (const viewer::Stop& stop : viewer::itinerary(sim, *selected)) {
                if (stop.site < 0 || stop.from / day != today) continue;
                if (std::any_of(links.begin(), links.end(), [&](const Link& l) { return l.site == stop.site; })) continue;
                const char* when = viewer::calledOff(sim, *selected, stop) ? "called off"
                                   : stop.to <= sim.tick()                       ? "was here"
                                   : stop.from <= sim.tick()                     ? "going now"
                                                                                 : "goes later";
                links.push_back({stop.site, when, false});
            }
        }
        std::vector<int> labelled;
        for (const Link& link : links) {
            const SDL_Color colour = link.own ? kRelatedColour : kPlanColour;
            if (paths.relatedBuildings && link.site != paths.selectedSite) outline(link.site, colour);
            if (!paths.relatedLines) continue;
            const SDL_FPoint to = view.toScreen(viewer::siteCentre(sim, link.site));
            // Dotted, thick, each dot on a dark rim so that it reads on any ground.
            const float grown = std::clamp(std::sqrt(paths.growth), 1.0f, 2.0f);
            const float size1 = mapPx(3.5f) * grown, step = 3 * size1;
            const float dx = to.x - from.x, dy = to.y - from.y, length = std::hypot(dx, dy);
            for (float along = step; along < length; along += step) {
                const SDL_FPoint at{from.x + dx * along / length, from.y + dy * along / length};
                for (const auto& [round, tint] : {std::pair{size1 + mapPx(1.5f), SDL_Color{15, 20, 18, 255}},
                                                   std::pair{size1, colour}}) {
                    const SDL_FRect area{at.x - round, at.y - round, 2 * round, 2 * round};
                    SDL_SetTextureColorMod(disc, tint.r, tint.g, tint.b);
                    SDL_SetTextureAlphaMod(disc, tint.a);
                    SDL_RenderTexture(renderer, disc, nullptr, &area);
                }
            }
            // At the building, one under the other if it is more than one thing to them.
            // Large from far off, where everything else is small; larger again close up.
            const float font = ui(20) * std::clamp(std::sqrt(paths.growth), 1.0f, 2.0f);
            const float below = font * static_cast<float>(std::count(labelled.begin(), labelled.end(), link.site));
            labelled.push_back(link.site);
            const char* words = link.words.c_str();
            const ImVec2 size = gFonts.text ? gFonts.text->CalcTextSizeA(font, FLT_MAX, 0, words) : ImGui::CalcTextSize(words);
            const ImVec2 at{to.x - size.x / 2, to.y + mapPx(8) + below};
            ImDrawList* over = ImGui::GetBackgroundDrawList();
            over->AddRectFilled({at.x - mapPx(4), at.y}, {at.x + size.x + mapPx(4), at.y + size.y}, IM_COL32(15, 20, 18, 230), mapPx(3));
            over->AddText(gFonts.text, font, at, IM_COL32(colour.r, colour.g, colour.b, 255), words);
        }
    }
    if (paths.object && *paths.object < sim.entities().size()) {
        SDL_SetRenderDrawColor(renderer, 255, 230, 90, 255);
        for (const float grow : {6.0f, 8.0f}) drawCircle(renderer, view.toScreen(sim.positions()[*paths.object]), r + mapPx(grow));
    }
    if (paths.spot) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        for (const float size : {6.0f, 11.0f}) drawCircle(renderer, view.toScreen(*paths.spot), mapPx(size));
    }

    if (hovered && hovered != selected) {
        drawPath(renderer, view, sim, *hovered, {255, 255, 255, 255}, paths.width + mapPx(1), paths.whole,
                 paths.highlightWhole);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        drawCircle(renderer, view.toScreen(sim.positions()[*hovered]), r + mapPx(10));
    }
    if (selected) {
        drawPath(renderer, view, sim, *selected, {230, 205, 60, 255}, paths.focusWidth, paths.whole,
                 paths.highlightWhole);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        drawEntity(*selected, paths.focusRadius, kFull);  // on top of its path and neighbours
        SDL_SetRenderDrawColor(renderer, 255, 230, 90, 255);
        drawCircle(renderer, view.toScreen(sim.positions()[*selected]), paths.focusRadius + mapPx(8));
    }

    // Echoes, then the live player on top.
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const auto avatars = sim.avatars();
    for (std::size_t i = 0; i < avatars.size(); ++i) {
        const bool live = i + 1 == avatars.size();
        SDL_FColor colour = live ? SDL_FColor{1.0f, 0.3f, 0.9f, 1.0f} : SDL_FColor{0.75f, 0.55f, 1.0f, 0.65f};
        if (paths.filter.active() && !paths.filter.has({By::Avatar, static_cast<int>(i)})) {
            colour.a = 0.18f;
        }
        if (elsewhere(avatars[i].position)) colour.a *= 0.3f;
        const float reach = r + mapPx(live ? 6.0f : 4.0f);
        const SDL_FPoint at = view.toScreen(avatars[i].position);
        if (paths.icons) {  // over the symbols, so that you are never hidden by one
            ImGui::GetBackgroundDrawList()->AddQuadFilled(
                {at.x, at.y - reach}, {at.x + reach, at.y}, {at.x, at.y + reach}, {at.x - reach, at.y},
                ImGui::ColorConvertFloat4ToU32({colour.r, colour.g, colour.b, colour.a}));
        } else {
            drawDiamond(renderer, at, reach, colour);
        }
    }
    ImGui::GetBackgroundDrawList()->PopClipRect();
    SDL_SetRenderClipRect(renderer, nullptr);
}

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
    int state[10] = {};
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
        ImGui::Begin("Legend (click to highlight)", nullptr,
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
        // The kinds of thing, and under them, apart, what a selection can be narrowed by.
        ImGui::BeginChild("tree", {0, ImGui::GetContentRegionAvail().y * 0.52f});

        if (branch("You", "You and your Echoes", filter, std::nullopt, true)) {
            const auto avatars = sim.avatars().size();
            const ImU32 live = IM_COL32(255, 77, 230, 255), echo = IM_COL32(190, 140, 255, 190);
            leaf("Present you", filter, {By::Avatar, static_cast<int>(avatars) - 1}, DiamondMark{live}, 1);
            for (std::size_t e = 0; e + 1 < avatars; ++e) {
                const std::string name = "Echo " + std::to_string(e + 1);
                leaf(name.c_str(), filter, {By::Avatar, static_cast<int>(e)}, DiamondMark{echo}, 1);
            }
            ImGui::TreePop();
        }
        for (const std::uint8_t child : types[0].children) typeNode(types, counts, child, filter, true);
        if (toEnd) ImGui::SetScrollHereY(1);
        ImGui::EndChild();

        ImGui::SeparatorText("Narrow it down");
        ImGui::BeginChild("narrow");
        // A section is shown if it has a row to show.
        static constexpr sim::EntityState kPhysical[] = {sim::EntityState::Held, sim::EntityState::Knocked,
                                                         sim::EntityState::Displaced};
        static constexpr sim::EntityState kBehaviour[] = {
            sim::EntityState::Neutral, sim::EntityState::Returning, sim::EntityState::SeekingCare,
            sim::EntityState::Resting, sim::EntityState::CallingAmbulance, sim::EntityState::CallingFriend,
            sim::EntityState::GoingHome};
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
struct ListView {
    bool selection = false;  // the Selection tab rather than All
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
            case kColumnZ: key.number = sim.positions()[i].z; break;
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
                std::optional<std::size_t>& hovered, float height) {
    beginPanel("Entities", 0, kListWidth, listHeight(height), legendHeight(height));

    // A new pick in the legend brings up the Selection tab; dropping the last goes back.
    std::optional<bool> show;
    if (!(picked == view.seen)) show = picked.active();
    view.seen = picked;
    int chosen = 0;
    if (picked.active()) {
        for (std::size_t i = 0; i < sim.entities().size(); ++i) chosen += matches(sim, i, picked);
    }
    bool selection = view.selection;
    if (ImGui::BeginTabBar("list")) {
        char label[64];
        std::snprintf(label, sizeof label, "All %zu###all", sim.entities().size());
        if (ImGui::BeginTabItem(label, nullptr, show == false ? ImGuiTabItemFlags_SetSelected : 0)) {
            selection = false;
            ImGui::EndTabItem();
        }
        std::snprintf(label, sizeof label, "Selection %d###selection", chosen);
        if (ImGui::BeginTabItem(label, nullptr, show == true ? ImGuiTabItemFlags_SetSelected : 0)) {
            selection = true;
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    if (selection && !picked.active()) {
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
        if (view.stale || selection != view.selection || !(picked == view.picked) || now - view.builtAt > 250) {
            view.picked = picked;
            view.selection = selection;
            view.rows.clear();
            for (std::uint32_t i = 0; i < sim.entities().size(); ++i) {
                if (!selection || (picked.active() && matches(sim, i, picked))) view.rows.push_back(i);
            }
            sortRows(sim, view);
            view.stale = false;
            view.builtAt = now;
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
                ImGui::Text("%.0f", p.z / 1000.0);  // metres up
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(statusText(sim, i).c_str());
            }
        }
        ImGui::EndTable();
    }
    ImGui::End();
}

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
                                                    "bad news: cancels plans, goes home", "dies: everything is cancelled"};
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
            static constexpr const char* kWhy[] = {"held", "knocked down", "calling", "hurt", "ill", "bad news", "dead"};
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
                                            (thing->floors ? sim::floorOf(p) < thing->floors : sim::floorOf(p) == 0)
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
    } else if (look.picked.active()) {
        groupList(sim, look);
    } else {
        ImGui::TextWrapped("Click a building or a thing to inspect it here. A person or creature is followed, "
                           "at the bottom left, and stays there while you inspect. Clicking the same spot again "
                           "picks what lies under it. A legend row lists its whole group here.");
    }
}

// The followed one, always in the same place at the bottom left.
void followedPanel(const sim::Simulation& sim, const Inspect& look, const std::vector<std::string>& icons,
                   const std::vector<std::size_t>& history, bool& follow, float height) {
    const float top = legendHeight(height) + listHeight(height);
    // A new one is read from the top.
    static std::optional<std::size_t> seen;
    const bool changed = seen != look.selected;
    seen = look.selected;
    if (changed) ImGui::SetNextWindowScroll({0, 0});
    beginPanel("Followed", 0, kListWidth, height - top, top);
    // In the corner whatever is scrolled to, and first, so that nothing else takes its clicks.
    if (look.selected) {
        const ImVec2 at = ImGui::GetCursorPos();
        ImGui::SetCursorPosY(at.y + ImGui::GetScrollY());
        if (closeCross("Stop following (Esc, once nothing else is inspected)")) look.selected.reset();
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
        ImGui::TextWrapped("Nobody followed. Click a person, a creature or anything else that moves.");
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
    ImGui::SameLine();
    if (ImGui::Button("Stop")) look.selected.reset();
    ImGui::SetItemTooltip("Stop following (Esc, once nothing else is inspected)");
    if (look.selected) entityProfile(sim, look, i);
    // As on the right: content getting shorter does not move what is in view.
    const float keep = ImGui::GetScrollY() + ImGui::GetWindowHeight() - ImGui::GetCursorPosY() -
                       ImGui::GetStyle().WindowPadding.y;
    if (keep > 0 && !changed) ImGui::Dummy({1, keep});
    ImGui::End();
}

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
                               "Space: pause. Page Up / Down: floor.\nC: camera on your player.");
        const char* blast = draft.swapMouse ? "middle" : "right";
        const char* pan = draft.swapMouse ? "Right" : "Middle";
        ImGui::Text("Hold %s button: explosion.", blast);
        ImGui::Text("Wheel: zoom (%.1fx). %s drag: move.", zoom, pan);
        ImGui::Checkbox("Move with the right button", &draft.swapMouse);
        ImGui::SetItemTooltip("Swaps the two: right drag moves the map, holding the middle button makes an explosion.");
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
        ImGui::PushItemWidth(ui(210));
        const auto& maps = sim.types().maps();
        const char* current = draft.sim.map == sim::kRandomMap                    ? "Random layout (from the seed)"
                              : draft.sim.map == 0 || draft.sim.map > maps.size() ? "Open ground (random places)"
                                                                                 : maps[draft.sim.map - 1].name.c_str();
        if (ImGui::BeginCombo("Map", current)) {
            for (std::uint32_t m = 0; m <= maps.size(); ++m) {
                const char* name = m == 0 ? "Open ground (random places)" : maps[m - 1].name.c_str();
                if (ImGui::Selectable(name, draft.sim.map == m) && draft.sim.map != m) {
                    // A map brings its size and the number it was laid out for; used at once.
                    draft.sim.map = m;
                    // A level may have a day length of its own; leaving it gives back the usual one.
                    const auto before = sim.config().map;
                    if (before > 0 && before <= maps.size() && maps[before - 1].daySeconds) {
                        draft.sim.loopSeconds = defaults.sim.loopSeconds;
                    }
                    if (m > 0) {
                        draft.sim.mapSizeMetres = maps[m - 1].sizeMetres;
                        draft.sim.entityCount = maps[m - 1].entities;
                        if (maps[m - 1].daySeconds) draft.sim.loopSeconds = maps[m - 1].daySeconds;
                    }
                    entered = true;
                }
            }
            if (ImGui::Selectable("Random layout (from the seed)", draft.sim.map == sim::kRandomMap) &&
                draft.sim.map != sim::kRandomMap) {
                draft.sim.map = sim::kRandomMap;  // of whatever size is set, laid out by the seed
                entered = true;
            }
            ImGui::EndCombo();
        }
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

    if (section("Interaction templates", viewer::kTemplates, draft)) {
        ImGui::PushItemWidth(ui(170));
        float playerSpeed = static_cast<float>(draft.playerSpeed) / 10;
        if (ImGui::SliderFloat("Player m/s", &playerSpeed, 1, 15, "%.1f")) {
            draft.playerSpeed = static_cast<int>(playerSpeed * 10 + 0.5f);
        }
        ImGui::PopItemWidth();
        if (ImGui::Button("Reset to defaults##templates")) draft.playerSpeed = defaults.playerSpeed;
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

// The right-hand panel, one column: the debug controls, and under them what is looked into.
// `reveal` opens the inspector; the panel is not scrolled.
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
};

// The player under the map: transport buttons and playback speed, then the loop as a bar
// with seconds above, ticks below and red marks where a player changed the world.
Transport timeBar(const sim::Simulation& sim, bool& paused, int& speed, float x, float width, float top,
                  int hoverEvent) {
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
    ImGui::SliderInt("##speed", &speed, 1, 32, "speed %dx", ImGuiSliderFlags_Logarithmic);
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
    const ImVec2 size{std::max(ui(50), ImGui::GetContentRegionAvail().x), ui(54)};
    ImGui::InvisibleButton("bar", size);
    const auto tickAt = [&](float mouseX) {
        const float part = std::clamp((mouseX - at.x) / size.x, 0.0f, 1.0f);
        return std::min(static_cast<std::uint32_t>(part * static_cast<float>(total) + 0.5f), last);
    };
    const auto xAt = [&](std::uint32_t tick) {
        return at.x + size.x * static_cast<float>(tick) / static_cast<float>(total);
    };
    if (ImGui::IsItemActive()) target = tickAt(ImGui::GetIO().MousePos.x);
    if (target) paused = true;  // stepping or dragging through time stops it
    else if (ImGui::IsItemHovered()) {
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

    draw->AddLine({xAt(now), barTop - ui(2)}, {xAt(now), barBottom + ui(2)}, IM_COL32(255, 255, 255, 255), ui(2));
    ImGui::End();
    return result;
}

// Makes a world on another thread, showing that it is loading: a large one takes many seconds,
// and a window that answers nothing for that long is marked as not responding.
std::unique_ptr<sim::Simulation> buildWorld(SDL_Window* window, SDL_Renderer* renderer, const sim::SimConfig& config,
                                            const std::shared_ptr<const sim::Taxonomy>& types) {
    auto job = std::async(std::launch::async, [&] { return std::make_unique<sim::Simulation>(config, types); });
    const Uint64 start = SDL_GetTicks();
    // A quick one is not worth a flash of a loading screen.
    auto patience = std::chrono::milliseconds(150);
    while (job.wait_for(patience) != std::future_status::ready) {
        patience = std::chrono::milliseconds(30);
        SDL_PumpEvents();  // what was pressed stays queued for the program
        // Closing goes away at once; the program ends when the build is through.
        if (SDL_HasEvent(SDL_EVENT_QUIT)) SDL_HideWindow(window);
        int width = 0, height = 0;
        SDL_GetRenderOutputSize(renderer, &width, &height);
        SDL_SetRenderDrawColor(renderer, 18, 20, 24, 255);
        SDL_RenderClear(renderer);
        const float middle = static_cast<float>(width) / 2, line = static_cast<float>(height) / 2;
        const Uint64 waited = SDL_GetTicks() - start;
        char text[96];
        std::snprintf(text, sizeof text, "Building the world: %u entities, %u s", config.entityCount,
                      static_cast<unsigned>(waited / 1000));
        SDL_SetRenderScale(renderer, 2 * gUi, 2 * gUi);
        SDL_SetRenderDrawColor(renderer, 220, 225, 235, 255);
        SDL_RenderDebugText(renderer, (middle / gUi - std::strlen(text) * 8.0f) / 2, (line / gUi - 30) / 2, text);
        SDL_SetRenderScale(renderer, 1, 1);
        // A block going to and fro: still at it.
        const float sweep = static_cast<float>(waited % 1600) / 800;
        const SDL_FRect track{middle - ui(160), line + ui(10), ui(320), ui(6)};
        const SDL_FRect block{track.x + (sweep < 1 ? sweep : 2 - sweep) * ui(260), track.y, ui(60), ui(6)};
        SDL_SetRenderDrawColor(renderer, 50, 56, 68, 255);
        SDL_RenderFillRect(renderer, &track);
        SDL_SetRenderDrawColor(renderer, 90, 170, 255, 255);
        SDL_RenderFillRect(renderer, &block);
        SDL_RenderPresent(renderer);
    }
    return job.get();
}

// The types file beside the program, if there is a usable one, else the built-in types.
std::shared_ptr<const sim::Taxonomy> loadTypes(const fs::path& file, std::string& note) {
    std::ifstream stream(file, std::ios::binary);
    if (!stream) return sim::Taxonomy::builtin();
    const std::string text{std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
    std::string error;
    if (auto types = sim::Taxonomy::parse(text, error)) return types;
    note = "types.json is not usable, using the built-in types: " + error;
    return sim::Taxonomy::builtin();
}

// The levels of the source folder, so that there is one place to edit them; on a computer
// without it, the copies beside the program. In file name order.
std::shared_ptr<const sim::Taxonomy> withLevels(std::shared_ptr<const sim::Taxonomy> types, const fs::path& beside,
                                                std::string& note) {
    std::error_code ignored;
    fs::path folder = fromUtf8(LEVELS_DIR);
    if (!fs::is_directory(folder, ignored)) folder = beside;
    std::vector<fs::path> files;
    for (fs::directory_iterator at(folder, ignored), end; !ignored && at != end; at.increment(ignored)) {
        if (at->path().extension() == ".json") files.push_back(at->path());
    }
    std::sort(files.begin(), files.end());
    std::vector<std::string> texts;
    for (const fs::path& file : files) {
        std::ifstream stream(file, std::ios::binary);
        texts.emplace_back(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
    }
    std::string error;
    auto result = sim::Taxonomy::withLevels(*types, texts, error);
    if (!error.empty()) note = "A level was left out: " + error;
    return result;
}

// Makes the interface `scale` times its size at 100%. Text is drawn anew at the size, not
// stretched; the small fixed font only fits 100%, a scalable one takes over elsewhere.
void scaleUi(float scale, ImFont* classic, ImFont* scalable) {
    gUi = scale;
    kListWidth = ui(340);
    kPanelWidth = ui(390);
    kTimeBarHeight = ui(108);
    ImGuiStyle style;
    ImGui::StyleColorsDark(&style);
    style.ScaleAllSizes(scale);
    style.FontSizeBase = 13;
    style.FontScaleDpi = scale;
    ImGui::GetStyle() = style;
    ImGui::GetIO().FontDefault = std::abs(scale - 1) < 0.01f ? classic : scalable;
}

// How large the interface should be in a window: its monitor's scale times the setting, but
// never so large that the side columns leave no room for the map.
float wantedScale(float monitor, int percent, int windowWidth) {
    const float wanted = monitor * static_cast<float>(percent) / 100;
    const float room = static_cast<float>(windowWidth) / (340 + 390 + 260);
    return std::clamp(wanted, 0.75f, std::max(0.75f, room));
}

int run(const Options& options) {
    fs::create_directories(options.settingsDir);
    const fs::path saved = options.settingsDir / "settings.json";
    const char* base = SDL_GetBasePath();
    // What the program came with, and over it what was kept with "Set as default". After a
    // crash the former are loaded, in case the latter caused it.
    const viewer::Settings factory = viewer::loadSettings(fromUtf8(base ? base : "") / "defaults.json");
    const fs::path ownDefaults = options.settingsDir / "my-defaults.json";
    viewer::Settings defaults = viewer::loadSettings(ownDefaults, factory);

    // One marker per version: an older viewer that is still open must not look like a crash.
    viewer::RunMarker marker(options.settingsDir / "running-" CHRONO_VERSION ".marker");
    const bool recovered = marker.previousRunCrashed();
    viewer::Settings active = viewer::startupSettings(saved, recovered ? factory : defaults, recovered);
    viewer::Settings draft = active;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    // The window starts as large as the monitor's scale asks, or maximised if that is too
    // large for the screen.
    const SDL_DisplayID display = SDL_GetPrimaryDisplay();
    const float startScale =
        options.displayScale > 0 ? options.displayScale : std::max(1.0f, SDL_GetDisplayContentScale(display));
    const int startWidth = static_cast<int>(1460 * startScale), startHeight = static_cast<int>(900 * startScale);
    SDL_Rect usable{};
    const bool tooLarge = options.frames == 0 && SDL_GetDisplayUsableBounds(display, &usable) &&
                          (startWidth > usable.w || startHeight > usable.h);
    const bool benchmark = options.mapOnly || options.offScreen;
    const char* const title = benchmark ? "BENCHMARK RUNNING - not the game - Chronography " CHRONO_VERSION
                                        : "Chronography Prototype " CHRONO_VERSION " " CHRONO_BUILD " (stage 4)";
    if (!SDL_CreateWindowAndRenderer(title, tooLarge ? 1460 : startWidth, tooLarge ? 900 : startHeight,
                                     SDL_WINDOW_RESIZABLE | (tooLarge ? SDL_WINDOW_MAXIMIZED : 0) |
                                         (benchmark ? SDL_WINDOW_NOT_FOCUSABLE : 0),
                                     &window, &renderer)) {
        std::fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        return 1;
    }
    if (options.offScreen) SDL_SetWindowPosition(window, -32000, -32000);
    SDL_SetRenderVSync(renderer, active.vsync ? 1 : 0);
    SDL_Texture* disc = makeDisc(renderer);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;  // panel layout is fixed, nothing to remember
    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);
    gFonts = viewer::loadFonts();
    ImFont* const classicFont = ImGui::GetIO().Fonts->Fonts[0];
    ImFont* const scalableFont = ImGui::GetIO().Fonts->AddFontDefaultVector();
    const auto monitorScale = [&] {
        const float scale = options.displayScale > 0 ? options.displayScale : SDL_GetWindowDisplayScale(window);
        return scale > 0 ? scale : 1.0f;
    };
    // Also before the first frame, for the loading screen.
    gUi = monitorScale() * static_cast<float>(active.uiScale) / 100;
    gMap = monitorScale();
    float scaledTo = 0;

    std::string typesNote;
    const auto types = withLevels(loadTypes(fromUtf8(base ? base : "") / "types.json", typesNote),
                                  fromUtf8(base ? base : "") / "levels", typesNote);
    const std::vector<std::string> icons = viewer::loadIcons(fromUtf8(base ? base : "") / "icons.json", *types);
    auto simulation = buildWorld(window, renderer, active.sim, types);
    active.sim = draft.sim = simulation->config();  // a map brings its own size
    std::optional<std::size_t> selected;  // followed
    std::optional<std::size_t> object;    // an entity that stays put, inspected
    if (options.select && *options.select < simulation->entities().size()) {
        (followable(*simulation, *options.select) ? selected : object) = options.select;
    }
    std::vector<std::size_t> history;  // followed of late, the latest first
    bool follow = options.follow, followed = false;
    // The camera on your own player: the C key or the button over the map.
    bool followPlayer = options.followPlayer, followedPlayer = false;
    std::optional<viewer::Pickable> lastPicked;

    // Player input bookkeeping.
    std::optional<std::pair<int, int>> sentMove = std::pair{0, 0};  // last direction sent
    int viewFloor = options.floor;
    int selectedSite = options.site.value_or(-1), litSite = -1, shownSite = -1;
    std::optional<std::size_t> shown;
    float lastClickX = -100, lastClickY = -100;
    sim::SimConfig siteWorld = simulation->config();
    SiteRegulars regulars;
    int revealFrames = 0;
    std::vector<std::vector<viewer::Visit>> plans;
    sim::SimConfig plansOf;
    viewer::Comers comers;
    std::vector<std::size_t> crowd;
    std::vector<int> crowdSites;
    if (selectedSite >= viewer::siteCount(*simulation)) selectedSite = -1;
    std::uint32_t seenLoop = 0;
    std::int32_t sentStep = 0;  // speed of the last movement sent, mm per tick
    ListView list;
    viewer::ScenarioRunner scenario;
    std::vector<Path> echoPaths;  // one per Echo, as shown
    std::vector<Path> echoWalks;  // all of each, made when first needed
    std::optional<std::pair<std::uint32_t, bool>> shownAt;  // the tick and setting echoPaths are for
    std::vector<std::uint32_t> affected;  // per entity, the tick a player first affected it
    std::string sessionNote = typesNote;
    Legend legend;
    Filter picked;  // in the legend
    int pickedEvent = options.event;  // in the list of events
    bool showHappened = options.happened;
    for (std::size_t from = 0; from < options.group.size();) {  // one or more, comma separated
        const std::size_t to = std::min(options.group.find(',', from), options.group.size());
        const std::string name = options.group.substr(from, to - from);
        if (const std::uint8_t type = simulation->types().find(name.c_str()); type != sim::kNoType) {
            picked.picks.push_back({By::Type, type});
        }
        from = to + 1;
    }
    const fs::path sessionFile = options.settingsDir / "session.chrono";
    Uint64 chargeStart = 0;  // when the right button went down on the map, 0 = not charging
    sim::Vec3i chargeAt;
    Camera camera;
    camera.zoom = options.zoom;
    camera.clamp();

    // Forgets everything collected about the world so far.
    const auto forget = [&] {
        affected.assign(simulation->entities().size(), 0);
        echoPaths.clear();
        echoWalks.clear();
        shownAt.reset();
    };
    forget();
    const auto rebuild = [&](const sim::SimConfig& config) {
        simulation.reset();  // free the old one first, large runs need the memory
        simulation = buildWorld(window, renderer, config, types);
        if (selected && *selected >= simulation->entities().size()) selected.reset();
        object.reset();
        history.clear();
        list.rows.clear();
        list.stale = true;
        forget();
        pickedEvent = -1;
    };
    // A restart: nothing scripted carries over.
    const auto restart = [&](const sim::SimConfig& config) {
        scenario.stop();
        rebuild(config);
    };
    // A save runs on its own thread, so that a large one does not stall the picture.
    std::future<std::optional<std::size_t>> saving;
    viewer::CpuMeter cpu;
    Uint64 frameDue = SDL_GetTicksNS();  // of a paced run
    const auto advance = [&] {
        scenario.beforeStep(*simulation);
        if (options.demo == 1) viewer::demoCommands(*simulation, selected);
        if (options.demo == 2) viewer::bigBombCommands(*simulation);
        // New input changes the future, so what was noted about later ticks goes.
        if (simulation->hasQueuedCommands()) {
            for (std::uint32_t& since : affected) {
                if (since > simulation->tick()) since = 0;
            }
        }
        simulation->step();
        if (simulation->tick() == 0) std::fill(affected.begin(), affected.end(), 0);
        for (std::size_t i = 0; i < affected.size(); ++i) {
            const sim::Entity& e = simulation->entities()[i];
            if (affected[i] == 0 && (e.state != sim::EntityState::Neutral || e.condition != sim::Condition::Healthy ||
                                     simulation->moodOf(i) != 0)) {
                affected[i] = simulation->tick();
            }
        }
    };

    constexpr Uint64 kTickNs = SDL_NS_PER_SECOND / sim::kTicksPerSecond;
    Uint64 previous = SDL_GetTicksNS(), owed = 0;
    bool running = true, paused = false;
    long frame = 0;
    Timings timings;
    double frameTotalMs = 0, stepTotalMs = 0, stepMaxMs = 0;
    std::vector<double> frameTimes;  // for the command line report
    long steps = 0;

    while (running) {
        SDL_Event event;
        bool clicked = false, rightDown = false, rightUp = false;
        float clickX = 0, clickY = 0;
        float wheel = 0, wheelX = 0, wheelY = 0, dragX = 0, dragY = 0;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) running = false;
            if (event.type == SDL_EVENT_KEY_DOWN && !ImGui::GetIO().WantTextInput) {
                if (event.key.key == SDLK_PAGEUP) ++viewFloor;  // kept within the map below
                if (event.key.key == SDLK_PAGEDOWN) --viewFloor;
            }
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_C && !event.key.repeat &&
                !ImGui::GetIO().WantTextInput) {
                followPlayer = !followPlayer;
            }
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_SPACE && !event.key.repeat &&
                !ImGui::GetIO().WantTextInput) {
                paused = !paused;
            }
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE && !event.key.repeat &&
                !ImGui::GetIO().WantTextInput) {
                if (object || selectedSite >= 0) object.reset(), selectedSite = -1;
                else selected.reset();
            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                SDL_ConvertEventToRenderCoordinates(renderer, &event);
                const bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
                if (event.button.button == SDL_BUTTON_LEFT && down) clicked = true;
                if (event.button.button == (active.swapMouse ? SDL_BUTTON_MIDDLE : SDL_BUTTON_RIGHT)) {
                    (down ? rightDown : rightUp) = true;
                }
                clickX = event.button.x;
                clickY = event.button.y;
            }
            if (event.type == SDL_EVENT_MOUSE_WHEEL) {
                SDL_ConvertEventToRenderCoordinates(renderer, &event);
                wheel += event.wheel.y;
                wheelX = event.wheel.mouse_x;
                wheelY = event.wheel.mouse_y;
            }
            if (event.type == SDL_EVENT_MOUSE_MOTION && (event.motion.state & (active.swapMouse ? SDL_BUTTON_RMASK : SDL_BUTTON_MMASK))) {
                SDL_ConvertEventToRenderCoordinates(renderer, &event);
                dragX += event.motion.xrel;
                dragY += event.motion.yrel;
            }
        }

        // Send the movement keys to the simulation when they change, and again after a loop
        // restarts. Untouched keys leave a rewound recording to play itself out.
        const bool* keys = SDL_GetKeyboardState(nullptr);
        std::pair<int, int> move{0, 0};
        if (!ImGui::GetIO().WantTextInput) {
            move = {keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A], keys[SDL_SCANCODE_S] - keys[SDL_SCANCODE_W]};
        }
        if (simulation->loopsCompleted() != seenLoop) {
            seenLoop = simulation->loopsCompleted();
            sentMove = std::pair{0, 0};
        }
        // Shift doubles the speed. A changed speed only needs sending while moving;
        // otherwise the next movement carries it.
        const bool sprint = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
        const std::int32_t step =
            active.playerSpeed * 100 / static_cast<int>(sim::kTicksPerSecond) * (sprint ? 2 : 1);
        const bool speedChanged = step != sentStep && move != std::pair{0, 0};
        if (!paused && (move != sentMove || speedChanged)) {
            simulation->queue(sim::Command::move(move.first, move.second, step));
            sentMove = move;
            sentStep = step;
        }
        // Advance the simulation by as many fixed ticks as real time asks for.
        const Uint64 now = SDL_GetTicksNS();
        const double frameMs = static_cast<double>(now - previous) / 1e6;
        if (frame > 0) {
            Timings::smooth(timings.frameMs, frameMs);
            frameTotalMs += frameMs;
            // Not counting the start. A paced run waits between frames, so its work is timed below.
            if (frame > 10 && options.frames > 0 && !options.paced) frameTimes.push_back(frameMs);
        }
        const auto speed = static_cast<Uint64>(active.speed);
        if (!paused) owed += options.fixedStep ? kTickNs * speed : (now - previous) * speed;
        previous = now;
        owed = std::min<Uint64>(owed, kTickNs * kMaxTicksPerFrame * speed);
        for (; owed >= kTickNs; owed -= kTickNs) {
            const Uint64 start = SDL_GetTicksNS();
            advance();
            const double ms = static_cast<double>(SDL_GetTicksNS() - start) / 1e6;
            Timings::smooth(timings.stepMs, ms);
            stepTotalMs += ms;
            stepMaxMs = std::max(stepMaxMs, ms);
            timings.worstMs = std::max(timings.worstMs, ms);
            ++steps;
        }

        int width = 0, height = 0;
        SDL_GetRenderOutputSize(renderer, &width, &height);
        // Every frame, so that a move to another monitor or a change in Windows shows at once.
        if (const float scale = wantedScale(monitorScale(), active.uiScale, width); scale != scaledTo) {
            scaleUi(scale, classicFont, scalableFont);
            scaledTo = scale;
            if (options.mapOnly) kListWidth = kPanelWidth = kTimeBarHeight = 0;  // the map has it all
        }
        gMap = monitorScale();
        const int floors = simulation->map() ? simulation->map()->floors() : 1;
        viewFloor = std::clamp(viewFloor, 0, floors - 1);
        const auto fit = [&] {
            MapView fitted = MapView::fit(static_cast<float>(width), static_cast<float>(height),
                                          simulation->config().mapSizeMetres, camera);
            fitted.floor = viewFloor;
            fitted.floors = floors;
            return fitted;
        };
        MapView view = fit();

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        if (!options.mapOnly) {  // over the map's top left corner: the camera on you, and the level slider
            ImGui::SetNextWindowPos({kListWidth + ui(20), ui(20)});
            ImGui::Begin("##floor", nullptr,
                         ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove);
            if (ImGui::Button(followPlayer ? "Camera: on you (C)" : "Camera: follow you (C)")) followPlayer = !followPlayer;
            ImGui::SetItemTooltip("Keeps your player in the middle. The wheel still zooms; dragging the map lets go.");
            if (floors > 1) {
                ImGui::SetNextItemWidth(ui(160));
                ImGui::SliderInt("##level", &viewFloor, 0, floors - 1, "Floor %d");
                ImGui::SetItemTooltip("Which floor to look at. Page Up and Page Down.");
            }
            ImGui::End();
            view = fit();
        }

        if (!ImGui::GetIO().WantCaptureMouse) {
            if (wheel != 0 && view.contains(wheelX, wheelY)) {
                camera.zoomAt((wheelX - view.left) / view.size, (wheelY - view.top) / view.size,
                              SDL_powf(1.2f, wheel));
            }
            camera.x -= dragX / (view.size * camera.zoom);
            camera.y -= dragY / (view.size * camera.zoom);
            camera.clamp();
            if (dragX != 0 || dragY != 0) follow = followPlayer = false;
            view = fit();
        }
        if (follow && selected && *selected < simulation->entities().size()) {
            const float mapMm = static_cast<float>(simulation->config().mapSizeMetres) * 1000.0f;
            const sim::Vec3i p = simulation->positions()[*selected];
            // Close enough to have somewhere to go, when it is switched on; the wheel stays free.
            if (!followed && camera.zoom < 3) camera.zoom = 3;
            camera.x = static_cast<float>(p.x) / mapMm;
            camera.y = static_cast<float>(p.y) / mapMm;
            camera.clamp();
            if (floors > 1) viewFloor = std::clamp(sim::floorOf(p), 0, floors - 1);
            view = fit();
        }
        followed = follow && selected;
        // On you: close enough when switched on, and the wheel stays free.
        if (followPlayer && !simulation->avatars().empty()) {
            const float mapMetres = static_cast<float>(simulation->config().mapSizeMetres);
            const sim::Vec3i p = simulation->avatars().back().position;
            if (!followedPlayer) camera.zoom = std::max(camera.zoom, std::clamp(mapMetres / 30, 2.0f, 20.0f));
            camera.x = static_cast<float>(p.x) / (mapMetres * 1000);
            camera.y = static_cast<float>(p.y) / (mapMetres * 1000);
            camera.clamp();
            if (floors > 1) viewFloor = std::clamp(sim::floorOf(p), 0, floors - 1);
            view = fit();
        }
        followedPlayer = followPlayer;
        const auto toMm = [&](float pixels) { return static_cast<std::int64_t>(pixels / view.pixelsPerMillimetre); };
        const bool onMap = view.contains(clickX, clickY) && !ImGui::GetIO().WantCaptureMouse;
        // A new world has other buildings.
        if (siteWorld.map != simulation->config().map || siteWorld.seed != simulation->config().seed ||
            siteWorld.mapSizeMetres != simulation->config().mapSizeMetres) {
            siteWorld = simulation->config();
            if (frame > 0) selectedSite = -1;
        }
        const auto under = [&](float x, float y) {
            return viewer::pickables(*simulation, view.toMap(x, y),
                                     toMm(mapPx(static_cast<float>(active.dotRadiusPixels)) * growthOf(view.pixelsPerMillimetre) + mapPx(5)),
                                     view.floors > 1 ? view.floor : -1);
        };
        // A click follows what moves and inspects the rest; clicking the same spot again goes
        // down through what lies there. Bare ground closes what is inspected, and no more.
        if (clicked && onMap) {
            const bool sameSpot = SDL_fabsf(clickX - lastClickX) < 6 && SDL_fabsf(clickY - lastClickY) < 6;
            const auto pick = viewer::nextPick(under(clickX, clickY), lastPicked, sameSpot);
            lastPicked = pick;
            if (pick && pick->entity && followable(*simulation, static_cast<std::size_t>(pick->index))) {
                selected = static_cast<std::size_t>(pick->index);
            } else {
                object.reset();
                selectedSite = -1;
                if (pick && pick->entity) object = static_cast<std::size_t>(pick->index);
                else if (pick) selectedSite = pick->index;
            }
            lastClickX = clickX;
            lastClickY = clickY;
        }
        // Explosion: the radius grows 30 m per second of holding, from 2 m.
        if (rightDown && onMap) {
            chargeStart = now;
            chargeAt = view.toMap(clickX, clickY);
        }
        const std::int32_t charge = static_cast<std::int32_t>(std::min<Uint64>(
            2000 + (now - chargeStart) / 33'333, static_cast<Uint64>(simulation->config().mapSizeMetres) * 1500));
        if (rightUp && chargeStart != 0) {
            simulation->queue(sim::Command::explode(chargeAt.x, chargeAt.y, charge, sim::floorOf(chargeAt)));
            chargeStart = 0;
        }

        gIconShrink = std::pow(camera.zoom, -static_cast<float>(active.iconShrink) / 100);
        // What is under the mouse, on the map or (set by a list) in a list row.
        std::optional<std::size_t> hovered;
        int hoveredSite = -1;
        std::optional<sim::Vec3i> spot;
        if (options.hover && *options.hover < simulation->entities().size()) hovered = options.hover;
        std::optional<SDL_FPoint> pointer = options.pointer;
        if (!pointer && SDL_GetMouseFocus() == window && !ImGui::GetIO().WantCaptureMouse) {
            float x = 0, y = 0;
            SDL_GetMouseState(&x, &y);
            SDL_RenderCoordinatesFromWindow(renderer, x, y, &x, &y);
            pointer = SDL_FPoint{x, y};
        }
        if (pointer && view.contains(pointer->x, pointer->y)) {
            const float x = pointer->x, y = pointer->y;
            const auto found = under(x, y);
            std::string name;
            // From the top: you, whoever is there, a path leading past, what stands there.
            const auto avatars = simulation->avatars();
            const float reach = mapPx(static_cast<float>(active.dotRadiusPixels)) * growthOf(view.pixelsPerMillimetre) +
                                mapPx(6);
            for (std::size_t a = avatars.size(); a-- > 0 && name.empty();) {
                const SDL_FPoint at = view.toScreen(avatars[a].position);
                if (SDL_fabsf(at.x - x) + SDL_fabsf(at.y - y) > reach) continue;
                name = pickName(*simulation, {By::Avatar, static_cast<int>(a)});
            }
            if (!name.empty()) {
            } else if (!found.empty() && found.front().entity) {
                hovered = static_cast<std::size_t>(found.front().index);
            } else {
                // The nearest of the paths that are drawn.
                float nearest = FLT_MAX;
                std::optional<std::size_t> walker, echo;
                const auto segment = [&](const sim::Vec3i& from, const sim::Vec3i& to, float width) {
                    const SDL_FPoint a = view.toScreen(from), b = view.toScreen(to);
                    const float dx = b.x - a.x, dy = b.y - a.y, length = dx * dx + dy * dy;
                    if (!active.pathHover || length <= 0) return false;  // standing still draws nothing
                    const float t = std::clamp(((x - a.x) * dx + (y - a.y) * dy) / length, 0.0f, 1.0f);
                    const float away = SDL_sqrtf((a.x + t * dx - x) * (a.x + t * dx - x) +
                                                 (a.y + t * dy - y) * (a.y + t * dy - y));
                    if (away > width / 2 + mapPx(4) || away >= nearest) return false;
                    nearest = away;
                    return true;
                };
                const auto route = [&](std::size_t i, std::uint32_t from, std::uint32_t to, float width, bool whole) {
                    eachLeg(*simulation, i, from, to, whole, [&](const sim::Vec3i& a, const sim::Vec3i& b, bool) {
                        if (segment(a, b, width)) walker = i, echo.reset();
                    });
                };
                const float thin = mapPx(static_cast<float>(active.pathWidth));
                if (selected && *selected < simulation->entities().size()) {
                    route(*selected, 0, simulation->loopTicks(), mapPx(static_cast<float>(active.focusPathWidth)), active.wholePaths);
                }
                if (active.allPaths || active.creaturePaths || active.movingPaths) {
                    for (std::size_t i = 0; i < simulation->entities().size(); ++i) {
                        const sim::EntityKind kind = simulation->entities()[i].kind;
                        if (kind == sim::EntityKind::Npc            ? active.allPaths
                            : kind == sim::EntityKind::Creature     ? active.creaturePaths
                            : kind == sim::EntityKind::MovingObject ? active.movingPaths
                                                                    : false) {
                            route(i, 0, simulation->loopTicks(), thin, active.wholePaths);
                        }
                    }
                }
                const auto legs = [&](const std::vector<viewer::Comer>& list) {
                    for (const viewer::Comer& comer : list) {
                        const std::size_t i = comer.entity;
                        if (i >= simulation->entities().size()) continue;
                        if (comer.offPlan) {
                            sim::Vec3i from = simulation->positions()[i];
                            for (const sim::Vec3i& to : simulation->wayAhead(i)) {
                                if (segment(from, to, thin)) walker = i, echo.reset();
                                from = to;
                            }
                        } else {
                            route(i, std::max(comer.leave, simulation->tick()), comer.arrive, thin, true);  // still ahead of them
                        }
                    }
                };
                if (active.comingNext) legs(comers.next);
                if (active.comingLater) legs(comers.later);
                if (active.echoPaths) {
                    for (std::size_t e = 0; e < echoPaths.size(); ++e) {
                        for (std::size_t n = 1; n < echoPaths[e].size(); ++n) {
                            if (segment(echoPaths[e][n - 1], echoPaths[e][n],
                                        mapPx(static_cast<float>(active.echoPathWidth)))) {
                                echo = e, walker.reset();
                            }
                        }
                    }
                }
                if (walker) {
                    hovered = walker;
                } else if (echo) {
                    name = pickName(*simulation, {By::Avatar, static_cast<int>(*echo)});
                } else if (!found.empty()) {
                    hoveredSite = found.front().index;
                }
            }
            if (name.empty() && hovered) name = entityLabel(*simulation, *hovered);
            if (name.empty() && hoveredSite >= 0) name = siteLabel(*simulation, hoveredSite);
            if (!name.empty()) {
                if (options.pointer) ImGui::SetNextWindowPos({x + mapPx(16), y + mapPx(8)});
                ImGui::SetTooltip("%s", name.c_str());
            }
        }
        const auto [seek, restartClicked, markedEvent] =
            options.mapOnly ? Transport{}
                            : timeBar(*simulation, paused, draft.speed, kListWidth,
                                      static_cast<float>(width) - kListWidth - kPanelWidth,
                                      static_cast<float>(height) - kTimeBarHeight, options.hoverEvent);
        if (!options.mapOnly) {
            entityList(*simulation, list, picked, selected, object, selectedSite, hovered, static_cast<float>(height));
        }
        // A pick in the legend shows its group.
        const Filter before = picked;
        legend.toEnd = options.legendEnd;
        legend.hideEmpty = &draft.hideEmpty;
        if (!options.mapOnly &&
            legend.draw(*simulation, picked, 0, legendHeight(static_cast<float>(height)),
                        object || selectedSite >= 0 || pickedEvent >= 0 || showHappened)) {
            pickedEvent = -1;
            showHappened = false;
            object.reset();
            selectedSite = -1;
        }
        const bool regrouped = !(before == picked) && picked.active();
        if (regrouped) {
            object.reset();
            selectedSite = -1;
        }
        // The panel scrolls to the inspector when something new is looked at, and once more
        // when its height is known.
        if (regrouped || (object && object != shown) || (selectedSite >= 0 && selectedSite != shownSite)) {
            revealFrames = 3;
        }
        const bool reveal = !options.debugTab && revealFrames > 0;
        if (revealFrames > 0) --revealFrames;
        shown = object;
        shownSite = selectedSite;
        std::optional<sim::Command> command;
        // Who is on the way to the selected place. The plans are gone through once a world.
        comers = {};
        if (selectedSite >= 0 && selectedSite < viewer::siteCount(*simulation) && simulation->map() &&
            simulation->types()[viewer::siteType(*simulation, selectedSite)].role != sim::Role::None) {
            if (plans.empty() || !(plansOf == simulation->config())) {
                plans = viewer::planVisits(*simulation);
                plansOf = simulation->config();
            }
            comers = viewer::comersTo(*simulation, plans, selectedSite);
        }
        crowd.clear();
        crowdSites.clear();
        int listedEvent = -1;  // under the mouse in the list
        int hoverComing = 0;
        const Inspect look{*simulation, selected, object, selectedSite, hovered,   hoveredSite, spot,
                           litSite,   picked,       command,   crowd,       crowdSites,
                           simulation->types(), comers,       draft,      pickedEvent,
                           listedEvent, markedEvent, showHappened, affected, options.hoverStop,
                           options.hoverList, &hoverComing};
        const PanelResult panel =
            options.mapOnly ? PanelResult{}
                            : sidePanel(*simulation, draft, active, defaults, look, regulars, reveal, timings, recovered,
                                        camera.zoom, sessionNote, static_cast<float>(width) - kPanelWidth,
                                        static_cast<float>(height), icons);
        const bool wasFollowing = follow;
        if (!options.mapOnly) {
            followedPanel(*simulation, look, icons, history, follow, static_cast<float>(height));
        }
        if (follow && !wasFollowing) followPlayer = false;
        if (followPlayer) follow = false;
        if (selected && (history.empty() || history.front() != *selected)) {
            std::erase(history, *selected);
            history.insert(history.begin(), *selected);
            if (history.size() > 6) history.pop_back();
        }
        // The event under the mouse, else the picked one: where, and who. What the panel is
        // pointing at itself comes first.
        const int pointed = markedEvent >= 0 ? markedEvent : listedEvent >= 0 ? listedEvent : pickedEvent;
        if (pointed >= 0 && pointed < static_cast<int>(simulation->incidents().size()) && !spot && crowd.empty()) {
            const auto n = static_cast<std::size_t>(pointed);
            const sim::Incident& incident = simulation->incidents()[n];
            spot = incident.where;
            const auto people = incidentPeople(*simulation, n);
            crowd.assign(people.begin(), people.end());
            if (incident.place >= 0 && hoveredSite < 0) {
                hoveredSite = viewer::siteOfPlace(*simulation, incident.place);
            }
        }
        litSite = hoveredSite;

        SDL_SetRenderDrawColor(renderer, 18, 20, 24, 255);
        SDL_RenderClear(renderer);
        if (active.echoPaths) {
            const auto tracks = simulation->echoTracks();
            while (echoWalks.size() < tracks.size()) {
                echoWalks.push_back(sim::trackPath(simulation->config(), tracks[echoWalks.size()], simulation->loopTicks(), 5));
                shownAt.reset();
            }
            if (shownAt != std::pair{simulation->tick(), active.wholePaths}) {
                shownAt = std::pair{simulation->tick(), active.wholePaths};
                echoPaths.resize(echoWalks.size());
                for (std::size_t e = 0; e < echoWalks.size(); ++e) {
                    // A point every 5 ticks; as far as now, and on to where the Echo is.
                    Path walked = echoWalks[e];
                    if (!active.wholePaths) {
                        walked.resize(std::min<std::size_t>(walked.size(), simulation->tick() / 5 + 1));
                        walked.push_back(simulation->avatars()[e].position);
                    }
                    echoPaths[e] = corners(walked);
                }
            }
        }
        // Things that happen by themselves fade nothing: that starts with what a player does.
        const auto played = [&](const sim::Track& track) {
            return std::any_of(track.commands.begin(), track.commands.end(), [&](const sim::Command& c) {
                return c.touchesWorld() && c.tick <= simulation->tick();
            });
        };
        const bool anyAffected =
            (played(simulation->liveTrack()) ||
             std::any_of(simulation->echoTracks().begin(), simulation->echoTracks().end(), played)) &&
            std::any_of(affected.begin(), affected.end(),
                        [&](std::uint32_t t) { return t != 0 && t <= simulation->tick(); });
        const float growth = growthOf(view.pixelsPerMillimetre);
        const bool symbols = active.mapIcons && gFonts.symbols;
        drawMap(renderer, disc, view, *simulation, mapPx(static_cast<float>(active.dotRadiusPixels)) * growth, selected,
                hovered,
                {active.allPaths, active.echoPaths ? &echoPaths : nullptr, mapPx(static_cast<float>(active.pathWidth)),
                 mapPx(static_cast<float>(active.echoPathWidth)),
                 showHappened || (active.fadeOthers && anyAffected) ? &affected : nullptr,
                 showHappened ? Filter{} : picked, active.creaturePaths,
                 active.movingPaths, selectedSite, hoveredSite, spot, &crowd, &crowdSites,
                 mapPx(static_cast<float>(active.focusDotSize)) * growth, mapPx(static_cast<float>(active.focusPathWidth)),
                 &comers, active.comingNext || hoverComing == 1, active.comingLater || hoverComing == 2, showHappened,
                 symbols && camera.zoom > 1.01f && view.pixelsPerMillimetre * 1000 >= mapPx(kIconScale) ? &icons : nullptr,
                 symbols ? &icons : nullptr, growth, object, active.relatedBuildings, active.relatedLines,
                 active.wholePaths, active.highlightWhole});
        if (chargeStart != 0) {
            SDL_SetRenderDrawColor(renderer, 255, 90, 90, 255);
            drawCircle(renderer, view.toScreen(chargeAt), static_cast<float>(charge) * view.pixelsPerMillimetre);
        }
        if (benchmark) {  // so that it is not taken for the game
            const char* const label = "BENCHMARK RUNNING - not the game";
            ImDrawList* const over = ImGui::GetForegroundDrawList();
            const float size = ImGui::GetFontSize() * 2.2f;
            const ImVec2 extent = ImGui::GetFont()->CalcTextSizeA(size, 1e9f, 0, label);
            const ImVec2 at{(static_cast<float>(width) - extent.x) / 2, ui(16)};
            over->AddRectFilled({at.x - ui(14), at.y - ui(8)}, {at.x + extent.x + ui(14), at.y + extent.y + ui(8)},
                                IM_COL32(150, 40, 40, 235), ui(6));
            over->AddText(ImGui::GetFont(), size, at, IM_COL32_WHITE, label);
        }
        ImGui::Render();
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);

        ++frame;
        if (options.frames > 0 && frame >= options.frames) {
            running = false;
            if (!options.screenshot.empty()) {
                if (SDL_Surface* shot = SDL_RenderReadPixels(renderer, nullptr)) {
                    const std::u8string file = options.screenshot.u8string();
                    SDL_SaveBMP(shot, reinterpret_cast<const char*>(file.c_str()));
                    SDL_DestroySurface(shot);
                }
            }
        }
        SDL_RenderPresent(renderer);
        cpu.sample();
        if (options.paced) {
            if (frame > 10) frameTimes.push_back(static_cast<double>(SDL_GetTicksNS() - now) / 1e6);
            frameDue += 1'000'000'000 / 60;
            if (const Uint64 done = SDL_GetTicksNS(); done < frameDue) SDL_DelayPrecise(frameDue - done);
        }

        // Speeds do not rebuild the world, so they apply at once. The player's speed is
        // part of each Move command, so Echoes keep the speed they had.
        active.speed = draft.speed;
        active.swapMouse = draft.swapMouse;
        active.playerSpeed = draft.playerSpeed;
        active.echoPaths = draft.echoPaths;
        active.wholePaths = draft.wholePaths;
        active.iconShrink = draft.iconShrink;
        active.allPaths = draft.allPaths;
        active.creaturePaths = draft.creaturePaths;
        active.movingPaths = draft.movingPaths;
        active.fadeOthers = draft.fadeOthers;
        active.pathWidth = draft.pathWidth;
        active.echoPathWidth = draft.echoPathWidth;
        active.focusDotSize = draft.focusDotSize;
        active.focusPathWidth = draft.focusPathWidth;
        active.comingNext = draft.comingNext;
        active.comingLater = draft.comingLater;
        active.mapIcons = draft.mapIcons;
        active.relatedBuildings = draft.relatedBuildings;
        active.relatedLines = draft.relatedLines;
        active.pathHover = draft.pathHover;
        active.highlightWhole = draft.highlightWhole;
        if (active.hideEmpty != draft.hideEmpty) {
            active.hideEmpty = draft.hideEmpty;
            viewer::saveSettings(saved, active);
        }
        active.dotRadiusPixels = draft.dotRadiusPixels;
        // Not while its slider is held: that would move the slider from under the mouse.
        if (!ImGui::IsAnyItemActive()) active.uiScale = draft.uiScale;
        if (active.vsync != draft.vsync) {
            active.vsync = draft.vsync;
            SDL_SetRenderVSync(renderer, active.vsync ? 1 : 0);
        }
        if (active.openSections != draft.openSections) {
            active.openSections = draft.openSections;
            viewer::saveSettings(saved, active);
        }
        if (command) simulation->queue(*command);
        if (const auto wanted = panel.seek ? panel.seek : seek; wanted && *wanted != simulation->tick()) {
            // Not past a blast that is still waiting its turn.
            simulation->jumpTowards(std::min(*wanted, scenario.nextTick(*simulation) - 1));
            while (simulation->tick() < *wanted) advance();
            owed = 0;
            previous = SDL_GetTicksNS();  // seeking takes time that is not to be caught up
            sentMove = move;  // only a change of keys may overwrite the recording
            sentStep = step;
            timings.worstMs = 0;
        }

        // Settings changes are applied between frames, and saved before they are used,
        // so that a crash caused by them is followed by a reset to defaults.
        // Entity count and loop length change under a running world; seed and map restart it.
        bool restarted = false;
        if (panel.setDefault && viewer::saveSettings(ownDefaults, active)) defaults = active;
        if (panel.factory) {
            // Kept aside, not deleted: renaming it back restores them.
            std::error_code ignored;
            fs::rename(ownDefaults, options.settingsDir / "my-defaults.previous.json", ignored);
            defaults = factory;
        }
        const bool reset = panel.reset || panel.factory;
        if (panel.apply || reset) {
            viewer::Settings next = reset ? defaults : draft;
            next.sim = sim::clamped(next.sim);
            const viewer::Settings old = active;
            active = draft = next;
            viewer::saveSettings(saved, active);
            SDL_SetRenderVSync(renderer, active.vsync ? 1 : 0);
            if (next.sim.map != old.sim.map) paused = false;  // a newly picked map starts playing
            if (reset || next.sim.seed != old.sim.seed || next.sim.mapSizeMetres != old.sim.mapSizeMetres ||
                next.sim.map != old.sim.map || next.sim.routine != old.sim.routine ||
                next.sim.events != old.sim.events || next.sim.days != old.sim.days ||
                next.sim.searchesPerTick != old.sim.searchesPerTick) {
                if (!(next.sim == old.sim)) {
                    restart(active.sim);
                    restarted = true;
                }
            } else if (!(next.sim == old.sim)) {
                // Only what was edited changes (a scenario keeps its own loop length otherwise).
                sim::SimConfig config = simulation->config();
                if (next.sim.entityCount != old.sim.entityCount) config.entityCount = next.sim.entityCount;
                if (next.sim.loopSeconds != old.sim.loopSeconds) config.loopSeconds = next.sim.loopSeconds;
                auto changed = buildWorld(window, renderer, config, types);
                const std::uint32_t target = viewer::moveRecords(*simulation, *changed);
                simulation = std::move(changed);
                if (selected && *selected >= simulation->entities().size()) selected.reset();
                list.rows.clear();
                list.stale = true;
                forget();
                while (simulation->tick() < target) advance();
                timings.worstMs = 0;
                owed = 0;
                previous = SDL_GetTicksNS();
            }
        } else if (restartClicked) {
            restart(active.sim);
            restarted = true;
        } else if (panel.scenario) {
            sim::SimConfig config = active.sim;
            config.loopSeconds = viewer::kScenarioSeconds;
            config.days = 1;
            config.events = 0;  // a scenario shows its own events only
            restart(config);
        }
        if (panel.blasts > 0) {
            // Random places and moments are fine here: they reach the world as recorded commands.
            const auto edge = static_cast<Sint32>(simulation->config().mapSizeMetres * 1000);
            for (int i = 0; i < panel.blasts; ++i) {
                const bool large = panel.largeBlasts || (panel.blasts > 1 && i % 3 == 0);
                scenario.schedule(*simulation,
                                  {simulation->tick() + 1 + static_cast<std::uint32_t>(i) * 15,
                                   sim::Command::explode(SDL_rand(edge), SDL_rand(edge),
                                                         large ? viewer::largeBlast(simulation->config())
                                                               : viewer::smallBlast(simulation->config()),
                                                         view.floor)});
            }
        }
        if (panel.save && !saving.valid()) {
            saving = std::async(std::launch::async,
                                [file = sessionFile, data = viewer::capture(*simulation, affected)] {
                                    return viewer::writeSession(file, data);
                                });
            sessionNote = "Saving...";
        }
        if (saving.valid() && (panel.load || saving.wait_for(std::chrono::seconds(0)) == std::future_status::ready)) {
            const auto size = saving.get();
            sessionNote = size ? "Saved " + std::to_string(*size / 1024) + " kB." : "Could not save.";
        }
        if (panel.load) {
            std::string error;
            if (auto session = viewer::loadSession(sessionFile, error, types)) {
                active.sim = draft.sim = session->config;
                restart(active.sim);
                simulation->load(std::move(session->echoes), std::move(session->live), session->loopsCompleted);
                forget();
                if (simulation->adoptSnapshots(std::move(session->snapshots))) {
                    simulation->jumpTowards(session->tick);
                }
                while (simulation->tick() < session->tick) advance();
                if (session->affected.size() == affected.size()) affected = std::move(session->affected);
                sessionNote = simulation->stateChecksum() == session->checksum
                                  ? "Loaded. The replay matches the save."
                                  : "Loaded, but the replay differs from the save.";
                seenLoop = session->loopsCompleted;
                sentMove = std::pair{0, 0};
                paused = true;
                owed = 0;
                previous = SDL_GetTicksNS();
            } else {
                sessionNote = "Could not load: " + error + ".";
            }
        }
        if (restarted || panel.scenario) {
            sessionNote.clear();
            sentMove = std::pair{0, 0};
            seenLoop = 0;
            timings.worstMs = 0;
            if (panel.scenario) {
                viewer::Scenario next = viewer::buildScenario(*panel.scenario, *simulation);
                selected = next.focus;
                object.reset();
                const auto echoes = static_cast<std::uint32_t>(next.echoes.size());
                simulation->load(std::move(next.echoes), {}, echoes);
                forget();
                scenario.start(*simulation, std::move(next.commands));
                seenLoop = echoes;
                draft.echoPaths = active.echoPaths = true;  // so that the ready-made Echoes show
                paused = false;
            }
            previous = SDL_GetTicksNS();  // building routes is not simulation time
            owed = 0;
        }
    }

    viewer::saveSettings(saved, active);
    if (options.frames > 0 && frame > 1) {
        std::sort(frameTimes.begin(), frameTimes.end());
        const auto percentile = [&](std::size_t percent) {
            return frameTimes.empty() ? 0.0 : frameTimes[(frameTimes.size() - 1) * percent / 100];
        };
        std::printf("cpu avg %.1f max %.1f  cores %u  memory %.1f MB\n", cpu.average(), cpu.maximum(),
                    viewer::processors(), viewer::peakMemoryMb());
        std::printf("entities %u  frames %ld  avg frame %.2f ms  p99 frame %.2f ms  worst frame %.2f ms  ticks %ld  avg tick %.3f ms  max tick %.3f ms  monitor scale %.2f  ui scale %.2f\n",
                    active.sim.entityCount, frame, frameTotalMs / static_cast<double>(frame - 1), percentile(99), percentile(100), steps,
                    steps ? stepTotalMs / static_cast<double>(steps) : 0.0, stepMaxMs, gMap, gUi);
    }

    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyTexture(disc);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    marker.markCleanExit();
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        return run(parseOptions(argc, argv));
    } catch (const std::exception& error) {
        // Typically out of memory. The marker stays, so the next start uses defaults.
        std::fprintf(stderr, "Fatal: %s\n", error.what());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Chronography Prototype", error.what(), nullptr);
        return 1;
    }
}
