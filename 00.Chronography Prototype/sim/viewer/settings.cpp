#include "settings.h"

#include <algorithm>
#include <fstream>
#include <system_error>

#include <nlohmann/json.hpp>

#include "sim/map.h"

namespace viewer {
namespace {

// Reads a whole number if present, limited to [low, high].
template <typename T>
void readNumber(const nlohmann::json& json, const char* key, T& value, T low, T high) {
    const auto found = json.find(key);
    if (found == json.end() || !found->is_number_integer()) return;
    if (found->is_number_unsigned()) {
        const auto number = found->template get<std::uint64_t>();
        value = number > static_cast<std::uint64_t>(high) ? high : std::max(low, static_cast<T>(number));
    } else {
        const auto number = found->template get<std::int64_t>();
        value = number < 0 ? low : std::clamp(static_cast<T>(number), low, high);
    }
}

}  // namespace

Settings loadSettings(const std::filesystem::path& file, const Settings& fallback) {
    Settings settings = fallback;
    std::ifstream stream(file);
    if (!stream) return settings;
    const auto json = nlohmann::json::parse(stream, nullptr, /*allow_exceptions=*/false);
    if (!json.is_object()) return settings;

    readNumber(json, "entityCount", settings.sim.entityCount, sim::kMinEntities, sim::kMaxEntities);
    readNumber(json, "loopSeconds", settings.sim.loopSeconds, sim::kMinLoopSeconds, sim::kMaxLoopSeconds);
    readNumber(json, "days", settings.sim.days, 1u, sim::kMaxDays);
    readNumber(json, "searchesPerTick", settings.sim.searchesPerTick, 1u, sim::kMaxSearchesPerTick);
    readNumber(json, "sameSpot", settings.sim.sameSpot, sim::kMinSameSpot, sim::kMaxSameSpot);
    readNumber(json, "possessReach", settings.sim.possessReach, sim::kMinPossessReach, sim::kMaxPossessReach);
    readNumber(json, "symbolShrink", settings.iconShrink, 0, 60);
    readNumber<std::uint64_t>(json, "seed", settings.sim.seed, 0, UINT64_MAX);
    readNumber(json, "mapSizeMetres", settings.sim.mapSizeMetres, sim::kMinMapMetres, sim::kMaxMapMetres);
    readNumber<std::uint32_t>(json, "map", settings.sim.map, 0, sim::kRandomMap);
    readNumber<std::uint32_t>(json, "routine", settings.sim.routine, 0, sim::kStressRoutine);
    readNumber<std::uint32_t>(json, "events", settings.sim.events, 0, 1);
    readNumber(json, "openSections", settings.openSections, 0, 0xFFFF);
    readNumber(json, "dotRadiusPixels", settings.dotRadiusPixels, 1, 12);
    if (const auto found = json.find("speed"); found != json.end() && found->is_number()) {
        settings.speed = playbackSpeed(found->get<float>());
    }
    readNumber(json, "playerSpeed", settings.playerSpeed, 10, 150);
    const auto readFlag = [&](const char* key, bool& value) {
        if (const auto found = json.find(key); found != json.end() && found->is_boolean()) value = found->get<bool>();
    };
    readFlag("vsync", settings.vsync);
    readFlag("swapMouse", settings.swapMouse);
    readFlag("echoPaths", settings.echoPaths);
    readFlag("allPaths", settings.allPaths);
    readFlag("creaturePaths", settings.creaturePaths);
    readFlag("movingPaths", settings.movingPaths);
    readFlag("fadeOthers", settings.fadeOthers);
    readNumber(json, "pathWidth", settings.pathWidth, 1, 8);
    readNumber(json, "echoPathWidth", settings.echoPathWidth, 1, 8);
    readNumber(json, "uiScale", settings.uiScale, 75, 200);
    readNumber(json, "focusDotSize", settings.focusDotSize, 1, 16);
    readNumber(json, "focusPathWidth", settings.focusPathWidth, 1, 12);
    readFlag("comingNext", settings.comingNext);
    readFlag("mapIcons", settings.mapIcons);
    readFlag("relatedBuildings", settings.relatedBuildings);
    readFlag("relatedLines", settings.relatedLines);
    readFlag("hideEmpty", settings.hideEmpty);
    readFlag("pathHover", settings.pathHover);
    readFlag("highlightWhole", settings.highlightWhole);
    readFlag("timeRifts", settings.timeRifts);
    readFlag("ownTrail", settings.ownTrail);
    readFlag("autoplay", settings.autoplay);
    readFlag("bounce", settings.bounce);
    readFlag("autoZoom", settings.autoZoom);
    readFlag("wholePaths", settings.wholePaths);
    readFlag("comingLater", settings.comingLater);
    return settings;
}

bool saveSettings(const std::filesystem::path& file, const Settings& settings) {
    const nlohmann::ordered_json json = {
        {"entityCount", settings.sim.entityCount}, {"loopSeconds", settings.sim.loopSeconds},
        {"days", settings.sim.days}, {"searchesPerTick", settings.sim.searchesPerTick}, {"symbolShrink", settings.iconShrink},
        {"seed", settings.sim.seed},               {"mapSizeMetres", settings.sim.mapSizeMetres},
        {"map", settings.sim.map},               {"routine", settings.sim.routine},      {"events", settings.sim.events},
        {"openSections", settings.openSections},
        {"dotRadiusPixels", settings.dotRadiusPixels}, {"vsync", settings.vsync}, {"swapMouse", settings.swapMouse}, {"speed", settings.speed}, {"playerSpeed", settings.playerSpeed},
        {"echoPaths", settings.echoPaths},          {"allPaths", settings.allPaths},
        {"creaturePaths", settings.creaturePaths},  {"movingPaths", settings.movingPaths},
        {"fadeOthers", settings.fadeOthers},        {"pathWidth", settings.pathWidth},
        {"echoPathWidth", settings.echoPathWidth}, {"uiScale", settings.uiScale},
        {"focusDotSize", settings.focusDotSize}, {"focusPathWidth", settings.focusPathWidth},
        {"comingNext", settings.comingNext},           {"comingLater", settings.comingLater},
        {"mapIcons", settings.mapIcons},               {"relatedBuildings", settings.relatedBuildings},
        {"relatedLines", settings.relatedLines}, {"hideEmpty", settings.hideEmpty}, {"pathHover", settings.pathHover}, {"highlightWhole", settings.highlightWhole},
        {"wholePaths", settings.wholePaths},
        {"timeRifts", settings.timeRifts}, {"ownTrail", settings.ownTrail}, {"autoplay", settings.autoplay}, {"bounce", settings.bounce},
        {"autoZoom", settings.autoZoom},
        {"sameSpot", settings.sim.sameSpot},        {"possessReach", settings.sim.possessReach}};

    // Write beside the target, then swap in, so a crash cannot leave half a file.
    std::filesystem::path temporary = file;
    temporary += ".tmp";
    {
        std::ofstream stream(temporary);
        if (!(stream << json.dump(2) << '\n')) return false;
    }
    std::error_code error;
    std::filesystem::rename(temporary, file, error);
    return !error;
}

RunMarker::RunMarker(std::filesystem::path file) : file_(std::move(file)) {
    std::error_code error;
    crashed_ = std::filesystem::exists(file_, error);
    std::ofstream(file_) << "running\n";
}

void RunMarker::markCleanExit() {
    std::error_code error;
    std::filesystem::remove(file_, error);
}

Settings startupSettings(const std::filesystem::path& saved, const Settings& defaults, bool previousRunCrashed) {
    if (!previousRunCrashed) return loadSettings(saved, defaults);
    // Which paths are drawn is kept: it does no harm, and a run that was only closed the hard
    // way should not lose it.
    const Settings last = loadSettings(saved, defaults);
    Settings settings = defaults;
    for (const auto flag : {&Settings::allPaths, &Settings::creaturePaths, &Settings::movingPaths, &Settings::ownTrail,
                            &Settings::echoPaths, &Settings::wholePaths}) {
        settings.*flag = last.*flag;
    }
    saveSettings(saved, settings);
    return settings;
}

}  // namespace viewer
