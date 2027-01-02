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
//   --skip-sweep 1         skip about the timeline after half a minute, and say what each took
//   --zoom-sweep 1         zoom in and out all the time, for what that costs
//   --follow-echo 1        follow that Echo once there is one
//   --autoplay 1           play the level by itself, as its button does
//   --map-only 1           a benchmark window: only the map, labelled, not taking the keyboard
//   --panels-hidden 1      a benchmark window with its panels, placed off the screen
//   --paced 1              at normal speed and 60 frames a second, for what the CPU is asked for
//   --fixed-step 1         one frame is one tick (times the speed), for comparable timings
//   --hover <index>        show this entity as if the mouse were over it
//   --zoom <factor>        start zoomed in on the middle of the map

#include <tuple>

#include "level_play.h"

namespace {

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
    viewer::Settings kept = active;  // as last written to the file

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
    std::optional<std::size_t> ghost, ghostWas, selectedWas;  // the Echo followed
    bool ghostCamera = false;
    bool ghostAsked = options.followEcho > 0;  // from the command line, once there is one
    std::optional<viewer::Pickable> lastPicked;
    bool selectedYou = false, youWas = false;  // your own player, selected
    std::vector<std::pair<float, float>> clicks;  // from the command line
    for (std::size_t at = 0; at < options.clicks.size();) {
        const std::size_t end = std::min(options.clicks.find(';', at), options.clicks.size());
        const std::string pair = options.clicks.substr(at, end - at);
        char* rest = nullptr;
        const float x = std::strtof(pair.c_str(), &rest);
        if (*rest == ',') clicks.push_back({x, std::strtof(rest + 1, nullptr)});
        at = end + 1;
    }

    // Player input bookkeeping.
    std::optional<std::pair<int, int>> sentMove = std::pair{0, 0};  // last direction sent
    int viewFloor = options.floor;
    int selectedSite = options.site.value_or(-1), litSite = -1;
    float lastClickX = -100, lastClickY = -100;
    sim::SimConfig siteWorld = simulation->config();
    SiteRegulars regulars;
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
    sim::RiftWatch rifts;
    bool readyMade = false;  // a test scenario's world: its blasts are meant to hit what they hit
    std::string riftNote;    // how the last rift ended, until play goes on
    bool endRefused = false;  // you tried to end a loop with a rift open or coming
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
    bool rockKey = false;  // a rock or the block is to be picked up or put down
    bool bodyKey = false;  // the nearest body is to be taken, or the one you are in left
    bool wasInBody = false;
    Camera camera;
    camera.zoom = options.zoom;
    camera.clamp();

    PlayProgress progress;  // of a level you play
    // The last finished playthrough, kept while autoplay runs the level again, for the timeline.
    std::unique_ptr<sim::Simulation> past;
    PlayProgress pastProgress;
    viewer::Autoplay autoplay;  // while it plays one by itself

    // Forgets everything collected about the world so far.
    Glide glide;
    const auto forget = [&] {
        glide.clear();
        ghost.reset();
        selectedYou = false;
        affected.assign(simulation->entities().size(), 0);
        echoPaths.clear();
        echoWalks.clear();
        shownAt.reset();
    };
    forget();
    // Not for a run from the command line, which is for checking or measuring something.
    autoplay.on = options.autoplay || (options.frames == 0 && active.autoplay);
    const auto rebuild = [&](const sim::SimConfig& config) {
        simulation.reset();  // free the old one first, large runs need the memory
        simulation = buildWorld(window, renderer, config, types);
        if (selected && *selected >= simulation->entities().size()) selected.reset();
        object.reset();
        history.clear();
        list.rows.clear();
        list.stale = true;
        forget();
        rifts.reset();
        riftNote.clear();
        pickedEvent = -1;
        progress = {};
        autoplay = {};
    };
    // A restart: nothing scripted carries over.
    const auto restart = [&](const sim::SimConfig& config) {
        scenario.stop();
        readyMade = false;
        rebuild(config);
    };
    // A save runs on its own thread, so that a large one does not stall the picture.
    std::future<std::optional<std::size_t>> saving;
    viewer::CpuMeter cpu;
    Uint64 frameDue = SDL_GetTicksNS();  // of a paced run
    const auto tick = [&] {
        scenario.beforeStep(*simulation);
        if (options.demo == 1) viewer::demoCommands(*simulation, selected);
        if (options.demo == 2) viewer::bigBombCommands(*simulation);
        // New input changes the future, so what was noted about later ticks goes.
        if (simulation->hasQueuedCommands()) {
            for (std::uint32_t& since : affected) {
                if (since > simulation->tick()) since = 0;
            }
        }
        const std::uint32_t putBack = simulation->echoesPutBack();
        simulation->step();
        if (simulation->echoesPutBack() != putBack) echoWalks.clear(), echoPaths.clear(), shownAt.reset();
        progress.note(*simulation);
        if (simulation->tick() == 0) std::fill(affected.begin(), affected.end(), 0);
        for (std::size_t i = 0; i < affected.size(); ++i) {
            const sim::Entity& e = simulation->entities()[i];
            if (affected[i] == 0 && (e.state != sim::EntityState::Neutral || e.condition != sim::Condition::Healthy ||
                                     simulation->moodOf(i) != 0)) {
                affected[i] = simulation->tick();
            }
        }
    };
    // A little pink bubble where a loop is left and begun. Only what is shown: nothing reads it.
    struct Pop {
        sim::Vec3i at;
        Uint64 born;
    };
    std::vector<Pop> pops;
    const auto pop = [&](const sim::Vec3i& at) { pops.push_back({at, SDL_GetTicksNS()}); };
    const auto endLoopHere = [&](std::int32_t pace, auto step) {
        pop(simulation->avatars().back().position);
        viewer::endLoop(*simulation, pace, step);
        pop(simulation->avatars().back().position);
    };
    // One tick, with what autoplay does before it.
    const auto advance = [&] {
        switch (autoplay.on ? autoplay.drive(*simulation) : viewer::Autoplay::Next::Step) {
            case viewer::Autoplay::Next::Step: break;
            case viewer::Autoplay::Next::EndLoop:
                endLoopHere(0, tick);
                break;
            case viewer::Autoplay::Next::Done: break;
        }
        tick();
        if (progress.won) autoplay.on = false;
    };
    // Looks for a time rift; true while one is open, which stops the clock.
    const auto riftOpen = [&] {
        const bool needed = simulation->play() && simulation->play()->mend;
        if ((!active.timeRifts && !needed) || readyMade || options.demo != 0) {
            rifts.reset();
            return false;
        }
        // Autoplay resolves it by itself.
        return rifts.update(*simulation).stage == sim::RiftWatch::Stage::Open && !autoplay.on;
    };

