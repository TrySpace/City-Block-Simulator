// Route generation, route sampling and integer geometry.
#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "sim/interiors.h"
#include "sim/nav.h"
#include "sim/taxonomy.h"
#include "sim/types.h"

namespace sim {

// The inside of a place, where those visiting it stay.
struct Room {
    Vec3i door;      // the spot outside that leads in
    Vec3i centre;
    std::int32_t halfX = 0, halfY = 0;
    bool walled = false;  // solid on the map: the only way in and out is by the door
};

// What routes are planned against: the places, and on a predefined map the ground.
struct Ground {
    std::span<const Place> places;
    Nav* nav = nullptr;               // null on open ground
    std::span<const int> anchors;     // per place, its anchor in the nav
    std::span<const int> homes;       // anchors people live at
    std::span<const std::uint32_t> residents;  // per home, how many live there
    std::span<const int> sights;      // anchors worth strolling to
    std::span<const Room> rooms;      // per place; empty if nobody goes inside (the stress routine)
    std::span<const Interior> interiors;  // per place, beside rooms
    bool evening = false;             // the day begins in the afternoon
};

// The way from one point to another, round things and in and out of buildings by their
// doors, with the corners rounded off. `anchor` is the nav's field for `to`, or -1.
std::vector<Vec3i> wayOnGround(const Ground& ground, const Vec3i& from, const Vec3i& to, int anchor = -1);

// Points along a way, with the corners rounded off.
std::vector<Vec3i> smoothed(const Vec3i& from, std::vector<Vec3i> way, const Nav* nav);

// What is settled about an entity before its route: its type and what picks its regular places.
struct Identity {
    std::uint8_t type = 0;
    std::uint64_t habit = 0;
};
Identity identityOf(const SimConfig& config, const Taxonomy& types, std::uint32_t id);

// What a level has written out about one entity, in the world's own terms.
struct Script {
    std::uint8_t type = 0;
    std::optional<Vec3i> at;
    int home = -1, work = -1, school = -1;  // indices into places
    struct Step {
        std::uint16_t leave = 0;  // thousandths of the loop
        int place = -1;           // -1: home
    };
    std::vector<Step> day;
    std::vector<std::vector<Step>> later;  // the second and third day, where written
};

// Appends the planned route of entity `id` to `out` and returns its type. `activity` gets one
// entry per waypoint: what the entity is about from there to the next one.
// The route starts at tick 0, ends at tick loopSeconds * days * kTicksPerSecond on the same
// position (so the loop closes without a jump), and has strictly increasing ticks.
// It depends only on the seed, map, loop length and id, not on how many entities exist.
std::uint8_t appendRoute(const SimConfig& config, const Taxonomy& types, const Ground& ground,
                         std::uint32_t id, std::vector<Waypoint>& out, std::vector<Activity>& activity,
                         const Job* job = nullptr, const Script* script = nullptr);

// Which of the places with a role a choice number stands for, or -1 if there are none. With
// an entity's habit this is where it always works or studies.
int placeWithRole(std::span<const Place> places, const Taxonomy& types, Role role, std::uint64_t choice);

// Index of the waypoint that starts the segment containing `tick` (binary search).
// `route` must be a complete route with at least two waypoints.
std::uint32_t segmentAt(std::span<const Waypoint> route, std::uint32_t tick);

// Integer square root, rounded down.
std::uint64_t isqrt(std::uint64_t value);

// Straight-line distance in millimetres on the map plane, rounded down.
std::int64_t distance(const Vec3i& a, const Vec3i& b);
// Whether a point is on the same floor as another and no further from it than `reach`.
bool withinReach(const Vec3i& p, const Vec3i& centre, std::int64_t reach);
// The length of a way that starts at `from` and goes through each point in turn.
std::int64_t lengthOf(const Vec3i& from, const std::vector<Vec3i>& way);

// Position on the straight line from `from` to `to` at `tick`, in integer maths.
// `tick` must lie within [from.tick, to.tick] and from.tick < to.tick.
inline Vec3i tween(const Waypoint& from, const Waypoint& to, std::uint32_t tick) {
    const std::int64_t done = tick - from.tick;
    const std::int64_t total = to.tick - from.tick;
    const auto axis = [&](std::int32_t a, std::int32_t b) {
        return static_cast<std::int32_t>(a + (static_cast<std::int64_t>(b) - a) * done / total);
    };
    return {axis(from.position.x, to.position.x), axis(from.position.y, to.position.y),
            axis(from.position.z, to.position.z)};
}

// Where a motion has got to on a tick: part of the way, or at its end.
inline Vec3i alongMotion(const Motion& motion, std::uint32_t tick) {
    return tick < motion.to.tick ? tween(motion.from, motion.to, tick) : motion.to.position;
}

}  // namespace sim
