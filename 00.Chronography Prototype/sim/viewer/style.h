#pragma once

// Scale, sizes, the camera and view of the map, the colours and words for what is in the world,
// and small helpers the rest of the viewer shares.
// Part of the viewer, which is built as one file: main.cpp includes the last of these parts,
// and each part the one before it.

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

// Where things were a tick ago: with fewer ticks than frames (slow motion), they are drawn
// part of the way from there to where they are.
struct Glide {
    std::vector<sim::Vec3i> entities, avatars;
    float part = 1;  // of the tick that has gone by

    void clear() { entities.clear(), avatars.clear(); }
    void keep(const sim::Simulation& sim) {
        entities.assign(sim.positions().begin(), sim.positions().end());
        avatars.clear();
        for (const sim::Avatar& avatar : sim.avatars()) avatars.push_back(avatar.position);
    }
    // A jump (a new floor, a loop come round) is not glided over.
    sim::Vec3i between(const std::vector<sim::Vec3i>& was, std::size_t i, const sim::Vec3i& now) const {
        if (i >= was.size() || was[i].z != now.z || std::abs(now.x - was[i].x) > 3000 ||
            std::abs(now.y - was[i].y) > 3000) {
            return now;
        }
        const auto at = [this](int a, int b) { return a + static_cast<int>(static_cast<float>(b - a) * part); };
        return {at(was[i].x, now.x), at(was[i].y, now.y), now.z};
    }
};

// The square area of the window that shows the map, between the two side panels.
struct MapView {
    float left = 0, top = 0, size = 1;
    float pixelsPerMillimetre = 1;
    float originX = 0, originY = 0;  // the map position at the top left corner, mm
    int floor = 0;    // the one looked at
    int floors = 1;   // how many the map has; with one, everything is shown
    const Glide* glide = nullptr;

    // Where to draw someone.
    sim::Vec3i entity(const sim::Simulation& sim, std::size_t i) const {
        const sim::Vec3i now = sim.positions()[i];
        return glide ? glide->between(glide->entities, i, now) : now;
    }
    sim::Vec3i avatar(const sim::Simulation& sim, std::size_t i) const {
        const sim::Vec3i now = sim.avatars()[i].position;
        return glide ? glide->between(glide->avatars, i, now) : now;
    }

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
        {"possessed", {255, 80, 230, 255}, viewer::doubleRing()},
        {"confused", {255, 160, 220, 255}, viewer::dashedRing()},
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
    std::string label = name.rfind(type + " ", 0) == 0 ? name : name + " (" + type + ")";
    const std::int32_t height = sim.positions()[i].z + sim.liftOf(i);
    if (height != 0) {
        char text[24];
        std::snprintf(text, sizeof text, ", %.1f m %s", std::abs(height) / 1000.0, height > 0 ? "up" : "down");
        label += text;
    }
    return label;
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

}  // namespace