    // After the world went back: nothing was affected later than now.
    const auto forgetLater = [&] {
        for (std::uint32_t& since : affected) {
            if (since > simulation->tick()) since = 0;
        }
        rifts.reset();
        echoWalks.clear();
        echoPaths.clear();
        shownAt.reset();
    };
    // While you are an Echo: brings you back once it is done, and notes running out of time.
    // True if the clock has to stop.
    const auto resolved = [&](bool was) {
        if (!was) return false;
        if (!simulation->resolving()) {
            riftNote = "Not in time. What you did is taken back.";
            forgetLater();
            return true;
        }
        const auto back = simulation->tryReturn();
        if (!back) return false;
        std::fill(affected.begin(), affected.end(), 0);
        while (simulation->tick() < *back) tick();  // what you did before, not autoplay again
        forgetLater();
        riftNote = "Rift resolved. You are yourself again.";
        return true;
    };

    constexpr Uint64 kTickNs = SDL_NS_PER_SECOND / sim::kTicksPerSecond;
    Uint64 previous = SDL_GetTicksNS(), owed = 0;
    // Autoplay holds the clock a moment at each new thing it does, so that it can be followed, and
    // starts a finished level over after a little longer. Neither in a run that counts frames.
    constexpr Uint64 kReadNs = 2 * SDL_NS_PER_SECOND, kAgainNs = 3 * SDL_NS_PER_SECOND;
    Uint64 holdUntil = 0, againAt = 0;
    std::tuple<std::size_t, std::uint32_t, bool> told{999, 0, false};  // step, loop, resolving
    bool reversing = false;  // bouncing, and on the way back
    sim::Simulation::Rewind rewind;
    bool running = true;
    bool paused = options.frames == 0 && !active.autoplay;
    long frame = 0;
    Timings timings;
    double frameTotalMs = 0, stepTotalMs = 0, stepMaxMs = 0;
    std::vector<double> frameTimes;  // for the command line report
    std::vector<double> skipTimes;   // of the frames a skip was made in
    std::size_t skips = 0;
    Uint64 skippedAt = 0;  // when the skip of the frame before was made
    long steps = 0;

