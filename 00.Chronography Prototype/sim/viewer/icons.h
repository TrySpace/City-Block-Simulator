// Fonts, and the symbol each type is drawn with when the map is zoomed in.
#pragma once

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <SDL3/SDL_stdinc.h>
#include <imgui.h>
#include <nlohmann/json.hpp>

#include "sim/taxonomy.h"

namespace viewer {

// Null where Windows has no such font: ImGui then keeps its own at the size asked for.
struct Fonts {
    ImFont* text = nullptr;
    ImFont* bold = nullptr;
    ImFont* symbols = nullptr;  // null: no symbols, dots everywhere
};

// Call once, after the ImGui context is made. The symbols come from the system's own fonts, in
// one colour, so that they can take a type's colour.
inline Fonts loadFonts() {
    Fonts fonts;
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->AddFontDefaultBitmap();  // the first is what everything uses unless told otherwise
    const char* windows = SDL_getenv("SystemRoot");
    const std::filesystem::path folder = std::filesystem::path(windows ? windows : "C:\\Windows") / "Fonts";
    const auto add = [&](const char* name, const ImFontConfig* config = nullptr) -> ImFont* {
        const std::filesystem::path file = folder / name;
        std::error_code error;
        if (!std::filesystem::exists(file, error)) return nullptr;
        return io.Fonts->AddFontFromFileTTF(file.string().c_str(), 16.0f, config);
    };
    fonts.text = add("segoeui.ttf");
    fonts.bold = add("segoeuib.ttf");
    fonts.symbols = add("seguisym.ttf");
    // The emoji font fills in what the symbol font lacks.
    ImFontConfig merge;
    merge.MergeMode = fonts.symbols != nullptr;
    ImFont* emoji = add("seguiemj.ttf", &merge);
    if (!fonts.symbols) fonts.symbols = emoji;
    return fonts;
}

// The symbol of every type, by type number; empty for none. A type takes its parent's.
inline std::vector<std::string> loadIcons(const std::filesystem::path& file, const sim::Taxonomy& types) {
    std::vector<std::string> icons(types.size());
    std::ifstream in(file, std::ios::binary);
    const auto json = in ? nlohmann::json::parse(in, nullptr, false) : nlohmann::json();
    if (!json.is_object() || !json.contains("icons") || !json["icons"].is_object()) return icons;
    // Parents come before their children.
    for (std::size_t t = 0; t < types.size(); ++t) {
        const sim::TypeInfo& type = types[static_cast<std::uint8_t>(t)];
        const auto own = json["icons"].find(type.id);
        if (own != json["icons"].end() && own->is_string()) icons[t] = own->get<std::string>();
        else if (type.parent != sim::kNoType) icons[t] = icons[type.parent];
    }
    return icons;
}

}  // namespace viewer
