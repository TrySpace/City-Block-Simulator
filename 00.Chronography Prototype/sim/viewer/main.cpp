// Debug viewer: a top-down map of the simulation with an entity list, details of the
// selected entity and a settings panel. It reads the simulation, tells it to step or
// rewind, and passes the user's actions to it as commands.
//
// WASD moves the player, with Shift at double speed. Hovering an entity shows its path. Left click holds or releases an entity. Hold the right button
// for an explosion: the longer, the larger. Space pauses. The mouse wheel zooms the map,
// dragging with the middle button moves it. The bar under the map seeks within the loop.
//
// Command line (all optional, used for checking without clicking):
//   --settings-dir <dir>   keep settings and crash marker there instead of the user folder
//   --frames <n>           quit after n frames and print frame timings
//   --screenshot <file>    with --frames: save the last frame as a BMP
//   --select <index>       start with this entity selected
//   --demo 1               feed a fixed script of player commands
//   --hover <index>        show this entity as if the mouse were over it
//   --zoom <factor>        start zoomed in on the middle of the map

#include <algorithm>
#include <cstdio>
#include <future>
#include <cstdlib>
#include <exception>
#include <filesystem>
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

#include "pick.h"
#include "reshape.h"
#include "scenarios.h"
#include "session.h"
#include "settings.h"
#include "sim/simulation.h"
#include "symbols.h"

namespace fs = std::filesystem;

namespace {

constexpr float kListWidth = 340.0f;
constexpr float kPanelWidth = 340.0f;
constexpr float kTimeBarHeight = 108.0f;
constexpr int kMaxTicksPerFrame = 5;  // beyond this the sim slows down instead of freezing

struct Options {
    fs::path settingsDir;
    fs::path screenshot;
    long frames = 0;
    std::optional<std::size_t> select;
    bool demo = false;
    std::optional<std::size_t> hover;
    float zoom = 1;
};

// SDL hands out UTF-8 paths; std::filesystem needs to be told so.
fs::path fromUtf8(const char* text) { return fs::path(reinterpret_cast<const char8_t*>(text)); }

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string_view key = argv[i];
        if (key == "--settings-dir") options.settingsDir = fromUtf8(argv[i + 1]);
        else if (key == "--screenshot") options.screenshot = fromUtf8(argv[i + 1]);
        else if (key == "--frames") options.frames = std::strtol(argv[i + 1], nullptr, 10);
        else if (key == "--select") options.select = std::strtoull(argv[i + 1], nullptr, 10);
        else if (key == "--demo") options.demo = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--hover") options.hover = std::strtoull(argv[i + 1], nullptr, 10);
        else if (key == "--zoom") options.zoom = std::strtof(argv[i + 1], nullptr);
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
                static_cast<std::int32_t>(originY + (y - top) / pixelsPerMillimetre), 0};
    }
    bool contains(float x, float y) const {
        return x >= left && x <= left + size && y >= top && y <= top + size;
    }
};

// Dot colour says what an entity is. What is happening to it is shown by the line pattern
// around it, so the two never hide each other.
SDL_Color colourOf(sim::EntityKind kind) {
    switch (kind) {
        case sim::EntityKind::Npc: return {120, 200, 255, 255};
        case sim::EntityKind::Creature: return {110, 220, 120, 255};
        case sim::EntityKind::StaticObject: return {150, 150, 160, 255};
        case sim::EntityKind::RollingObject: return {200, 140, 100, 255};
    }
    return {255, 255, 255, 255};
}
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
const SDL_Color kHospitalColour{255, 90, 90, 255};
const SDL_Color kClinicColour{255, 170, 170, 255};

void drawPattern(SDL_Renderer* renderer, const viewer::Pattern& pattern, SDL_FPoint c, float radius, SDL_Color colour) {
    SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, colour.a);
    for (const viewer::Segment& s : pattern) {
        SDL_RenderLine(renderer, c.x + s.x1 * radius, c.y + s.y1 * radius, c.x + s.x2 * radius, c.y + s.y2 * radius);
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
    SDL_RenderLines(renderer, points, kSides + 1);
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

private:
    std::vector<SDL_Vertex> vertices_;
    std::vector<int> indices_;
};

// An entity's planned route and, if it is on its way somewhere else, the line there.
void drawPath(SDL_Renderer* renderer, const MapView& view, const sim::Simulation& sim, std::size_t index,
              SDL_Color planned, float width) {
    const auto route = sim.routeOf(index);
    ThickLines lines;
    for (std::size_t i = 1; i < route.size(); ++i) {
        lines.add(view.toScreen(route[i - 1].position), view.toScreen(route[i].position), width, planned);
    }
    const sim::EntityState state = sim.entities()[index].state;
    if (state == sim::EntityState::Returning || state == sim::EntityState::SeekingCare ||
        state == sim::EntityState::GoingHome) {
        lines.add(view.toScreen(sim.positions()[index]), view.toScreen(sim.motionOf(index).to.position), width,
                  styleOf(state).colour);
    }
    lines.draw(renderer);
}

// Every blast of the current loop so far, whoever caused it: a bright flash that settles
// into a faint circle. Read from the input logs, so it is right after any seek.
void drawBlasts(SDL_Renderer* renderer, const MapView& view, const sim::Simulation& sim) {
    constexpr std::uint32_t kFlashTicks = sim::kTicksPerSecond;
    constexpr int kSides = 64;
    const auto draw = [&](const sim::Track& track) {
        for (const sim::Command& command : track.commands) {
            if (command.type != sim::CommandType::Explode || command.tick > sim.tick()) continue;
            const std::uint32_t age = std::min(sim.tick() - command.tick, kFlashTicks);
            const float fresh = 1.0f - static_cast<float>(age) / kFlashTicks;  // 1 at the blast, 0 once faded
            const SDL_FPoint c = view.toScreen({command.a, command.b, 0});
            const float radius = static_cast<float>(command.c) * view.pixelsPerMillimetre;
            const SDL_FColor fill{1.0f, 0.35f, 0.25f, 0.10f + 0.50f * fresh};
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
            SDL_SetRenderDrawColor(renderer, 255, 90, 70, static_cast<Uint8>(90 + 165 * fresh));
            SDL_RenderLines(renderer, rim, kSides + 1);
        }
    };
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (const sim::Track& track : sim.echoTracks()) draw(track);
    draw(sim.liveTrack());
}

