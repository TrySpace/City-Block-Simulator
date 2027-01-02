// Possession: being in someone, moving them, and leaving them to find their day again.
#include <algorithm>

#include "sim/simulation.h"

namespace sim {
namespace {

constexpr std::uint32_t kConfusedTicks = 3 * 30;

}  // namespace

ActionResult Simulation::possess(Avatar& avatar, std::uint32_t id) {
    ActionResult result;
    if (id >= entities_.size()) return result;
    const Entity& entity = entities_[id];
    result.condition = static_cast<std::uint8_t>(entity.condition);
    result.at = positions_[id];
    const bool free = entity.state != EntityState::Possessed && entity.state != EntityState::Held &&
                      entity.state != EntityState::Knocked && entity.condition != Condition::Dead;
    const bool close = floorOf(positions_[id]) == floorOf(avatar.position) &&
                       distance(positions_[id], {avatar.position.x, avatar.position.y, positions_[id].z}) <= config_.possessReach;
    if (!(*types_)[entity.type].possessable || !free || !close) return result;
    leaveBody(avatar);
    halt(id, EntityState::Possessed, 0);
    avatar.body = id;
    avatar.position = positions_[id];
    result.done = true;
    return result;
}

bool Simulation::leaveBody(Avatar& avatar) {
    if (avatar.body == kNoBody) return false;
    const std::size_t id = avatar.body;
    avatar.body = kNoBody;
    avatar.position.z = 0;
    if (entities_[id].state != EntityState::Possessed) return false;
    halt(id, EntityState::Confused, kConfusedTicks);
    return true;
}

// A body walks its own way: at its own pace, and not through anything solid.
void Simulation::walkBody(Avatar& avatar) {
    const std::size_t id = avatar.body;
    // Something else has happened to it, such as a blast: you are out.
    if (entities_[id].state != EntityState::Possessed) {
        avatar.body = kNoBody;
        avatar.position.z = 0;
        return;
    }
    const TypeInfo& type = (*types_)[entities_[id].type];
    const std::int32_t pace = type.fastest ? (type.slowest + type.fastest) / 2 : type.catchUp * 2 / 3;
    Avatar step = avatar;
    step.speed = static_cast<std::uint16_t>(std::max(1, avatar.sprint ? std::max(type.catchUp, type.fastest) : pace));
    walk(config_, step);
    // A house is solid to the way-finding, but people are in and out of it all day.
    const auto building = [&](const Vec3i& p) {
        return std::any_of(rooms_.begin(), rooms_.end(), [&](const Room& room) {
            constexpr std::int32_t kShell = 1'500;  // from a room's edge to its outer side
            return room.walled && floorOf(room.centre) == floorOf(p) &&
                   std::abs(p.x - room.centre.x) <= room.halfX + kShell &&
                   std::abs(p.y - room.centre.y) <= room.halfY + kShell;
        });
    };
    const auto free = [&](const Vec3i& p) {
        const bool solid = nav_ && nav_->blocked(p) && !building(p) && !nav_->blocked(avatar.position);
        return !solid && !(!obstacles_.empty() && obstructed(p) && !obstructed(avatar.position));
    };
    // Against a wall, whichever way along it is open.
    const Vec3i both = step.position;
    const Vec3i alongX{both.x, avatar.position.y, both.z}, alongY{avatar.position.x, both.y, both.z};
    if (free(both)) avatar.position = both;
    else if (free(alongX)) avatar.position = alongX;
    else if (free(alongY)) avatar.position = alongY;
    positions_[id] = avatar.position;
    motions_[id] = {{tick_, avatar.position}, {tick_, avatar.position}};
}

}  // namespace sim
