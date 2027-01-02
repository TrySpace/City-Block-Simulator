// The inside of a building: rooms either side of a corridor that runs in from the door.
// Laid out from the building's footprint alone, so nothing of it needs saving.
#pragma once

#include <span>
#include <cstdint>
#include <vector>

#include "sim/taxonomy.h"
#include "sim/types.h"

namespace sim {

enum class RoomKind : std::uint8_t {
    Reception = 0, Emergency, Ward, IntensiveCare,     // of a hospital or clinic
    LivingRoom, Kitchen, Bedroom, Bathroom,            // of a home
    OpenOffice, ManagerOffice, MeetingRoom,            // of a workplace, with Reception
};
inline constexpr int kRoomKinds = 11;

// One room off the corridor.
struct Chamber {
    RoomKind kind = RoomKind::Reception;
    Vec3i centre;
    std::int32_t halfX = 0, halfY = 0;  // of the floor space to stand in
    Vec3i door;                         // in the wall to the corridor
    Vec3i hall;                         // the middle of the corridor, before the door
};

// Empty chambers: a building that has no rooms (too small, or of a kind without).
struct Interior {
    Vec3i centre;
    bool alongX = false;  // which way the corridor runs
    int side = 1;         // of the entrance: towards +1 or -1 on that axis
    std::int32_t halfLength = 0, halfWidth = 0;
    Vec3i entrance;  // just inside the door
    Vec3i end;       // the far end of the corridor
    std::vector<Chamber> chambers;  // nearest the entrance first

    // The room a point is in; -1 in the corridor or outside.
    int chamberAt(const Vec3i& p) const;
};

inline constexpr std::int32_t kCorridorHalf = 800;  // mm

// The inside of a building of a role whose walls are `halfX` and `halfY` round `centre` and
// which is entered from `door`.
Interior layInterior(Role role, const Vec3i& centre, std::int32_t halfX, std::int32_t halfY, const Vec3i& door);

// A room of a kind, chosen by `choice` among several; any room if there is none of it. -1 if
// there are no rooms.
int chamberFor(const Interior&, RoomKind wanted, std::uint64_t choice);

// The way between two points of one building: out of a room by its door, along the corridor
// and in by the other door. Ends at `to`.
std::vector<Vec3i> wayInside(const Interior&, const Vec3i& from, const Vec3i& to);

// The inside of a place, or null where it has no rooms of its own (or there is no such place).
inline const Interior* interiorAt(std::span<const Interior> interiors, int place) {
    if (place < 0 || static_cast<std::size_t>(place) >= interiors.size()) return nullptr;
    const Interior& inside = interiors[static_cast<std::size_t>(place)];
    return inside.chambers.empty() ? nullptr : &inside;
}

}  // namespace sim
