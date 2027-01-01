#include "sim/interiors.h"

#include <algorithm>
#include <cstdlib>
#include <initializer_list>

namespace sim {

namespace {

constexpr std::int32_t kLeast = 1'800;      // half a building, to have rooms at all
constexpr std::int32_t kRoomLength = 3'000;  // along the corridor, about
constexpr std::int32_t kWallGap = 200;      // kept free inside each room

// The kinds of room of a role, in the order they are given out from the entrance on; the
// last is repeated.
std::initializer_list<RoomKind> kindsOf(Role role) {
    using K = RoomKind;
    static constexpr auto hospital = {K::Reception, K::Emergency, K::Ward, K::IntensiveCare, K::Ward};
    static constexpr auto home = {K::LivingRoom, K::Kitchen, K::Bedroom, K::Bathroom, K::Bedroom};
    static constexpr auto work = {K::Reception, K::OpenOffice, K::ManagerOffice, K::MeetingRoom, K::OpenOffice};
    switch (role) {
        case Role::Hospital:
        case Role::Clinic: return hospital;
        case Role::Home: return home;
        case Role::Work: return work;
        default: return {};
    }
}

// A point `along` the corridor from the entrance end and `across` from its middle.
Vec3i at(const Interior& in, std::int32_t along, std::int32_t across) {
    const std::int32_t u = in.side * (in.halfLength - along);
    return in.alongX ? Vec3i{in.centre.x + u, in.centre.y + across, in.centre.z}
                     : Vec3i{in.centre.x + across, in.centre.y + u, in.centre.z};
}

}  // namespace

int Interior::chamberAt(const Vec3i& p) const {
    if (chambers.empty() || p.z != centre.z) return -1;
    const std::int32_t u = halfLength - side * (alongX ? p.x - centre.x : p.y - centre.y);
    const std::int32_t v = alongX ? p.y - centre.y : p.x - centre.x;
    if (u < 0 || u > 2 * halfLength || std::abs(v) <= kCorridorHalf || std::abs(v) > halfWidth) return -1;
    const int perSide = static_cast<int>(chambers.size() / 2);
    const int slot = std::min(perSide - 1, static_cast<int>(static_cast<std::int64_t>(u) * perSide / (2 * halfLength)));
    return slot * 2 + (v < 0 ? 0 : 1);
}

Interior layInterior(Role role, const Vec3i& centre, std::int32_t halfX, std::int32_t halfY, const Vec3i& door) {
    Interior in;
    const auto kinds = kindsOf(role);
    if (kinds.size() == 0 || halfX < kLeast || halfY < kLeast) return in;
    const std::int64_t dx = door.x - centre.x, dy = door.y - centre.y;
    // The corridor runs in from the wall the door is at.
    in.centre = centre;
    in.alongX = std::abs(dx) * halfY > std::abs(dy) * halfX;
    in.side = (in.alongX ? dx : dy) < 0 ? -1 : 1;
    in.halfLength = in.alongX ? halfX : halfY;
    in.halfWidth = in.alongX ? halfY : halfX;
    in.entrance = at(in, 200, 0);
    in.end = at(in, 2 * in.halfLength - 200, 0);

    const int perSide = std::clamp(2 * in.halfLength / kRoomLength, 2, 4);
    const std::int32_t length = 2 * in.halfLength / perSide;
    const std::int32_t depth = in.halfWidth - kCorridorHalf;
    const std::int32_t halfAlong = std::max(0, length / 2 - kWallGap), halfAcross = std::max(0, depth / 2 - kWallGap);
    for (int n = 0; n < perSide * 2; ++n) {
        const int sign = n % 2 == 0 ? -1 : 1;
        const std::int32_t along = (n / 2) * length + length / 2;
        Chamber room;
        room.kind = *(kinds.begin() + std::min<std::size_t>(static_cast<std::size_t>(n), kinds.size() - 1));
        room.centre = at(in, along, sign * (kCorridorHalf + depth / 2));
        room.halfX = in.alongX ? halfAlong : halfAcross;
        room.halfY = in.alongX ? halfAcross : halfAlong;
        room.door = at(in, along, sign * kCorridorHalf);
        room.hall = at(in, along, 0);
        in.chambers.push_back(room);
    }
    return in;
}

int chamberFor(const Interior& in, RoomKind wanted, std::uint64_t choice) {
    if (in.chambers.empty()) return -1;
    std::uint64_t count = 0;
    for (const Chamber& room : in.chambers) count += room.kind == wanted;
    if (count == 0) return static_cast<int>(choice % in.chambers.size());
    std::uint64_t left = choice % count;
    for (std::size_t n = 0; n < in.chambers.size(); ++n) {
        if (in.chambers[n].kind == wanted && left-- == 0) return static_cast<int>(n);
    }
    return 0;
}

std::vector<Vec3i> wayInside(const Interior& in, const Vec3i& from, const Vec3i& to) {
    const int a = in.chamberAt(from), b = in.chamberAt(to);
    std::vector<Vec3i> way;
    if (a != b || in.chambers.empty()) {
        if (a >= 0) {
            const Chamber& room = in.chambers[static_cast<std::size_t>(a)];
            way.push_back(room.door);
            way.push_back(room.hall);
        }
        if (b >= 0) {
            const Chamber& room = in.chambers[static_cast<std::size_t>(b)];
            way.push_back(room.hall);
            way.push_back(room.door);
        }
    }
    way.push_back(to);
    return way;
}

}  // namespace sim