using Path = std::vector<sim::Vec3i>;

// Which extra paths the map shows.
struct Paths {
    bool allNpcs = false;
    const std::vector<Path>* echoes = nullptr;  // null when switched off
    float width = 3;
    // The tick each entity was first affected by a player (0 = not), when the others are
    // to be faded; null otherwise.
    const std::vector<std::uint32_t>* affected = nullptr;
};

void drawMap(SDL_Renderer* renderer, SDL_Texture* disc, const MapView& view, const sim::Simulation& sim,
             int radius, std::optional<std::size_t> selected, std::optional<std::size_t> hovered,
             const Paths& paths) {
    const SDL_FRect ground{view.left, view.top, view.size, view.size};
    SDL_SetRenderDrawColor(renderer, 34, 38, 46, 255);
    SDL_RenderFillRect(renderer, &ground);
    // Zoomed in, much of the map lies outside the square.
    const SDL_Rect clip{static_cast<int>(view.left), static_cast<int>(view.top), static_cast<int>(view.size),
                        static_cast<int>(view.size)};
    SDL_SetRenderClipRect(renderer, &clip);

    const float r = static_cast<float>(radius);
    const auto dot = [&](const sim::Vec3i& position, float size, SDL_Color colour) {
        const SDL_FPoint centre = view.toScreen(position);
        const SDL_FRect target{centre.x - size, centre.y - size, 2 * size, 2 * size};
        SDL_SetTextureColorMod(disc, colour.r, colour.g, colour.b);
        SDL_SetTextureAlphaMod(disc, colour.a);
        SDL_RenderTexture(renderer, disc, nullptr, &target);
    };
    drawBlasts(renderer, view, sim);
    // Noted ticks later than now (after a seek back) do not count yet.
    const auto faded = [&](std::size_t i) {
        return paths.affected && ((*paths.affected)[i] == 0 || (*paths.affected)[i] > sim.tick());
    };
    // Paths lie under everything else.
    static ThickLines lines;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    if (paths.allNpcs) {
        // Fainter the more there are, so that they do not fill the map.
        const int alpha = sim.entities().size() > 5000 ? 18 : sim.entities().size() > 200 ? 45 : 110;
        for (std::size_t i = 0; i < sim.entities().size(); ++i) {
            if (sim.entities()[i].kind != sim::EntityKind::Npc) continue;
            // With something to highlight, the affected routes are strong and the rest barely show.
            const int shade = !paths.affected ? alpha : faded(i) ? alpha / 3 : std::min(255, alpha * 4);
            const SDL_Color colour{120, 200, 255, static_cast<Uint8>(shade)};
            const auto route = sim.routeOf(i);
            for (std::size_t w = 1; w < route.size(); ++w) {
                lines.add(view.toScreen(route[w - 1].position), view.toScreen(route[w].position), paths.width, colour);
            }
        }
    }
    if (paths.echoes) {
        for (const Path& path : *paths.echoes) {
            for (std::size_t p = 1; p < path.size(); ++p) {
                lines.add(view.toScreen(path[p - 1]), view.toScreen(path[p]), paths.width, {190, 140, 255, 255});
            }
        }
    }
    lines.draw(renderer);
    // Hospital (large) and clinics (small): a square with a cross.
    for (const sim::Place& place : sim.places()) {
        const bool hospital = place.kind == sim::PlaceKind::Hospital;
        const float size = hospital ? 11.0f : 7.0f;
        const SDL_Color colour = hospital ? kHospitalColour : kClinicColour;
        drawPattern(renderer, viewer::square(), view.toScreen(place.position), size, colour);
        drawPattern(renderer, viewer::plusMark(), view.toScreen(place.position), size, colour);
    }
    static const viewer::Pattern plus = viewer::plusMark(), cross = viewer::crossMark();
    const float ring = std::max(r + 3.0f, 5.0f);
    for (std::size_t i = 0; i < sim.entities().size(); ++i) {
        const sim::Entity& entity = sim.entities()[i];
        const sim::Vec3i& position = sim.positions()[i];
        const bool dead = entity.condition == sim::Condition::Dead;
        SDL_Color colour = dead ? kDeadColour : colourOf(entity.kind);
        if (faded(i)) colour.a = 45;
        dot(position, r, colour);
        if (dead) {
            drawPattern(renderer, cross, view.toScreen(position), ring, kDeadMark);
            continue;  // a dead body needs no further status
        }
        if (entity.condition == sim::Condition::Injured) {
            drawPattern(renderer, plus, view.toScreen(position), ring, kInjuredMark);
        }
        if (entity.state != sim::EntityState::Neutral) {
            const StatusStyle& style = styleOf(entity.state);
            drawPattern(renderer, style.pattern, view.toScreen(position), ring, style.colour);
        }
    }

    if (hovered && hovered != selected) {
        drawPath(renderer, view, sim, *hovered, {255, 255, 255, 255}, paths.width + 1);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        drawCircle(renderer, view.toScreen(sim.positions()[*hovered]), r + 10);
    }
    if (selected) {
        drawPath(renderer, view, sim, *selected, {230, 205, 60, 255}, paths.width + 1);
        SDL_SetRenderDrawColor(renderer, 255, 230, 90, 255);
        drawCircle(renderer, view.toScreen(sim.positions()[*selected]), r + 10);
    }

    // Echoes, then the live player on top.
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const auto avatars = sim.avatars();
    for (std::size_t i = 0; i < avatars.size(); ++i) {
        const bool live = i + 1 == avatars.size();
        drawDiamond(renderer, view.toScreen(avatars[i].position), r + (live ? 6.0f : 4.0f),
                    live ? SDL_FColor{1.0f, 0.3f, 0.9f, 1.0f} : SDL_FColor{0.75f, 0.55f, 1.0f, 0.65f});
    }
    SDL_SetRenderClipRect(renderer, nullptr);
}

