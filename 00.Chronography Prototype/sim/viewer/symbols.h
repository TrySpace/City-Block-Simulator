// Line patterns drawn around entities to show their status. Each is a list of line
// segments around the origin in units of the ring radius, so the map (SDL) and the
// legend (ImGui) draw exactly the same shapes.
#pragma once

#include <cmath>
#include <vector>

namespace viewer {

struct Segment {
    float x1, y1, x2, y2;
};
using Pattern = std::vector<Segment>;

// Arcs of a circle: `count` pieces spread evenly, each covering `part` of its share.
inline void addArcs(Pattern& out, float radius, int count, float part) {
    constexpr float kTurn = 6.2831853f;
    for (int i = 0; i < count; ++i) {
        const float start = kTurn * static_cast<float>(i) / static_cast<float>(count);
        const float sweep = kTurn * part / static_cast<float>(count);
        const int steps = 1 + static_cast<int>(sweep * 3);
        for (int s = 0; s < steps; ++s) {
            const float a = start + sweep * static_cast<float>(s) / static_cast<float>(steps);
            const float b = start + sweep * static_cast<float>(s + 1) / static_cast<float>(steps);
            out.push_back({radius * std::cos(a), radius * std::sin(a), radius * std::cos(b), radius * std::sin(b)});
        }
    }
}

inline Pattern solidRing() { Pattern p; addArcs(p, 1.0f, 1, 1.0f); return p; }
inline Pattern dashedRing() { Pattern p; addArcs(p, 1.0f, 6, 0.55f); return p; }
inline Pattern dottedRing() { Pattern p; addArcs(p, 1.0f, 10, 0.15f); return p; }
inline Pattern threeArcs() { Pattern p; addArcs(p, 1.0f, 3, 0.75f); return p; }
inline Pattern doubleRing() { Pattern p; addArcs(p, 1.0f, 1, 1.0f); addArcs(p, 1.4f, 1, 1.0f); return p; }

// Short lines pointing outwards.
inline Pattern spikes() {
    Pattern p;
    for (int i = 0; i < 8; ++i) {
        const float a = 6.2831853f * static_cast<float>(i) / 8;
        p.push_back({0.8f * std::cos(a), 0.8f * std::sin(a), 1.5f * std::cos(a), 1.5f * std::sin(a)});
    }
    return p;
}

inline Pattern square() { return {{-1, -1, 1, -1}, {1, -1, 1, 1}, {1, 1, -1, 1}, {-1, 1, -1, -1}}; }
inline Pattern diamond() { return {{0, -1.4f, 1.4f, 0}, {1.4f, 0, 0, 1.4f}, {0, 1.4f, -1.4f, 0}, {-1.4f, 0, 0, -1.4f}}; }
inline Pattern triangle() { return {{0, -1.5f, 1.3f, 0.75f}, {1.3f, 0.75f, -1.3f, 0.75f}, {-1.3f, 0.75f, 0, -1.5f}}; }
// Marks drawn over the dot for health.
inline Pattern plusMark() { return {{-0.7f, 0, 0.7f, 0}, {0, -0.7f, 0, 0.7f}}; }
inline Pattern crossMark() { return {{-0.8f, -0.8f, 0.8f, 0.8f}, {-0.8f, 0.8f, 0.8f, -0.8f}}; }

}  // namespace viewer
