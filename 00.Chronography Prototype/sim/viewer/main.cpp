// Debug viewer: a top-down map of the simulation with an entity list, details of the
// selected entity and a settings panel. It only reads the simulation and tells it to step.
//
// Command line (all optional, used for checking without clicking):
//   --settings-dir <dir>   keep settings and crash marker there instead of the user folder
//   --frames <n>           quit after n frames and print frame timings
//   --screenshot <file>    with --frames: save the last frame as a BMP
//   --select <index>       start with this entity selected

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include "pick.h"
#include "settings.h"
#include "sim/simulation.h"

namespace fs = std::filesystem;

namespace {

constexpr float kListWidth = 280.0f;
constexpr float kPanelWidth = 340.0f;
constexpr int kMaxTicksPerFrame = 5;  // beyond this the sim slows down instead of freezing

struct Options {
    fs::path settingsDir;
    fs::path screenshot;
    long frames = 0;
    std::optional<std::size_t> select;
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

// The square area of the window that shows the map, between the two side panels.
struct MapView {
    float left = 0, top = 0, size = 1;
    float pixelsPerMillimetre = 1;

    static MapView fit(float width, float height, std::int32_t mapSizeMetres) {
        constexpr float kMargin = 12.0f;
        const float free = width - kListWidth - kPanelWidth;
        const float size = std::max(1.0f, std::min(free, height) - 2 * kMargin);
        return {kListWidth + (free - size) / 2, (height - size) / 2, size,
                size / (static_cast<float>(mapSizeMetres) * 1000.0f)};
    }
    SDL_FPoint toScreen(const sim::Vec3i& p) const {
        return {left + static_cast<float>(p.x) * pixelsPerMillimetre,
                top + static_cast<float>(p.y) * pixelsPerMillimetre};
    }
    bool contains(float x, float y) const {
        return x >= left && x <= left + size && y >= top && y <= top + size;
    }
};

void drawMap(SDL_Renderer* renderer, SDL_Texture* disc, const MapView& view, const sim::Simulation& sim,
             int radius, std::optional<std::size_t> selected) {
    const SDL_FRect ground{view.left, view.top, view.size, view.size};
    SDL_SetRenderDrawColor(renderer, 34, 38, 46, 255);
    SDL_RenderFillRect(renderer, &ground);

    const float r = static_cast<float>(radius);
    const auto dot = [&](const sim::Vec3i& position, float size) {
        const SDL_FPoint centre = view.toScreen(position);
        const SDL_FRect target{centre.x - size, centre.y - size, 2 * size, 2 * size};
        SDL_RenderTexture(renderer, disc, nullptr, &target);
    };
    SDL_SetTextureColorMod(disc, 120, 200, 255);
    for (const sim::Vec3i& position : sim.positions()) dot(position, r);

    if (!selected) return;
    // The selected entity: its planned route as a line, then a larger dot on top.
    const auto route = sim.routeOf(*selected);
    SDL_SetRenderDrawColor(renderer, 255, 190, 70, 255);
    for (std::size_t i = 1; i < route.size(); ++i) {
        const SDL_FPoint a = view.toScreen(route[i - 1].position), b = view.toScreen(route[i].position);
        SDL_RenderLine(renderer, a.x, a.y, b.x, b.y);
    }
    SDL_SetTextureColorMod(disc, 255, 190, 70);
    dot(sim.positions()[*selected], r + 3);
}

// Pins an ImGui window to a fixed rectangle.
void beginPanel(const char* title, float x, float width, float height) {
    ImGui::SetNextWindowPos({x, 0});
    ImGui::SetNextWindowSize({width, height});
    ImGui::Begin(title, nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
}

void entityList(const sim::Simulation& sim, std::optional<std::size_t>& selected, float height) {
    beginPanel("Entities", 0, kListWidth, height);
    ImGuiListClipper clipper;  // only the visible rows are built, so the list stays cheap
    clipper.Begin(static_cast<int>(sim.entities().size()));
    while (clipper.Step()) {
        for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
            const auto i = static_cast<std::size_t>(row);
            const sim::Vec3i p = sim.positions()[i];
            char label[96];
            std::snprintf(label, sizeof label, "%-12s %7.1f %7.1f", sim::entityName(sim.entities()[i].id).c_str(),
                          p.x / 1000.0, p.y / 1000.0);
            if (ImGui::Selectable(label, selected == i)) selected = i;
        }
    }
    ImGui::End();
}

struct Timings {
    double stepMs = 0;   // cost of one simulation tick, smoothed
    double frameMs = 0;  // whole frame, smoothed
    static void smooth(double& value, double sample) { value = value == 0 ? sample : value * 0.95 + sample * 0.05; }
};

// What the side panel asks the main loop to do.
struct PanelResult {
    bool apply = false;  // settings in `draft` should be used
    bool reset = false;  // go back to defaults
    bool restart = false;
};

PanelResult sidePanel(const sim::Simulation& sim, viewer::Settings& draft, const viewer::Settings& active,
                      bool& paused, const std::optional<std::size_t>& selected, const Timings& timings,
                      bool recovered, float x, float height) {
    PanelResult result;
    beginPanel("Debug", x, kPanelWidth, height);
    if (recovered) ImGui::TextColored({1, 0.6f, 0.3f, 1}, "Last run ended unexpectedly: defaults loaded.");

    if (ImGui::Button(paused ? "Continue (space)" : "Pause (space)")) paused = !paused;
    ImGui::SameLine();
    result.restart = ImGui::Button("Restart");

    ImGui::Text("Time  %5.1f / %u s", static_cast<double>(sim.tick()) / sim::kTicksPerSecond, sim.config().loopSeconds);
    ImGui::Text("Tick  %u / %u", sim.tick(), sim.loopTicks());
    ImGui::Text("Loops completed  %u", sim.loopsCompleted());
    if (const auto last = sim.lastLoopChecksum()) {
        ImGui::Text("Loop checksum  %016llx", static_cast<unsigned long long>(*last));
        if (sim.mismatchedLoops() == 0) ImGui::TextColored({0.4f, 1, 0.5f, 1}, "All loops identical");
        else ImGui::TextColored({1, 0.3f, 0.3f, 1}, "%u loops differed from the first", sim.mismatchedLoops());
    } else {
        ImGui::TextDisabled("Loop checksum: after the first loop");
    }
    ImGui::Text("Tick %.3f ms   Frame %.2f ms", timings.stepMs, timings.frameMs);

    ImGui::SeparatorText("Settings");
    ImGui::PushItemWidth(150);
    ImGui::InputScalar("Entities", ImGuiDataType_U32, &draft.sim.entityCount);
    ImGui::InputScalar("Loop (s)", ImGuiDataType_U32, &draft.sim.loopSeconds);
    ImGui::InputScalar("Seed", ImGuiDataType_U64, &draft.sim.seed);
    ImGui::InputScalar("Map (m)", ImGuiDataType_S32, &draft.sim.mapSizeMetres);
    ImGui::SliderInt("Dot size", &draft.dotRadiusPixels, 1, 12);
    ImGui::Checkbox("VSync", &draft.vsync);
    ImGui::PopItemWidth();
    ImGui::BeginDisabled(draft == active);
    result.apply = ImGui::Button("Apply");
    ImGui::EndDisabled();
    ImGui::SameLine();
    result.reset = ImGui::Button("Reset to defaults");
    ImGui::TextDisabled("Changing entities, loop, seed or map restarts.");

    ImGui::SeparatorText("Selected");
    if (!selected) {
        ImGui::TextDisabled("Click a dot or a list row.");
    } else {
        const sim::Entity& entity = sim.entities()[*selected];
        const sim::Vec3i p = sim.positions()[*selected];
        const auto route = sim.routeOf(*selected);
        ImGui::Text("%s", sim::entityName(entity.id).c_str());
        ImGui::Text("Id %u   State neutral", entity.id);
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

int run(const Options& options) {
    fs::create_directories(options.settingsDir);
    const fs::path saved = options.settingsDir / "settings.json";
    const char* base = SDL_GetBasePath();
    const viewer::Settings defaults = viewer::loadSettings(fromUtf8(base ? base : "") / "defaults.json");

    viewer::RunMarker marker(options.settingsDir / "running.marker");
    const bool recovered = marker.previousRunCrashed();
    viewer::Settings active = viewer::startupSettings(saved, defaults, recovered);
    viewer::Settings draft = active;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Chronography Prototype - stage 1", 1400, 820, SDL_WINDOW_RESIZABLE,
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

    const auto rebuild = [&] {
        simulation.reset();  // free the old one first, large runs need the memory
        simulation = std::make_unique<sim::Simulation>(active.sim);
        if (selected && *selected >= simulation->entities().size()) selected.reset();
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
        bool clicked = false;
        float clickX = 0, clickY = 0;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) running = false;
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_SPACE && !event.key.repeat &&
                !ImGui::GetIO().WantTextInput) {
                paused = !paused;
            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
                SDL_ConvertEventToRenderCoordinates(renderer, &event);
                clicked = true;
                clickX = event.button.x;
                clickY = event.button.y;
            }
        }

        // Advance the simulation by as many fixed ticks as real time asks for.
        const Uint64 now = SDL_GetTicksNS();
        const double frameMs = static_cast<double>(now - previous) / 1e6;
        if (frame > 0) {
            Timings::smooth(timings.frameMs, frameMs);
            frameTotalMs += frameMs;
        }
        if (!paused) owed += now - previous;
        previous = now;
        owed = std::min<Uint64>(owed, kTickNs * kMaxTicksPerFrame);
        for (; owed >= kTickNs; owed -= kTickNs) {
            const Uint64 start = SDL_GetTicksNS();
            simulation->step();
            const double ms = static_cast<double>(SDL_GetTicksNS() - start) / 1e6;
            Timings::smooth(timings.stepMs, ms);
            stepTotalMs += ms;
            stepMaxMs = std::max(stepMaxMs, ms);
            ++steps;
        }

        int width = 0, height = 0;
        SDL_GetRenderOutputSize(renderer, &width, &height);
        const MapView view = MapView::fit(static_cast<float>(width), static_cast<float>(height),
                                          simulation->config().mapSizeMetres);

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        if (clicked && view.contains(clickX, clickY) && !ImGui::GetIO().WantCaptureMouse) {
            const auto toMm = [&](float pixels) { return static_cast<std::int64_t>(pixels / view.pixelsPerMillimetre); };
            selected = viewer::pickEntity(simulation->positions(), toMm(clickX - view.left), toMm(clickY - view.top),
                                          toMm(static_cast<float>(active.dotRadiusPixels) + 5));
        }

        entityList(*simulation, selected, static_cast<float>(height));
        const PanelResult panel = sidePanel(*simulation, draft, active, paused, selected, timings, recovered,
                                            static_cast<float>(width) - kPanelWidth, static_cast<float>(height));
        ImGui::Render();

        SDL_SetRenderDrawColor(renderer, 18, 20, 24, 255);
        SDL_RenderClear(renderer);
        drawMap(renderer, disc, view, *simulation, active.dotRadiusPixels, selected);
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

        // Settings changes are applied between frames, and saved before they are used,
        // so that a crash caused by them is followed by a reset to defaults.
        if (panel.apply || panel.reset) {
            viewer::Settings next = panel.reset ? defaults : draft;
            next.sim = sim::clamped(next.sim);
            const bool simChanged = !(next.sim == active.sim);
            active = draft = next;
            viewer::saveSettings(saved, active);
            SDL_SetRenderVSync(renderer, active.vsync ? 1 : 0);
            if (simChanged) rebuild();
        } else if (panel.restart) {
            rebuild();
        }
        if (panel.apply || panel.reset || panel.restart) {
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
