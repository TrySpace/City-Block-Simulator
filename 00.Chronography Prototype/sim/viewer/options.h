#pragma once

// What can be asked of the viewer on the command line.
// Part of the viewer, which is built as one file: main.cpp includes the last of these parts,
// and each part the one before it.
#include "style.h"

namespace {

struct Options {
    fs::path settingsDir;
    fs::path screenshot;
    long frames = 0;
    std::optional<std::size_t> select;
    int demo = 0;
    bool autoplay = false;  // play the level by itself, as its button does
    bool mapOnly = false, offScreen = false, paced = false;  // benchmark windows
    bool fixedStep = false;
    std::optional<std::size_t> hover;
    float displayScale = 0;  // of the monitor, for screenshots; 0: ask it
    std::optional<SDL_FPoint> pointer;  // stands in for the mouse, for screenshots
    float zoom = 1;
    int floor = 0;  // the floor looked at, for screenshots
    std::optional<int> site;   // a building to select, for screenshots
    std::string group;         // a type to pick in the legend
    std::string clicks;        // "x,y;x,y": left clicks at these pixels, one every 20 frames from frame 40
    bool debugTab = false;     // keep the panel at the top whatever is selected
    bool hoverList = false;    // as if the first list of entities were hovered
    bool legendEnd = false;    // the legend scrolled to its end
    int event = -1;            // an event picked in the list
    int hoverEvent = -1;       // as if its mark on the timeline were hovered
    bool happened = false;     // everything so far highlighted
    int hoverStop = -1;        // an itinerary row to hover
    bool follow = false;       // the camera stays on the followed one
    bool followPlayer = false;  // the camera stays on you
    int followEcho = 0;         // the Echo followed, by its number; 0 for none
    bool zoomSweep = false;     // the wheel turns by itself, in and out, to time it
    bool skipSweep = false;     // the timeline is clicked by itself, here and there, to time it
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
        else if (key == "--autoplay") options.autoplay = std::strtol(argv[i + 1], nullptr, 10) != 0;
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
        else if (key == "--zoom-sweep") options.zoomSweep = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--skip-sweep") options.skipSweep = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--follow-echo") options.followEcho = static_cast<int>(std::strtol(argv[i + 1], nullptr, 10));
        else if (key == "--follow-player") options.followPlayer = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--follow") options.follow = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--happened") options.happened = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--hover-list") options.hoverList = std::strtol(argv[i + 1], nullptr, 10) != 0;
        else if (key == "--click") options.clicks = argv[i + 1];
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

}  // namespace