// Pins an ImGui window to a fixed rectangle.
void beginPanel(const char* title, float x, float width, float height) {
    ImGui::SetNextWindowPos({x, 0});
    ImGui::SetNextWindowSize({width, height});
    ImGui::Begin(title, nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
}

constexpr float kLegendHeight = 390.0f;

// Every colour, shape and line pattern used on the map.
void legend(float top, float height) {
    ImGui::SetNextWindowPos({0, top});
    ImGui::SetNextWindowSize({kListWidth, height});
    ImGui::Begin("Legend", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const auto colour = [](SDL_Color c) { return IM_COL32(c.r, c.g, c.b, c.a); };
    // One row: reserves the space for the symbol and returns its centre.
    const auto row = [&](const char* text) {
        const ImVec2 at = ImGui::GetCursorScreenPos();
        ImGui::Dummy({22, ImGui::GetTextLineHeight()});
        ImGui::SameLine();
        ImGui::TextUnformatted(text);
        return ImVec2{at.x + 11, at.y + ImGui::GetTextLineHeight() / 2};
    };
    const auto lines = [&](const viewer::Pattern& pattern, ImVec2 c, float radius, SDL_Color tint) {
        for (const viewer::Segment& s : pattern) {
            draw->AddLine({c.x + s.x1 * radius, c.y + s.y1 * radius}, {c.x + s.x2 * radius, c.y + s.y2 * radius},
                          colour(tint));
        }
    };
    const auto dot = [&](const char* text, SDL_Color tint) {
        const ImVec2 c = row(text);
        draw->AddCircleFilled(c, 4, colour(tint));
    };
    const auto diamondShape = [&](const char* text, ImU32 tint) {
        const ImVec2 c = row(text);
        draw->AddQuadFilled({c.x, c.y - 6}, {c.x + 6, c.y}, {c.x, c.y + 6}, {c.x - 6, c.y}, tint);
    };

    ImGui::SeparatorText("What it is");
    dot("NPC", colourOf(sim::EntityKind::Npc));
    dot("Creature", colourOf(sim::EntityKind::Creature));
    dot("Object", colourOf(sim::EntityKind::StaticObject));
    dot("Rolling tube", colourOf(sim::EntityKind::RollingObject));
    diamondShape("You", IM_COL32(255, 77, 230, 255));
    diamondShape("Echoes", IM_COL32(190, 140, 255, 170));
    {
        const ImVec2 c = row("Hospital / clinic");
        lines(viewer::square(), c, 6, kHospitalColour);
        lines(viewer::plusMark(), c, 6, kHospitalColour);
    }
    ImGui::SeparatorText("Status");
    for (std::size_t i = 1; i < statusStyles().size(); ++i) {
        const StatusStyle& style = statusStyles()[i];
        lines(style.pattern, row(style.name), 6, style.colour);
    }
    {
        const ImVec2 c = row("injured");
        draw->AddCircleFilled(c, 4, colour(colourOf(sim::EntityKind::Npc)));
        lines(viewer::plusMark(), c, 7, kInjuredMark);
    }
    {
        const ImVec2 c = row("dead");
        draw->AddCircleFilled(c, 4, colour(kDeadColour));
        lines(viewer::crossMark(), c, 7, kDeadMark);
    }
    ImGui::End();
}

// Which entities the list shows: everything, or the NPCs with one status.
// Filters 1..10 are the EntityStates, then injured and dead.
constexpr int kFilterAll = 0;
constexpr int kStateCount = 10;
constexpr int kFilterInjured = kStateCount + 1;
constexpr int kFilterDead = kStateCount + 2;
constexpr int kFilterCount = kStateCount + 3;

bool passes(const sim::Entity& e, int filter) {
    if (filter == kFilterAll) return true;
    if (e.kind != sim::EntityKind::Npc) return false;
    if (filter == kFilterDead) return e.condition == sim::Condition::Dead;
    if (e.condition == sim::Condition::Dead) return false;  // the dead only appear under "dead"
    if (filter == kFilterInjured) return e.condition == sim::Condition::Injured;
    return static_cast<int>(e.state) == filter - 1;
}

const char* filterName(int filter) {
    if (filter == kFilterAll) return "all";
    if (filter == kFilterInjured) return "injured";
    if (filter == kFilterDead) return "dead";
    return statusStyles()[static_cast<std::size_t>(filter - 1)].name;
}

enum ListColumn { kColumnName, kColumnX, kColumnY, kColumnStatus };

// What the list remembers between frames. The order is rebuilt a few times a second, not
// every frame, so that rows can be clicked while entities move.
struct ListView {
    int filter = kFilterAll;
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
                const std::string name = sim::entityName(e.id, e.kind);
                key.text = name.substr(0, name.rfind(' '));
                key.number = e.id;
                break;
            }
            case kColumnX: key.number = sim.positions()[i].x; break;
            case kColumnY: key.number = sim.positions()[i].y; break;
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

void entityList(const sim::Simulation& sim, ListView& view, std::optional<std::size_t>& selected,
                std::optional<std::size_t>& hovered, float height) {
    beginPanel("Entities", 0, kListWidth, height - kLegendHeight);

    // A tab for every status that at least one NPC has right now.
    int counts[kFilterCount] = {};
    for (const sim::Entity& e : sim.entities()) {
        ++counts[kFilterAll];
        if (e.kind != sim::EntityKind::Npc) continue;
        if (e.condition == sim::Condition::Dead) {
            ++counts[kFilterDead];
            continue;
        }
        if (e.condition == sim::Condition::Injured) ++counts[kFilterInjured];
        ++counts[1 + static_cast<int>(e.state)];
    }
    int filter = kFilterAll;
    if (ImGui::BeginTabBar("status", ImGuiTabBarFlags_TabListPopupButton | ImGuiTabBarFlags_FittingPolicyScroll)) {
        for (int f = 0; f < kFilterCount; ++f) {
            if (counts[f] == 0) continue;
            char label[64];
            std::snprintf(label, sizeof label, "%s %d###tab%d", filterName(f), counts[f], f);
            if (ImGui::BeginTabItem(label)) {
                filter = f;
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }

    constexpr ImGuiTableFlags kFlags = ImGuiTableFlags_Sortable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg |
                                       ImGuiTableFlags_BordersInnerV;
    if (ImGui::BeginTable("entities", 4, kFlags)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort, 100);
        ImGui::TableSetupColumn("X", ImGuiTableColumnFlags_WidthFixed, 42);
        ImGui::TableSetupColumn("Y", ImGuiTableColumnFlags_WidthFixed, 42);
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
        if (view.stale || filter != view.filter || view.rows.size() != static_cast<std::size_t>(counts[filter]) ||
            now - view.builtAt > 250) {
            view.filter = filter;
            view.rows.clear();
            for (std::uint32_t i = 0; i < sim.entities().size(); ++i) {
                if (passes(sim.entities()[i], filter)) view.rows.push_back(i);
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
                const sim::Entity& entity = sim.entities()[i];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::PushID(static_cast<int>(i));
                if (ImGui::Selectable(sim::entityName(entity.id, entity.kind).c_str(), selected == i,
                                      ImGuiSelectableFlags_SpanAllColumns)) {
                    selected = i;
                }
                if (ImGui::IsItemHovered()) hovered = i;
                ImGui::PopID();
                ImGui::TableNextColumn();
                ImGui::Text("%.1f", p.x / 1000.0);
                ImGui::TableNextColumn();
                ImGui::Text("%.1f", p.y / 1000.0);
                ImGui::TableNextColumn();
                const char* doing = entity.state == sim::EntityState::Neutral ? "" : styleOf(entity.state).name;
                if (entity.condition == sim::Condition::Dead) ImGui::TextUnformatted("dead");
                else if (entity.condition == sim::Condition::Injured) ImGui::Text("hurt %s", doing);
                else ImGui::TextUnformatted(doing);
            }
        }
        ImGui::EndTable();
    }
    ImGui::End();
}

const char* nameOf(sim::Condition condition) {
    static constexpr const char* kNames[] = {"healthy", "injured", "dead"};
    return kNames[static_cast<int>(condition)];
}

struct Timings {
    double worstMs = 0;  // slowest tick since the last restart or rewind
    double stepMs = 0;   // cost of one simulation tick, smoothed
    double frameMs = 0;  // whole frame, smoothed
    static void smooth(double& value, double sample) { value = value == 0 ? sample : value * 0.95 + sample * 0.05; }
};

// What the side panel asks the main loop to do.
struct PanelResult {
    bool apply = false;  // settings in `draft` should be used
    bool reset = false;  // go back to defaults
    std::optional<int> scenario;
    int blasts = 0;           // random explosions asked for
    bool largeBlasts = false;
    bool save = false, load = false;
    std::optional<sim::Command> command;
};

PanelResult sidePanel(const sim::Simulation& sim, viewer::Settings& draft, const viewer::Settings& active,
                      const std::optional<std::size_t>& selected, const Timings& timings,
                      bool recovered, float zoom, const std::string& sessionNote, float x, float height) {
    PanelResult result;
    beginPanel("Debug", x, kPanelWidth, height);
    ImGui::TextColored({0.4f, 1, 0.5f, 1}, "Version %s  -  %s build", CHRONO_VERSION, CHRONO_BUILD);
    if (recovered) ImGui::TextColored({1, 0.6f, 0.3f, 1}, "Last run ended unexpectedly: defaults loaded.");

    ImGui::Text("Time  %5.1f / %u s", static_cast<double>(sim.tick()) / sim::kTicksPerSecond, sim.config().loopSeconds);
    ImGui::Text("Tick  %u / %u", sim.tick(), sim.loopTicks());
    ImGui::Text("Loops completed  %u", sim.loopsCompleted());
    ImGui::Text("Echoes %zu   Live inputs %zu", sim.echoTracks().size(), sim.liveTrack().commands.size());
    ImGui::Text("Snapshots %zu (%.1f kB)", sim.snapshotCount(), static_cast<double>(sim.snapshotBytes()) / 1e3);
    if (const auto last = sim.lastLoopChecksum()) {
        ImGui::Text("Loop checksum  %016llx", static_cast<unsigned long long>(*last));
        if (sim.mismatches() == 0) ImGui::TextColored({0.4f, 1, 0.5f, 1}, "Replays match");
        else ImGui::TextColored({1, 0.3f, 0.3f, 1}, "%u replay mismatches", sim.mismatches());
    } else {
        ImGui::TextDisabled("Loop checksum: after the first loop");
    }
    ImGui::Text("Tick %.3f ms (worst %.2f)", timings.stepMs, timings.worstMs);
    ImGui::Text("Frame %.2f ms", timings.frameMs);
    ImGui::TextDisabled("WASD move, Shift: double speed.");
    ImGui::TextDisabled("Click: hold / release.");
    ImGui::TextDisabled("Hold right button: explosion.");
    ImGui::TextDisabled("Wheel: zoom (%.1fx). Middle drag: move.", zoom);

    ImGui::SeparatorText("View (applies at once)");
    ImGui::PushItemWidth(150);
    float playerSpeed = static_cast<float>(draft.playerSpeed) / 10;
    if (ImGui::SliderFloat("Player m/s", &playerSpeed, 1, 15, "%.1f")) {
        draft.playerSpeed = static_cast<int>(playerSpeed * 10 + 0.5f);
    }
    ImGui::SliderInt("Dot size", &draft.dotRadiusPixels, 1, 12);
    ImGui::SliderInt("Path width", &draft.pathWidth, 1, 8);
    ImGui::PopItemWidth();
    ImGui::Checkbox("Echo paths", &draft.echoPaths);
    ImGui::SameLine();
    ImGui::Checkbox("All NPC paths", &draft.allPaths);
    ImGui::Checkbox("Highlight affected (fade others)", &draft.fadeOthers);
    ImGui::Checkbox("VSync", &draft.vsync);
    if (draft.echoPaths && sim.echoTracks().empty()) ImGui::TextDisabled("No Echoes yet: finish a loop.");

    ImGui::SeparatorText("World (Apply or Enter)");
    // Enter in a field does the same as the Apply button.
    bool entered = false;
    const auto noteEnter = [&] {
        entered |= ImGui::IsItemDeactivated() && (ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                                                  ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false));
    };
    ImGui::PushItemWidth(150);
    ImGui::TextDisabled("Keeps running:");
    ImGui::InputScalar("Entities", ImGuiDataType_U32, &draft.sim.entityCount);
    noteEnter();
    ImGui::InputScalar("Loop (s)", ImGuiDataType_U32, &draft.sim.loopSeconds);
    noteEnter();
    ImGui::TextDisabled("Restarts the world:");
    ImGui::InputScalar("Seed", ImGuiDataType_U64, &draft.sim.seed);
    noteEnter();
    ImGui::InputScalar("Map (m)", ImGuiDataType_S32, &draft.sim.mapSizeMetres);
    noteEnter();
    ImGui::PopItemWidth();
    ImGui::BeginDisabled(draft.sim == active.sim);
    result.apply = ImGui::Button("Apply");
    ImGui::EndDisabled();
    result.apply |= entered && !(draft.sim == active.sim);
    ImGui::SameLine();
    result.reset = ImGui::Button("Reset to defaults");

    ImGui::SeparatorText("Test scenarios (restart the world)");
    for (int i = 0; i < viewer::kScenarioCount; ++i) {
        if (i % 2 != 0) ImGui::SameLine();
        if (ImGui::Button(viewer::kScenarioNames[i], {158, 0})) result.scenario = i;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", viewer::kScenarioHelp[i]);
    }

    ImGui::SeparatorText("Random blasts");
    if (ImGui::Button("One small")) result.blasts = 1;
    ImGui::SameLine();
    if (ImGui::Button("One large")) result.blasts = 1, result.largeBlasts = true;
    ImGui::SameLine();
    if (ImGui::Button("Eight in a row")) result.blasts = 8;

    ImGui::SeparatorText("Session");
    result.save = ImGui::Button("Save session");
    ImGui::SameLine();
    result.load = ImGui::Button("Load session");
    if (!sessionNote.empty()) ImGui::TextWrapped("%s", sessionNote.c_str());

    ImGui::SeparatorText("Selected");
    if (!selected) {
        ImGui::TextDisabled("Click a dot or a list row.");
    } else {
        const sim::Entity& entity = sim.entities()[*selected];
        const sim::Vec3i p = sim.positions()[*selected];
        const auto route = sim.routeOf(*selected);
        ImGui::Text("%s", sim::entityName(entity.id, entity.kind).c_str());
        ImGui::Text("Id %u   %s", entity.id, nameOf(entity.condition));
        ImGui::Text("Doing: %s", styleOf(entity.state).name);
        for (const std::uint32_t other : sim.friendsOf(*selected)) {
            if (other != sim::kNoFriend) {
                ImGui::Text("Friend: %s", sim::entityName(other, sim::EntityKind::Npc).c_str());
            }
        }
        const bool held = entity.state == sim::EntityState::Held;
        if (ImGui::Button(held ? "Release" : "Hold")) {
            result.command = held ? sim::Command::release(entity.id) : sim::Command::hold(entity.id);
        }
        ImGui::Text("Position (mm)  %d, %d, %d", p.x, p.y, p.z);
        ImGui::Text("Waypoints  %u", entity.waypointCount);
        ImGui::BeginChild("route");
        for (const sim::Waypoint& w : route) {
            ImGui::Text("tick %5u  %7.1f %7.1f", w.tick, w.position.x / 1000.0, w.position.y / 1000.0);
        }
        ImGui::EndChild();
    }
    ImGui::End();
    return result;
}

// The transport buttons are drawn, so that they do not depend on the font having symbols.
enum class Icon { Start, Back, Play, Pause, Forward, Restart };

bool iconButton(const char* id, Icon icon, const char* tooltip, float width = 34) {
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const ImVec2 size{width, 28};
    const bool clicked = ImGui::Button(id, size);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tooltip);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImU32 ink = IM_COL32(235, 240, 250, 255);
    const ImVec2 c{at.x + size.x / 2, at.y + size.y / 2};
    // A triangle pointing right (+1) or left (-1), its middle at x.
    const auto arrow = [&](float x, float towards) {
        draw->AddTriangleFilled({x - 4 * towards, c.y - 7}, {x + 5 * towards, c.y}, {x - 4 * towards, c.y + 7}, ink);
    };
    const auto bar = [&](float x) { draw->AddRectFilled({x - 2, c.y - 7}, {x + 2, c.y + 7}, ink); };
    switch (icon) {
        case Icon::Start: bar(c.x - 6); arrow(c.x + 3, -1); break;
        case Icon::Back: arrow(c.x - 5, -1); arrow(c.x + 5, -1); break;
        case Icon::Play: arrow(c.x, 1); break;
        case Icon::Pause: bar(c.x - 4); bar(c.x + 4); break;
        case Icon::Forward: arrow(c.x - 5, 1); arrow(c.x + 5, 1); break;
        case Icon::Restart:  // a circle with an arrow head
            draw->PathArcTo(c, 7, -0.6f, 4.3f, 20);
            draw->PathStroke(ink, 0, 2.0f);
            draw->AddTriangleFilled({c.x + 2, c.y - 10}, {c.x + 9, c.y - 5}, {c.x + 2, c.y - 1}, ink);
            break;
    }
    return clicked;
}

// What the time bar asks the main loop to do.
struct Transport {
    std::optional<std::uint32_t> seek;
    bool restart = false;
};

// The player under the map: transport buttons and playback speed, then the loop as a bar
// with seconds above, ticks below and red marks where a player changed the world.
Transport timeBar(const sim::Simulation& sim, bool& paused, int& speed, float x, float width, float top) {
    Transport result;
    std::optional<std::uint32_t>& target = result.seek;
    ImGui::SetNextWindowPos({x, top});
    ImGui::SetNextWindowSize({width, kTimeBarHeight});
    ImGui::Begin("Time", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                                      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar);
    const std::uint32_t total = sim.loopTicks(), now = sim.tick(), last = total - 1;
    constexpr std::uint32_t kSecond = sim::kTicksPerSecond;
    if (iconButton("##restart", Icon::Restart, "Restart the world (clears Echoes)")) result.restart = true;
    ImGui::SameLine(0, 16);
    if (iconButton("##start", Icon::Start, "Back to the start of the loop")) target = 0;
    ImGui::SameLine();
    if (iconButton("##back", Icon::Back, "Back 1 s")) target = now > kSecond ? now - kSecond : 0;
    ImGui::SameLine();
    if (iconButton("##play", paused ? Icon::Play : Icon::Pause, paused ? "Play (space)" : "Pause (space)", 48)) {
        paused = !paused;
    }
    ImGui::SameLine();
    if (iconButton("##forward", Icon::Forward, "Forward 1 s")) target = std::min(now + kSecond, last);
    ImGui::SameLine(0, 16);
    ImGui::SetNextItemWidth(90);
    ImGui::SliderInt("##speed", &speed, 1, 32, "speed %dx", ImGuiSliderFlags_Logarithmic);
    ImGui::SameLine(0, 16);
    ImGui::Text("%.2f / %u s    tick %u / %u    loop %u", static_cast<double>(now) / kSecond,
                sim.config().loopSeconds, now, total, sim.loopsCompleted() + 1);

    const ImVec2 at = ImGui::GetCursorScreenPos();
    const ImVec2 size{std::max(50.0f, ImGui::GetContentRegionAvail().x), 54};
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
    const float barTop = at.y + 15, barBottom = at.y + 37;
    draw->AddRectFilled({at.x, barTop}, {at.x + size.x, barBottom}, IM_COL32(45, 50, 60, 255));
    draw->AddRectFilled({at.x, barTop}, {xAt(now), barBottom}, IM_COL32(60, 110, 180, 255));

    // Label every so many seconds that the numbers do not run into each other.
    std::uint32_t every = 600;
    for (const std::uint32_t seconds : {1u, 2u, 5u, 10u, 15u, 30u, 60u, 120u, 300u}) {
        if (xAt(seconds * kSecond) - at.x >= 45) {
            every = seconds;
            break;
        }
    }
    const bool everySecond = xAt(kSecond) - at.x >= 4;
    for (std::uint32_t second = 0; second <= sim.config().loopSeconds; ++second) {
        const bool labelled = second % every == 0;
        if (!labelled && !everySecond) continue;
        const float px = xAt(second * kSecond);
        draw->AddLine({px, labelled ? barTop : barBottom - 6}, {px, barBottom}, IM_COL32(150, 155, 165, 160));
        if (!labelled || px + 30 > at.x + size.x) continue;
        char text[24];
        std::snprintf(text, sizeof text, "%us", second);
        draw->AddText({px + 2, at.y}, IM_COL32(200, 200, 205, 255), text);
        std::snprintf(text, sizeof text, "%u", second * kSecond);
        draw->AddText({px + 2, barBottom + 2}, IM_COL32(140, 140, 150, 255), text);
    }

    const auto mark = [&](const sim::Track& track) {
        for (const sim::Command& command : track.commands) {
            if (!command.touchesWorld()) continue;
            const float px = xAt(command.tick);
            draw->AddTriangleFilled({px - 4, barTop}, {px + 4, barTop}, {px, barTop + 7}, IM_COL32(255, 90, 90, 255));
        }
    };
    for (const sim::Track& track : sim.echoTracks()) mark(track);
    mark(sim.liveTrack());

    draw->AddLine({xAt(now), barTop - 2}, {xAt(now), barBottom + 2}, IM_COL32(255, 255, 255, 255), 2);
    ImGui::End();
    return result;
}

int run(const Options& options) {
    fs::create_directories(options.settingsDir);
    const fs::path saved = options.settingsDir / "settings.json";
    const char* base = SDL_GetBasePath();
    const viewer::Settings defaults = viewer::loadSettings(fromUtf8(base ? base : "") / "defaults.json");

    // One marker per version: an older viewer that is still open must not look like a crash.
    viewer::RunMarker marker(options.settingsDir / "running-" CHRONO_VERSION ".marker");
    const bool recovered = marker.previousRunCrashed();
    viewer::Settings active = viewer::startupSettings(saved, defaults, recovered);
    viewer::Settings draft = active;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Chronography Prototype " CHRONO_VERSION " " CHRONO_BUILD " (stage 2)", 1460, 900, SDL_WINDOW_RESIZABLE,
                                     &window, &renderer)) {
        std::fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_SetRenderVSync(renderer, active.vsync ? 1 : 0);
    SDL_Texture* disc = makeDisc(renderer);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;  // panel layout is fixed, nothing to remember
    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    auto simulation = std::make_unique<sim::Simulation>(active.sim);
    std::optional<std::size_t> selected;
    if (options.select && *options.select < simulation->entities().size()) selected = options.select;

    // Player input bookkeeping.
    std::optional<std::pair<int, int>> sentMove = std::pair{0, 0};  // last direction sent
    std::uint32_t seenLoop = 0;
    std::int32_t sentStep = 0;  // speed of the last movement sent, mm per tick
    ListView list;
    viewer::ScenarioRunner scenario;
    std::vector<Path> echoPaths;  // one per Echo, made when first needed
    std::vector<std::uint32_t> affected;  // per entity, the tick a player first affected it
    std::string sessionNote;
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
    };
    forget();
    const auto rebuild = [&](const sim::SimConfig& config) {
        simulation.reset();  // free the old one first, large runs need the memory
        simulation = std::make_unique<sim::Simulation>(config);
        if (selected && *selected >= simulation->entities().size()) selected.reset();
        list.rows.clear();
        list.stale = true;
        forget();
    };
    // A restart: nothing scripted carries over.
    const auto restart = [&](const sim::SimConfig& config) {
        scenario.stop();
        rebuild(config);
    };
    // A save runs on its own thread, so that a large one does not stall the picture.
    std::future<std::optional<std::size_t>> saving;
    const auto advance = [&] {
        scenario.beforeStep(*simulation);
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
            if (affected[i] == 0 && (e.state != sim::EntityState::Neutral || e.condition != sim::Condition::Healthy)) {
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
    long steps = 0;

    while (running) {
        SDL_Event event;
        bool clicked = false, rightDown = false, rightUp = false;
        float clickX = 0, clickY = 0;
        float wheel = 0, wheelX = 0, wheelY = 0, dragX = 0, dragY = 0;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) running = false;
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_SPACE && !event.key.repeat &&
                !ImGui::GetIO().WantTextInput) {
                paused = !paused;
            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                SDL_ConvertEventToRenderCoordinates(renderer, &event);
                const bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
                if (event.button.button == SDL_BUTTON_LEFT && down) clicked = true;
                if (event.button.button == SDL_BUTTON_RIGHT) (down ? rightDown : rightUp) = true;
                clickX = event.button.x;
                clickY = event.button.y;
            }
            if (event.type == SDL_EVENT_MOUSE_WHEEL) {
                SDL_ConvertEventToRenderCoordinates(renderer, &event);
                wheel += event.wheel.y;
                wheelX = event.wheel.mouse_x;
                wheelY = event.wheel.mouse_y;
            }
            if (event.type == SDL_EVENT_MOUSE_MOTION && (event.motion.state & SDL_BUTTON_MMASK)) {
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
        if (options.demo) {
            // A fixed script: walk right, hold an entity, explode in the middle, release.
            const std::int32_t middle = simulation->config().mapSizeMetres * 500;
            if (simulation->loopsCompleted() == 0) {
                if (frame == 5) simulation->queue(sim::Command::move(1, 0));
                if (frame == 10 && selected) {
                    simulation->queue(sim::Command::hold(static_cast<std::uint32_t>(*selected)));
                }
                if (frame == 60) simulation->queue(sim::Command::move(0, 1));
                if (frame == 100) simulation->queue(sim::Command::explode(middle, middle, middle / 3));
                if (frame == 130 && selected) {
                    simulation->queue(sim::Command::release(static_cast<std::uint32_t>(*selected)));
                }
                if (frame == 150) simulation->queue(sim::Command::move(0, 0));
            }
        }

        // Advance the simulation by as many fixed ticks as real time asks for.
        const Uint64 now = SDL_GetTicksNS();
        const double frameMs = static_cast<double>(now - previous) / 1e6;
        if (frame > 0) {
            Timings::smooth(timings.frameMs, frameMs);
            frameTotalMs += frameMs;
        }
        const auto speed = static_cast<Uint64>(active.speed);
        if (!paused) owed += (now - previous) * speed;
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
        const auto fit = [&] {
            return MapView::fit(static_cast<float>(width), static_cast<float>(height),
                                simulation->config().mapSizeMetres, camera);
        };
        MapView view = fit();

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        if (!ImGui::GetIO().WantCaptureMouse) {
            if (wheel != 0 && view.contains(wheelX, wheelY)) {
                camera.zoomAt((wheelX - view.left) / view.size, (wheelY - view.top) / view.size,
                              SDL_powf(1.2f, wheel));
            }
            camera.x -= dragX / (view.size * camera.zoom);
            camera.y -= dragY / (view.size * camera.zoom);
            camera.clamp();
            view = fit();
        }
        const auto toMm = [&](float pixels) { return static_cast<std::int64_t>(pixels / view.pixelsPerMillimetre); };
        const bool onMap = view.contains(clickX, clickY) && !ImGui::GetIO().WantCaptureMouse;
        if (clicked && onMap) {
            const sim::Vec3i at = view.toMap(clickX, clickY);
            selected = viewer::pickEntity(simulation->positions(), at.x, at.y,
                                          toMm(static_cast<float>(active.dotRadiusPixels) + 5));
            if (selected) {
                const auto id = static_cast<std::uint32_t>(*selected);
                const bool held = simulation->entities()[*selected].state == sim::EntityState::Held;
                simulation->queue(held ? sim::Command::release(id) : sim::Command::hold(id));
            }
        }
        // Explosion: the radius grows 30 m per second of holding, from 2 m.
        if (rightDown && onMap) {
            chargeStart = now;
            chargeAt = view.toMap(clickX, clickY);
        }
        const std::int32_t charge = static_cast<std::int32_t>(std::min<Uint64>(
            2000 + (now - chargeStart) / 33'333, static_cast<Uint64>(simulation->config().mapSizeMetres) * 1500));
        if (rightUp && chargeStart != 0) {
            simulation->queue(sim::Command::explode(chargeAt.x, chargeAt.y, charge));
            chargeStart = 0;
        }

        // The entity under the mouse, on the map or (set by the list) in a list row.
        std::optional<std::size_t> hovered;
        if (options.hover && *options.hover < simulation->entities().size()) hovered = options.hover;
        if (SDL_GetMouseFocus() == window && !ImGui::GetIO().WantCaptureMouse) {
            float x = 0, y = 0;
            SDL_GetMouseState(&x, &y);
            SDL_RenderCoordinatesFromWindow(renderer, x, y, &x, &y);
            if (view.contains(x, y)) {
                const sim::Vec3i at = view.toMap(x, y);
                hovered = viewer::pickEntity(simulation->positions(), at.x, at.y,
                                             toMm(static_cast<float>(active.dotRadiusPixels) + 5));
            }
        }
        const auto [seek, restartClicked] = timeBar(
            *simulation, paused, draft.speed, kListWidth, static_cast<float>(width) - kListWidth - kPanelWidth,
            static_cast<float>(height) - kTimeBarHeight);
        entityList(*simulation, list, selected, hovered, static_cast<float>(height));
        legend(static_cast<float>(height) - kLegendHeight, kLegendHeight);
        const PanelResult panel = sidePanel(*simulation, draft, active, selected, timings, recovered,
                                            camera.zoom, sessionNote, static_cast<float>(width) - kPanelWidth, static_cast<float>(height));
        ImGui::Render();

        SDL_SetRenderDrawColor(renderer, 18, 20, 24, 255);
        SDL_RenderClear(renderer);
        if (active.echoPaths) {
            const auto tracks = simulation->echoTracks();
            while (echoPaths.size() < tracks.size()) {
                echoPaths.push_back(sim::trackPath(simulation->config(), tracks[echoPaths.size()],
                                                   simulation->loopTicks(), 5));
            }
        }
        const bool anyAffected = std::any_of(affected.begin(), affected.end(), [&](std::uint32_t t) { return t != 0 && t <= simulation->tick(); });
        drawMap(renderer, disc, view, *simulation, active.dotRadiusPixels, selected, hovered,
                {active.allPaths, active.echoPaths ? &echoPaths : nullptr, static_cast<float>(active.pathWidth),
                 active.fadeOthers && anyAffected ? &affected : nullptr});
        if (chargeStart != 0) {
            SDL_SetRenderDrawColor(renderer, 255, 90, 90, 255);
            drawCircle(renderer, view.toScreen(chargeAt), static_cast<float>(charge) * view.pixelsPerMillimetre);
        }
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

        // Speeds do not rebuild the world, so they apply at once. The player's speed is
        // part of each Move command, so Echoes keep the speed they had.
        active.speed = draft.speed;
        active.playerSpeed = draft.playerSpeed;
        active.echoPaths = draft.echoPaths;
        active.allPaths = draft.allPaths;
        active.fadeOthers = draft.fadeOthers;
        active.pathWidth = draft.pathWidth;
        active.dotRadiusPixels = draft.dotRadiusPixels;
        if (active.vsync != draft.vsync) {
            active.vsync = draft.vsync;
            SDL_SetRenderVSync(renderer, active.vsync ? 1 : 0);
        }
        if (panel.command) simulation->queue(*panel.command);
        if (seek && *seek != simulation->tick()) {
            // Not past a blast that is still waiting its turn.
            simulation->jumpTowards(std::min(*seek, scenario.nextTick(*simulation) - 1));
            while (simulation->tick() < *seek) advance();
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
        if (panel.apply || panel.reset) {
            viewer::Settings next = panel.reset ? defaults : draft;
            next.sim = sim::clamped(next.sim);
            const viewer::Settings old = active;
            active = draft = next;
            viewer::saveSettings(saved, active);
            SDL_SetRenderVSync(renderer, active.vsync ? 1 : 0);
            if (panel.reset || next.sim.seed != old.sim.seed || next.sim.mapSizeMetres != old.sim.mapSizeMetres) {
                if (!(next.sim == old.sim)) {
                    restart(active.sim);
                    restarted = true;
                }
            } else if (!(next.sim == old.sim)) {
                // Only what was edited changes (a scenario keeps its own loop length otherwise).
                sim::SimConfig config = simulation->config();
                if (next.sim.entityCount != old.sim.entityCount) config.entityCount = next.sim.entityCount;
                if (next.sim.loopSeconds != old.sim.loopSeconds) config.loopSeconds = next.sim.loopSeconds;
                auto changed = std::make_unique<sim::Simulation>(config);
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
                                                               : viewer::smallBlast(simulation->config()))});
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
            if (auto session = viewer::loadSession(sessionFile, error)) {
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
        std::printf("entities %u  frames %ld  avg frame %.2f ms  ticks %ld  avg tick %.3f ms  max tick %.3f ms\n",
                    active.sim.entityCount, frame, frameTotalMs / static_cast<double>(frame - 1), steps,
                    steps ? stepTotalMs / static_cast<double>(steps) : 0.0, stepMaxMs);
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
