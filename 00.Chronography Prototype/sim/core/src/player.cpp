#include "sim/player.h"

#include <algorithm>

namespace sim {

Vec3i spawnPoint(const SimConfig& config) {
    return {config.mapSizeMetres * 500, config.mapSizeMetres * 500, 0};
}

void walk(const SimConfig& config, Avatar& avatar) {
    const std::int32_t step = avatar.moveX != 0 && avatar.moveY != 0 ? kPlayerDiagonalStep : kPlayerStep;
    const std::int32_t edge = config.mapSizeMetres * 1000;
    avatar.position.x = std::clamp(avatar.position.x + avatar.moveX * step, 0, edge);
    avatar.position.y = std::clamp(avatar.position.y + avatar.moveY * step, 0, edge);
}

Vec3i avatarPositionAt(const SimConfig& config, const Track& track, std::uint32_t tick) {
    Avatar avatar{spawnPoint(config)};
    std::size_t next = 0;
    for (std::uint32_t t = 1; t <= tick; ++t) {
        for (; next < track.commands.size() && track.commands[next].tick <= t; ++next) {
            const Command& command = track.commands[next];
            if (command.type == CommandType::Move) {
                avatar.moveX = command.moveX;
                avatar.moveY = command.moveY;
            }
        }
        walk(config, avatar);
    }
    return avatar.position;
}

}  // namespace sim
