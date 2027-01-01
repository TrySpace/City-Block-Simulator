#include "sim/player.h"

#include <algorithm>

namespace sim {

Vec3i spawnPoint(const SimConfig& config) {
    return {config.mapSizeMetres * 500, config.mapSizeMetres * 500, 0};
}

void steer(Avatar& avatar, const Command& command) {
    avatar.moveX = command.moveX;
    avatar.moveY = command.moveY;
    avatar.speed = static_cast<std::uint16_t>(
        command.a <= 0 ? kPlayerStep : std::min(command.a, kMaxPlayerStep));
}

void walk(const SimConfig& config, Avatar& avatar) {
    // Diagonally each axis gets 0.707 of the speed, so it is no faster.
    const bool diagonal = avatar.moveX != 0 && avatar.moveY != 0;
    const std::int32_t step = diagonal ? avatar.speed * 707 / 1000 : avatar.speed;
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
            if (command.type == CommandType::Move) steer(avatar, command);
        }
        walk(config, avatar);
    }
    return avatar.position;
}

}  // namespace sim
