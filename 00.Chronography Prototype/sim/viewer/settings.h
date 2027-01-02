// Viewer settings, how they are stored, and the crash marker.
#pragma once

#include <filesystem>

#include "sim/types.h"

namespace viewer {

enum Section { kPerformance, kVisuals, kWorld, kTemplates, kSession, kControls, kInspect, kEvents };
inline constexpr int kDefaultSections = 1 << kPerformance | 1 << kWorld | 1 << kTemplates | 1 << kInspect | 1 << kEvents;

// The nearest playback speed there is.
inline float playbackSpeed(float wanted) {
    if (wanted < 0.75f) return 0.5f;
    return static_cast<float>(static_cast<int>((wanted < 32 ? wanted : 32) + 0.5f));
}

// The speeds the keys step through.
inline float nextSpeed(float speed, int step) {
    constexpr float kSpeeds[] = {0.5f, 1, 2, 4, 8, 16, 32};
    if (step > 0) {
        for (const float s : kSpeeds) {
            if (s > speed) return s;
        }
        return kSpeeds[6];
    }
    for (int i = 6; i >= 0; --i) {
        if (kSpeeds[i] < speed) return kSpeeds[i];
    }
    return kSpeeds[0];
}

struct Settings {
    sim::SimConfig sim{.events = 1};  // in the game things happen; tests ask for it
    int dotRadiusPixels = 3;  // 1..12
    bool vsync = true;
    bool swapMouse = false;  // right drags the map, the middle button makes explosions
    int uiScale = 100;  // of the interface, percent, on top of the monitor's own scale
    int playerSpeed = 40;  // tenths of a metre per second, 10..150
    bool timeRifts = true;  // say when what you do changes something for an Echo
    bool ownTrail = true;   // draw where your present self has been this loop
    bool autoZoom = false;  // selecting or following someone also zooms in on them
    bool bounce = false;    // at the end of the loop, or of a level, play back to the start and again
    bool autoplay = true;   // a world that is loaded (again) runs on, a level playing itself
    float speed = 1;  // of playback: 0.5 (slow motion), or a whole number up to 32
    bool echoPaths = false;  // draw where every Echo walks
    bool allPaths = false;   // draw every NPC's planned route
    bool creaturePaths = false;
    bool movingPaths = false;  // of moving objects
    bool fadeOthers = true;  // fade what no player has affected, once something is
    int pathWidth = 3;       // of planned routes, pixels, 1..8
    int echoPathWidth = 3;   // of Echo paths, pixels, 1..8
    int focusDotSize = 6;    // radius of the focused entity's dot, pixels, 1..16
    int focusPathWidth = 5;  // of its path, pixels, 1..12
    bool comingNext = true;    // of a selected place: paint who gets there next
    bool comingLater = false;  // and who gets there after somewhere else
    bool mapIcons = true;          // symbols instead of dots when zoomed in
    bool relatedBuildings = true;  // of the followed one: mark where they live, work and study
    int iconShrink = 32;      // percent: how much slower than the map symbols and dots grow when zooming in
    bool wholePaths = false;  // paths to their end, not only as far as they have been walked
    bool relatedLines = false;     // and draw labelled lines to those
    bool hideEmpty = true;         // legend rows that stand for nothing are left out
    bool pathHover = true;         // the pointer on a drawn path picks out whose it is
    // Whoever stands out (followed, pointed at, a small pick) has its path drawn to the end.
    bool highlightWhole = true;
    // Which sections of the right panel are open: a bit each, in the order of Section.
    int openSections = kDefaultSections;
    friend bool operator==(const Settings&, const Settings&) = default;
};

// Reads a settings file on top of `fallback`. A missing or broken file, or a missing or
// wrongly typed value, keeps the fallback value. Results are forced into allowed ranges.
Settings loadSettings(const std::filesystem::path& file, const Settings& fallback = {});

// Writes the settings as JSON. Returns false if the file could not be written.
bool saveSettings(const std::filesystem::path& file, const Settings& settings);

// A file that exists while the app runs. If it is already there at start, the previous
// run did not end cleanly (crash, kill or hang), and the caller should use defaults.
class RunMarker {
public:
    explicit RunMarker(std::filesystem::path file);
    bool previousRunCrashed() const { return crashed_; }
    // Call only on a normal exit. There is deliberately no destructor that does this.
    void markCleanExit();

private:
    std::filesystem::path file_;
    bool crashed_ = false;
};

// The start-up rule: the saved settings, or after a crash the defaults with only the saved
// path checkboxes (and the saved file is overwritten with that).
Settings startupSettings(const std::filesystem::path& saved, const Settings& defaults, bool previousRunCrashed);

}  // namespace viewer