    while (running) {
        SDL_Event event;
        bool clicked = false, rightDown = false, rightUp = false;
        float clickX = 0, clickY = 0;
        float wheel = 0, wheelX = 0, wheelY = 0, dragX = 0, dragY = 0;
        bool playAgain = false;  // autoplay starting a finished level over
        const auto finished = [&] { return simulation->play() && simulation->playState().completed; };
        if (const long n = (frame - 40) / 20; frame >= 40 && n < static_cast<long>(clicks.size())) {
            const long step = (frame - 40) % 20;
            SDL_Event made{};
            if (step == 0) {
                made.type = SDL_EVENT_MOUSE_MOTION;
                made.motion.windowID = SDL_GetWindowID(window);
                made.motion.x = clicks[n].first;
                made.motion.y = clicks[n].second;
                SDL_PushEvent(&made);
            } else if (step == 2 || step == 4) {
                made.type = step == 2 ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
                made.button.windowID = SDL_GetWindowID(window);
                made.button.button = SDL_BUTTON_LEFT;
                made.button.down = step == 2;
                made.button.x = clicks[n].first;
                made.button.y = clicks[n].second;
                SDL_PushEvent(&made);
            }
        }
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) running = false;
            if (event.type == SDL_EVENT_KEY_DOWN && !ImGui::GetIO().WantTextInput) {
                if (event.key.key == SDLK_PAGEUP) ++viewFloor;  // kept within the map below
                if (event.key.key == SDLK_PAGEDOWN) --viewFloor;
            }
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_R && !event.key.repeat &&
                !ImGui::GetIO().WantTextInput) {
                rockKey = true;
            }
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_E && !event.key.repeat &&
                !ImGui::GetIO().WantTextInput) {
                bodyKey = true;
            }
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_C && !event.key.repeat &&
                !ImGui::GetIO().WantTextInput) {
                followPlayer = !followPlayer;
            }
            const bool space = event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_SPACE && !event.key.repeat;
            if (holdUntil != 0 && (space || event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)) {  // read: go on
                holdUntil = 0;
                if (space) continue;
            }
            if (event.type == SDL_EVENT_KEY_DOWN && !ImGui::GetIO().WantTextInput) {
                const SDL_Keycode key = event.key.key;
                const int step = key == SDLK_EQUALS || key == SDLK_PLUS || key == SDLK_KP_PLUS ? 1
                                 : key == SDLK_MINUS || key == SDLK_KP_MINUS                   ? -1
                                                                                               : 0;
                if (step != 0) draft.speed = active.speed = viewer::nextSpeed(active.speed, step);
            }
            if (space && !ImGui::GetIO().WantTextInput) paused = !paused;
            // Setting off starts the clock, unless a prompt is waiting for an answer.
            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat && !ImGui::GetIO().WantTextInput &&
                (event.key.scancode == SDL_SCANCODE_W || event.key.scancode == SDL_SCANCODE_A ||
                 event.key.scancode == SDL_SCANCODE_S || event.key.scancode == SDL_SCANCODE_D) &&
                !finished()) {
                paused = false;
            }
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE && !event.key.repeat &&
                !ImGui::GetIO().WantTextInput) {
                if (object || selectedSite >= 0) object.reset(), selectedSite = -1;
                else if (ghost) ghost.reset();
                else if (selectedYou) selectedYou = false;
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
        const bool sprint = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0 &&
                            (!simulation->play() ||
                             static_cast<int>(simulation->loopsCompleted()) + 1 >= simulation->play()->sprintFrom);
        const std::int32_t step =
            active.playerSpeed * 100 / static_cast<int>(sim::kTicksPerSecond) * (sprint ? 2 : 1);
        const bool speedChanged = step != sentStep && move != std::pair{0, 0};
        if (autoplay.on && move != std::pair{0, 0}) {
            autoplay.on = false;
            sentMove.reset();
        }
        // A step of your own, anything else you do, or the box unticked: forwards from here.
        if (reversing && (!active.bounce || move != std::pair{0, 0} || simulation->hasQueuedCommands())) {
            reversing = false;
            rewind = {};
            if (move != std::pair{0, 0}) sentMove.reset();
            else sentMove = move;
        }
        if (!paused && !autoplay.on && !reversing && (move != sentMove || speedChanged)) {
            simulation->queue(sim::Command::move(move.first, move.second, step, sprint));
            sentMove = move;
            sentStep = step;
        }
        // Advance the simulation by as many fixed ticks as real time asks for.
        const Uint64 now = SDL_GetTicksNS();
        const double frameMs = static_cast<double>(now - previous) / 1e6;
        if (frame > 0) {
            // The skip and the drawing of where it got to.
            if (skippedAt) skipTimes.push_back(static_cast<double>(now - skippedAt) / 1e6);
            skippedAt = 0;
            Timings::smooth(timings.frameMs, frameMs);
            frameTotalMs += frameMs;
            // Not counting the start. A paced run waits between frames, so its work is timed below.
            if (frame > 10 && options.frames > 0 && !options.paced) frameTimes.push_back(frameMs);
        }
        // Anything else you do also takes over from autoplay. (What it queues itself is stepped at once.)
        if (autoplay.on && simulation->hasQueuedCommands()) {
            autoplay.on = false;
            sentMove.reset();
        }
        const double speed = active.speed;
        if (holdUntil != 0 && (now >= holdUntil || !autoplay.on)) holdUntil = 0;
        const Uint64 passed = options.fixedStep ? kTickNs : now - previous;
        if (!paused && holdUntil == 0) owed += static_cast<Uint64>(static_cast<double>(passed) * speed);
        previous = now;
        owed = std::min(owed, static_cast<Uint64>(static_cast<double>(kTickNs * kMaxTicksPerFrame) * std::max(speed, 1.0)));
        if (speed >= 1) glide.clear();
        if (reversing && owed >= kTickNs) {
            // Only what was recorded is shown: nothing is judged, asked or said on the way.
            const auto back = static_cast<std::uint32_t>(owed / kTickNs);
            owed %= kTickNs;
            simulation->rewindTo(simulation->tick() > back ? simulation->tick() - back : 0, rewind);
            progress.won = simulation->playState().completed;
            glide.clear();
            if (simulation->tick() == 0) reversing = false, rewind = {};
        }
        for (; !reversing && owed >= kTickNs; owed -= kTickNs) {
            // The end of the loop is where a bounce turns, so that the loop is not left.
            if (active.bounce && !simulation->resolving() && simulation->tick() + 1 >= simulation->loopTicks()) {
                if (againAt == 0) againAt = SDL_GetTicksNS() + (options.frames == 0 ? kAgainNs : 0);
                owed = 0;
                break;
            }
            // An open rift holds the clock, so that it cannot be stepped past to the loop's end.
            if (riftOpen()) {
                owed = 0;
                break;
            }
            // A finished level has nothing further to play: running on would leave its loop behind.
            if (!active.bounce && progress.won) {
                paused = true;
                owed = 0;
                break;
            }
            const Uint64 start = SDL_GetTicksNS();
            const bool was = simulation->resolving() != nullptr;
            const bool won = progress.won, conflicted = simulation->conflict().tick != 0;
            if (speed < 1) glide.keep(*simulation);
            const std::uint32_t loop = simulation->loopsCompleted(), before = simulation->tick();
            const sim::Vec3i stood = simulation->avatars().back().position;
            const std::size_t popped = pops.size();
            const bool ran = autoplay.on;  // by itself, up to this tick
            advance();
            // The loop ran out by itself.
            if (simulation->loopsCompleted() != loop && pops.size() == popped) {
                pop(stood);
                pop(simulation->avatars().back().position);
            }
            // An Echo that got to where its own loop was ended.
            const auto echoes = simulation->echoTracks();
            for (std::size_t e = 0; e < echoes.size() && e < simulation->avatars().size(); ++e) {
                for (const sim::Command& c : echoes[e].commands) {
                    if (c.type == sim::CommandType::EndLoop && c.tick == simulation->tick() && simulation->tick() == before + 1) {
                        pop(simulation->avatars()[e].position);
                    }
                }
            }
            const double ms = static_cast<double>(SDL_GetTicksNS() - start) / 1e6;
            Timings::smooth(timings.stepMs, ms);
            stepTotalMs += ms;
            stepMaxMs = std::max(stepMaxMs, ms);
            timings.worstMs = std::max(timings.worstMs, ms);
            ++steps;
            if (!was && simulation->resolving()) forgetLater();  // autoplay went back to resolve
            if (resolved(was) && !autoplay.on) {
                paused = true;
                sentMove.reset();
                owed = 0;
                break;
            }
            if (!conflicted && simulation->conflict().tick != 0) {  // stop to show it
                paused = true;
                owed = 0;
                break;
            }
            if (!paused) riftNote.clear();
            const std::tuple at{progress.hint, simulation->loopsCompleted(), simulation->resolving() != nullptr};
            if (autoplay.on && options.frames == 0 && at != told) {
                told = at;
                holdUntil = SDL_GetTicksNS() + kReadNs;
                owed = 0;
                break;
            }
            // Getting out stops the clock for its prompt.
            if (progress.won && !won) {
                // A run of your own stays as it is; only one played by itself starts over.
                if (simulation->play() && ran) {
                    past = std::make_unique<sim::Simulation>(*simulation);
                    pastProgress = progress;
                }
                if ((active.autoplay && ran && options.frames == 0) || active.bounce) {
                    againAt = SDL_GetTicksNS() + (options.frames == 0 ? kAgainNs : 0);
                }
                paused = true;
                owed = 0;
                break;
            }
            if (riftOpen()) {
                owed = 0;
                break;
            }
        }
        if (!reversing && riftOpen()) paused = true;

        int width = 0, height = 0;
        SDL_GetRenderOutputSize(renderer, &width, &height);
        // Every frame, so that a move to another monitor or a change in Windows shows at once.
        if (const float scale = wantedScale(monitorScale(), active.uiScale, width); scale != scaledTo) {
            scaleUi(scale, classicFont, scalableFont);
            scaledTo = scale;
            if (options.mapOnly) kListWidth = kPanelWidth = kTimeBarHeight = 0;  // the map has it all
        }
        if (!options.mapOnly) kTimeBarHeight = ui(108) + echoLinesHeight(*simulation);
        gMap = monitorScale();
        const int floors = simulation->map() ? simulation->map()->floors() : 1;
        const int lowest = simulation->map() ? simulation->map()->lowest() : 0;
        viewFloor = std::clamp(viewFloor, lowest, lowest + floors - 1);
        const auto fit = [&] {
            // Under the map, a strip of its own for what the keys do.
            const float strip = options.mapOnly ? 0 : ui(kControlsStrip);
            MapView fitted = MapView::fit(static_cast<float>(width), static_cast<float>(height) - strip,
                                          simulation->config().mapSizeMetres, camera);
            fitted.floor = viewFloor;
            fitted.floors = floors;
            glide.part = static_cast<float>(std::min(1.0, static_cast<double>(owed) / static_cast<double>(kTickNs)));
            fitted.glide = &glide;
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
            ImGui::SameLine();
            ImGui::Checkbox("auto zoom", &draft.autoZoom);
            ImGui::SetItemTooltip("Also zooms in when you select or follow someone. Off: the zoom stays as you set it.");
            if (ghost) {
                const std::string text = "Following Echo " + std::to_string(*ghost + 1) + "  (x)";
                if (ImGui::Button(text.c_str())) ghost.reset();
            }
            if (floors > 1) {
                ImGui::SetNextItemWidth(ui(160));
                ImGui::SliderInt("##level", &viewFloor, lowest, lowest + floors - 1,
                                 viewFloor < 0 ? "Cellar %d" : viewFloor == 0 ? "Ground floor" : "Floor %d");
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
            if (dragX != 0 || dragY != 0) follow = followPlayer = ghostCamera = false;
            view = fit();
        }
        if (ghostAsked && static_cast<std::size_t>(options.followEcho) < simulation->avatars().size()) {
            ghost = static_cast<std::size_t>(options.followEcho - 1);
            ghostAsked = false;
        }
        // One thing is followed at a time: an Echo, someone, or you.
        if (ghost && *ghost + 1 >= simulation->avatars().size()) ghost.reset();
        if (ghost != ghostWas && ghost) {
            selected.reset();
            selectedYou = false;
            follow = followPlayer = false;
            ghostCamera = true;
            if (active.autoZoom && camera.zoom < 3) camera.zoom = 3, camera.clamp();
        } else if (selectedYou && !youWas) {
            selected.reset();
            ghost.reset();
        } else if (selected && selected != selectedWas) {
            ghost.reset();
            selectedYou = false;
        } else if (followPlayer) {
            ghost.reset();
        }
        youWas = selectedYou;
        ghostWas = ghost;
        selectedWas = selected;
        // Going into a body brings the camera close and keeps it on you; a level you play is small
        // enough to keep seeing whole.
        const bool inBody = you(*simulation).body != sim::kNoBody;
        if (inBody && !wasInBody && !simulation->play()) {
            followPlayer = true;
            if (active.autoZoom) camera.zoom = std::max(camera.zoom, 6.0f);
            camera.clamp();
        }
        wasInBody = inBody;
        if (follow && selected && *selected < simulation->entities().size()) {
            const float mapMm = static_cast<float>(simulation->config().mapSizeMetres) * 1000.0f;
            const sim::Vec3i p = view.entity(*simulation, *selected);
            // Close enough to have somewhere to go, when it is switched on; the wheel stays free.
            if (active.autoZoom && !followed && camera.zoom < 3) camera.zoom = 3;
            camera.x = static_cast<float>(p.x) / mapMm;
            camera.y = static_cast<float>(p.y) / mapMm;
            camera.clamp();
            if (floors > 1) viewFloor = std::clamp(sim::floorOf(p), lowest, lowest + floors - 1);
            view = fit();
        }
        followed = follow && selected;
        // On you: close enough when switched on, and the wheel stays free.
        if (followPlayer && !simulation->avatars().empty()) {
            const float mapMetres = static_cast<float>(simulation->config().mapSizeMetres);
            const sim::Resolution* redo = simulation->resolving();
            const sim::Vec3i p = view.avatar(*simulation, redo ? redo->track : simulation->avatars().size() - 1);
            if (active.autoZoom && !followedPlayer) camera.zoom = std::max(camera.zoom, std::clamp(mapMetres / 30, 2.0f, 20.0f));
            camera.x = static_cast<float>(p.x) / (mapMetres * 1000);
            camera.y = static_cast<float>(p.y) / (mapMetres * 1000);
            camera.clamp();
            if (floors > 1) viewFloor = std::clamp(sim::floorOf(p), lowest, lowest + floors - 1);
            view = fit();
        }
        followedPlayer = followPlayer;
        if (ghost && *ghost + 1 < simulation->avatars().size() && ghostCamera) {
            const float mapMm = static_cast<float>(simulation->config().mapSizeMetres) * 1000.0f;
            const sim::Vec3i p = view.avatar(*simulation, *ghost);
            camera.x = static_cast<float>(p.x) / mapMm;
            camera.y = static_cast<float>(p.y) / mapMm;
            camera.clamp();
            if (floors > 1) viewFloor = std::clamp(sim::floorOf(p), lowest, lowest + floors - 1);
            view = fit();
        }
        if (options.zoomSweep) {  // 40 frames in, 40 out, as a wheel turned steadily
            camera.zoom = std::max(1.0f, camera.zoom * (frame / 40 % 2 ? 1 / 1.03f : 1.03f));
            camera.clamp();
            view = fit();
        }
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
                                     view.floors > 1 ? view.floor : viewer::kAllFloors);
        };
        // A click follows what moves and inspects the rest; clicking the same spot again goes
        // down through what lies there. Bare ground closes what is inspected, and no more.
        if (clicked && onMap) {
            const bool sameSpot = SDL_fabsf(clickX - lastClickX) < 6 && SDL_fabsf(clickY - lastClickY) < 6;
            const auto pick = viewer::nextPick(under(clickX, clickY), lastPicked, sameSpot);
            lastPicked = pick;
            // One of you, unless something that moves lies there too; a second click goes past.
            std::optional<std::size_t> one;
            if (!sameSpot && !(pick && pick->entity && followable(*simulation, static_cast<std::size_t>(pick->index)))) {
                const sim::Vec3i at = view.toMap(clickX, clickY);
                const std::int64_t reach = toMm(mapPx(static_cast<float>(active.dotRadiusPixels)) *
                                                    growthOf(view.pixelsPerMillimetre) + mapPx(5));
                const auto avatars = simulation->avatars();
                for (std::size_t a = 0; a < avatars.size(); ++a) {
                    const sim::Vec3i p = avatars[a].position;
                    const std::int64_t dx = p.x - at.x, dy = p.y - at.y;
                    if (dx * dx + dy * dy <= reach * reach) one = a;  // the last is the present you
                }
            }
            if (one) {
                if (*one + 1 == simulation->avatars().size()) selectedYou = true;
                else ghost = *one;
            } else if (pick && pick->entity && followable(*simulation, static_cast<std::size_t>(pick->index))) {
                selected = static_cast<std::size_t>(pick->index);
            } else {
                object.reset();
                selectedSite = -1;
                if (pick && pick->entity) object = static_cast<std::size_t>(pick->index);
                else if (pick) selectedSite = pick->index;
            }
            lastClickX = clickX;
            lastClickY = clickY;
            // From close by, a click on something also takes you into it.
            if (pick && pick->entity && canPossess(*simulation, static_cast<std::size_t>(pick->index))) {
                simulation->queue(sim::Command::possess(static_cast<std::uint32_t>(pick->index)));
            }
        }
        if (bodyKey) {
            bodyKey = false;
            if (you(*simulation).body != sim::kNoBody) {
                simulation->queue(sim::Command::leave());
            } else if (const auto near = nearestBody(*simulation)) {
                simulation->queue(sim::Command::possess(static_cast<std::uint32_t>(*near)));
            }
        }
        // At a level's block the same key takes it up and puts it down.
        if (rockKey && simulation->play() && simulation->play()->core >= 0) {
            const auto block = static_cast<std::size_t>(simulation->play()->core);
            const std::size_t mine = simulation->resolving() ? simulation->resolving()->track
                                                             : simulation->avatars().size() - 1;
            if (simulation->playState().carrier == mine) {
                simulation->queue(sim::Command::putDown());
                rockKey = false;
            } else if (sim::distance(you(*simulation).position, simulation->positions()[block]) <= 1'500) {
                simulation->queue(sim::Command::pickUp());
                rockKey = false;
            }
        }
        // A rock: the one you are next to is picked up, else one is put down where you stand.
        if (rockKey) {
            rockKey = false;
            const sim::Vec3i at = you(*simulation).position;
            const auto near = std::find_if(
                simulation->obstacles().begin(), simulation->obstacles().end(), [&](const sim::Obstacle& o) {
                    return o.radius == sim::kRockRadius && sim::floorOf(o.at) == sim::floorOf(at) &&
                           sim::distance(o.at, at) <= o.radius + 1'500;
                });
            simulation->queue(near != simulation->obstacles().end()
                                  ? sim::Command::lift(near->at.x, near->at.y, sim::floorOf(at))
                                  : sim::Command::drop(at.x, at.y, sim::kRockRadius, sim::floorOf(at)));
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
        auto [seek, restartClicked, markedEvent, markedEcho] =
            options.mapOnly ? Transport{}
                            : timeBar(*simulation, paused, draft.speed, draft.autoplay, draft.bounce, kListWidth,
                                      static_cast<float>(width) - kListWidth - kPanelWidth,
                                      static_cast<float>(height) - kTimeBarHeight, options.hoverEvent,
                                      ghost ? static_cast<int>(*ghost) : -1);
        if (markedEcho >= 0) {
            const auto e = static_cast<std::size_t>(markedEcho);
            ghost = ghost == e ? std::nullopt : std::optional<std::size_t>(e);
        }
        if (!options.mapOnly) {
            entityList(*simulation, list, picked, selected, object, selectedSite, hovered, static_cast<float>(height), ghost);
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
            // A row that stands for one that moves selects it.
            if (picked.picks.size() == 1 && picked.picks.front().by == By::Avatar) {
                const auto a = static_cast<std::size_t>(picked.picks.front().value);
                if (a + 1 == simulation->avatars().size()) selectedYou = true;
                else ghost = a;
            } else {
                std::optional<std::size_t> only;
                std::size_t moving = 0;
                for (std::size_t i = 0; i < simulation->entities().size() && moving < 2; ++i) {
                    if (followable(*simulation, i) && matches(*simulation, i, picked)) only = i, ++moving;
                }
                if (moving == 1) selected = only, ghost.reset(), selectedYou = false;
            }
        }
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
        const float inspectHeight = std::max(ui(240), static_cast<float>(height) * 0.28f);
        PanelResult panel =
            options.mapOnly ? PanelResult{}
                            : sidePanel(*simulation, draft, active, defaults, look, timings, recovered,
                                        camera.zoom, sessionNote, static_cast<float>(width) - kPanelWidth,
                                        static_cast<float>(height) - inspectHeight);
        if (!options.mapOnly) {
            inspectPanel(*simulation, look, regulars, icons, static_cast<float>(width) - kPanelWidth, kPanelWidth,
                         static_cast<float>(height) - inspectHeight, inspectHeight);
        }
        const bool wasFollowing = follow;
        if (!options.mapOnly) {
            selectedPanel(*simulation, look, icons, history, follow, static_cast<float>(height), ghost, ghostCamera,
                          selectedYou, followPlayer);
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
        if (active.echoPaths || ghost) {
            const auto tracks = simulation->echoTracks();
            while (echoWalks.size() < tracks.size()) {
                // Where it really got to, rocks and all, if it has been played.
                // An Echo being done again shows the way it had, which you are to get back to.
                const sim::Resolution* redo = simulation->resolving();
                const sim::Track& track = redo && redo->track == echoWalks.size() ? redo->original
                                                                                  : tracks[echoWalks.size()];
                if (track.walked.empty()) {
                    echoWalks.push_back(
                        sim::trackPath(simulation->config(), track, simulation->loopTicks(), sim::kWalkSample));
                } else {
                    Path path{sim::spawnPoint(simulation->config())};
                    path.insert(path.end(), track.walked.begin(), track.walked.end());
                    echoWalks.push_back(std::move(path));
                }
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
                        // Not for one being done again: you may be far off its way.
                        const sim::Resolution* redo = simulation->resolving();
                        if (!redo || redo->track != e) walked.push_back(simulation->avatars()[e].position);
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
                {active.allPaths, active.echoPaths || ghost ? &echoPaths : nullptr, mapPx(static_cast<float>(active.pathWidth)),
                 mapPx(static_cast<float>(active.echoPathWidth)),
                 showHappened || (active.fadeOthers && anyAffected) ? &affected : nullptr,
                 showHappened ? Filter{} : picked, active.creaturePaths,
                 active.movingPaths, selectedSite, hoveredSite, spot, &crowd, &crowdSites,
                 mapPx(static_cast<float>(active.focusDotSize)) * growth, mapPx(static_cast<float>(active.focusPathWidth)),
                 &comers, active.comingNext || hoverComing == 1, active.comingLater || hoverComing == 2, showHappened,
                 symbols && camera.zoom > 1.01f && view.pixelsPerMillimetre * 1000 >= mapPx(kIconScale) ? &icons : nullptr,
                 symbols ? &icons : nullptr, growth, object, active.relatedBuildings, active.relatedLines,
                 active.wholePaths, active.highlightWhole,
                 active.ownTrail ? mapPx(static_cast<float>(active.focusPathWidth)) : 0.0f,
                 ghost ? static_cast<int>(*ghost) : -1, !active.echoPaths});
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
        markPlay(*simulation, view);
        std::erase_if(pops, [](const Pop& p) { return SDL_GetTicksNS() - p.born > SDL_NS_PER_SECOND / 2; });
        for (const Pop& p : pops) {
            if (view.floor == sim::floorOf(p.at)) {
                drawPop(view, p.at, static_cast<float>(SDL_GetTicksNS() - p.born) / (SDL_NS_PER_SECOND / 2));
            }
        }
        if (holdUntil != 0) markSubject(*simulation, progress, view, static_cast<float>(SDL_GetTicks() % 700) / 700);
        const PlayChoice asked = options.mapOnly ? PlayChoice::None : playNotice(*simulation, progress, autoplay.on,
                                                                      rifts.state().stage != sim::RiftWatch::Stage::Calm,
                                                                      againAt != 0, view);
        if (!options.mapOnly) {
            Usable usableNow;
            usableNow.sprint = !simulation->play() ||
                            static_cast<int>(simulation->loopsCompleted()) + 1 >= simulation->play()->sprintFrom;
            usableNow.body = you(*simulation).body != sim::kNoBody || nearestBody(*simulation).has_value();
            usableNow.endLoop = simulation->play() && !simulation->resolving() && mayEndLoop(*simulation, progress) &&
                                rifts.state().stage == sim::RiftWatch::Stage::Calm;
            usableNow.rewind = rifts.state().stage != sim::RiftWatch::Stage::Calm || simulation->resolving() ||
                            simulation->conflict().tick != 0;
            controlsStrip(view, usableNow, active.swapMouse);
        }
        if (rifts.state().stage == sim::RiftWatch::Stage::Calm) endRefused = false;
        const RiftChoice choice = riftNotice(*simulation, rifts.state(), riftNote, view, view.top + ui(50), endRefused);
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
        active.timeRifts = draft.timeRifts;
        active.ownTrail = draft.ownTrail;
        if (active.autoZoom != draft.autoZoom) {
            active.autoZoom = draft.autoZoom;
            viewer::saveSettings(saved, active);
        }
        active.bounce = draft.bounce;
        if (active.autoplay != draft.autoplay) {
            active.autoplay = draft.autoplay;
            viewer::saveSettings(saved, active);
            if (!active.autoplay && autoplay.on) {
                autoplay.on = false;
                sentMove.reset();
            }
        }
        // Rules of play apply to the running world; nothing of it has to be built again.
        if (active.sim.sameSpot != draft.sim.sameSpot || active.sim.possessReach != draft.sim.possessReach) {
            active.sim.sameSpot = draft.sim.sameSpot;
            active.sim.possessReach = draft.sim.possessReach;
            simulation->setRules(active.sim.sameSpot, active.sim.possessReach);
            rifts.reset();
        }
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
        // Written as soon as it is changed, so that it does not depend on how the run ends. Not
        // while a slider is held.
        if (active != kept && !ImGui::IsAnyItemActive() && viewer::saveSettings(saved, active)) kept = active;
        if (command) simulation->queue(*command);
        if (choice != RiftChoice::None) {
            simulation->dropInput();  // keys pressed while the prompt held the clock
            const bool steppedBack = choice == RiftChoice::TakeBack && rifts.state().walked;
            if (choice == RiftChoice::TakeBack) simulation->takeBack(rifts.state().cause);
            // Taking back a step: stand there, rather than walk on into it again.
            if (steppedBack) simulation->queue(sim::Command::move(0, 0));
            if (choice == RiftChoice::GiveUp) simulation->giveUp();
            if (choice == RiftChoice::Undo) simulation->undoMeddling();
            if (choice == RiftChoice::Keep) simulation->keepConflict();
            if (choice == RiftChoice::Resolve) {
                const sim::RiftWatch::State open = rifts.state();
                if (simulation->startResolving(open.rift, open.cause, open.opened)) {
                    draft.echoPaths = active.echoPaths = true;  // to see the way to get back to
                    if (open.rift.subject < simulation->entities().size()) selected = open.rift.subject;
                }
            }
            forgetLater();
            riftNote.clear();
            paused = true;
            owed = 0;
            // As the Echo the keys speak at once; back as yourself, only a change of them may
            // overwrite the recording.
            if (simulation->resolving() || steppedBack) sentMove.reset();
            else sentMove = move;
            sentStep = step;
        }
        if (options.skipSweep && skips < std::size(viewer::kSkips) &&
            frame >= static_cast<long>(viewer::kSkipFrom + 30 * skips)) {
            seek = viewer::kSkips[skips++];
        }
        const auto wanted = panel.seek ? panel.seek : seek;
        // The timeline touched while the level runs again: back to the playthrough that was finished.
        if (wanted && past && autoplay.on && !progress.won) {
            simulation = std::move(past);
            progress = pastProgress;
            forget();
            rifts.reset();
            autoplay.on = false;
            paused = true;
        }
        if (wanted && *wanted != simulation->tick() && !simulation->resolving()) {
            if (options.skipSweep) skippedAt = SDL_GetTicksNS();
            autoplay.on = false;  // its steps are for the time it was at
            reversing = false;
            againAt = 0;
            rewind = {};
            // Not past a blast that is still waiting its turn.
            simulation->jumpTowards(std::min(*wanted, scenario.nextTick(*simulation) - 1));
            while (simulation->tick() < *wanted) advance();
            progress.won = simulation->play() && simulation->playState().completed;
            owed = 0;
            previous = SDL_GetTicksNS();  // seeking takes time that is not to be caught up
            sentMove = move;  // only a change of keys may overwrite the recording
            sentStep = step;
            timings.worstMs = 0;
        }

        if (asked == PlayChoice::Restart) restartClicked = true;
        std::uint32_t loaded = panel.level;  // a level to load from its start
        // Autoplay off, a click on the map or a step of your own: you stay where you are.
        const bool atEnd = simulation->tick() + 1 >= simulation->loopTicks();
        const bool waiting = active.bounce ? progress.won || atEnd : active.autoplay && progress.won;
        if (againAt != 0 && (!waiting || (clicked && onMap) || move != std::pair{0, 0} || simulation->hasQueuedCommands())) {
            againAt = 0;
            rewind = {};
        }
        // The way back is worked out while waiting to turn, so that the turn does not hitch.
        if (againAt != 0 && active.bounce) simulation->prepareRewind(rewind, 3);
        if (againAt != 0 && SDL_GetTicksNS() >= againAt) {
            againAt = 0;
            if (active.bounce) {
                reversing = true;
                paused = autoplay.on = false;
            } else {
                playAgain = true;
            }
        }
        if (playAgain || (asked == PlayChoice::Restart && progress.won)) {
            loaded = simulation->config().map;
            restartClicked = false;  // loading it restarts it, and autoplays if that is on
        }
        if (asked == PlayChoice::Autoplay) loaded = simulation->config().map;
        for (const sim::Command& c : panel.commands) simulation->queue(c);
        if (asked == PlayChoice::StopAutoplay) {
            autoplay.on = false;
            sentMove.reset();
        }
        if (asked == PlayChoice::Continue) {
            loaded = nextLevel(*simulation);
            chooseMap(draft, *simulation, defaults, loaded);
            panel.apply = true;
        }
        if (asked == PlayChoice::RetryLoop) {
            // This loop again from its start, with what you had already recorded before it.
            simulation->takeBack(1);
            const auto& hints = simulation->play()->hints;
            for (progress.hint = 0; progress.hint < hints.size();) {
                if (hints[progress.hint++].until.kind == sim::Goal::Kind::EchoOn) break;
            }
            forgetLater();
            riftNote.clear();
            sentMove = std::pair{0, 0};
            paused = true;
            owed = 0;
        }
        if (asked == PlayChoice::EndRefused) endRefused = true;
        bool ending = asked == PlayChoice::EndLoop && !simulation->resolving();
        // What was queued while paused goes in first: it may open a rift.
        if (ending && simulation->hasQueuedCommands()) {
            tick();
            riftOpen();
            if (rifts.state().stage != sim::RiftWatch::Stage::Calm) {
                ending = false;
                endRefused = true;
            }
        }
        // Standing there would still change an Echo: play on instead, to stop where it does.
        if (ending && (active.timeRifts || (simulation->play() && simulation->play()->mend)) &&
            simulation->endingWouldRift()) {
            ending = false;
            simulation->queue(sim::Command::move(0, 0, step));
            sentMove = std::pair{0, 0};
            paused = false;
        }
        if (ending) {
            // Stand still, and let the rest of the loop happen: what you did becomes an Echo.
            endLoopHere(step, tick);
            forgetLater();
            sentMove = std::pair{0, 0};
            paused = false;
            owed = 0;
            previous = SDL_GetTicksNS();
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
            if (reset || next.sim.seed != old.sim.seed || next.sim.mapSizeMetres != old.sim.mapSizeMetres ||
                next.sim.map != old.sim.map || next.sim.routine != old.sim.routine ||
                next.sim.events != old.sim.events || next.sim.days != old.sim.days ||
                next.sim.searchesPerTick != old.sim.searchesPerTick) {
                if (!(next.sim == old.sim)) {
                    if (next.sim.map != old.sim.map) {  // another place: seen whole again
                        camera = {};
                        follow = followPlayer = false;
                        selected.reset();
                    }
                    restart(active.sim);
                    restarted = true;
                }
            } else if (!(next.sim == old.sim)) {
                simulation->giveUp();  // another world has no use for a half-redone Echo
                // Only what was edited changes (a scenario keeps its own loop length otherwise).
                sim::SimConfig config = simulation->config();
                if (next.sim.entityCount != old.sim.entityCount) config.entityCount = next.sim.entityCount;
                if (next.sim.loopSeconds != old.sim.loopSeconds) config.loopSeconds = next.sim.loopSeconds;
                auto changed = buildWorld(window, renderer, config, types);
                const std::uint32_t target = viewer::moveRecords(*simulation, *changed);
                simulation = std::move(changed);
                past.reset();
                if (selected && *selected >= simulation->entities().size()) selected.reset();
                list.rows.clear();
                list.stale = true;
                forget();
                while (simulation->tick() < target) advance();
                paused = !active.autoplay;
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
        if (panel.blasts > 0 && !simulation->resolving()) {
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
        if (panel.save && !saving.valid() && !simulation->resolving()) {
            saving = std::async(std::launch::async,
                                [file = sessionFile, data = viewer::capture(*simulation, affected, static_cast<std::uint32_t>(progress.hint))] {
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
                simulation->adoptResolved(std::move(session->resolved));
                past.reset();
                forget();
                if (simulation->adoptSnapshots(std::move(session->snapshots))) {
                    simulation->jumpTowards(session->tick);
                }
                while (simulation->tick() < session->tick) advance();
                rifts.reset();
                readyMade = false;
                if (session->affected.size() == affected.size()) affected = std::move(session->affected);
                sessionNote = simulation->stateChecksum() == session->checksum
                                  ? "Loaded. The replay matches the save."
                                  : "Loaded, but the replay differs from the save.";
                seenLoop = session->loopsCompleted;
                sentMove = std::pair{0, 0};
                // A level is where it was: its step, and stopped if it was finished.
                progress.hint = session->hint;
                progress.won = simulation->play() && simulation->playState().completed;
                paused = !active.autoplay || progress.won;
                owed = 0;
                previous = SDL_GetTicksNS();
            } else {
                sessionNote = "Could not load: " + error + ".";
            }
        }
        if (loaded && !restarted) {
            restart(active.sim);
            restarted = true;
        }
        // Whatever loaded the world again follows the autoplay toggle. Play and the level's own
        // Autoplay button ask for it to run either way.
        if (restarted) {
            autoplay.on = active.autoplay || asked == PlayChoice::Autoplay;
            told = {999, 0, false};
            holdUntil = againAt = 0;
            reversing = false;
            rewind = {};
            paused = !(autoplay.on || playAgain);
        }
        // Anything but autoplay starting over leaves the finished playthrough behind.
        if ((restarted && !playAgain) || panel.scenario) past.reset();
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
                readyMade = true;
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
        if (!skipTimes.empty()) {
            double total = 0;
            for (const double ms : skipTimes) total += ms;
            std::printf("skips %zu  avg skip %.2f ms  worst skip %.2f ms\n", skipTimes.size(),
                        total / static_cast<double>(skipTimes.size()), *std::max_element(skipTimes.begin(), skipTimes.end()));
        }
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
