#include "sim/player.h"

#include <algorithm>

namespace sim {

Vec3i spawnPoint(const SimConfig& config) {
    if (config.startX >= 0) return {config.startX, config.startY, 0};
    return {config.mapSizeMetres * 500, config.mapSizeMetres * 500, 0};
}

void steer(Avatar& avatar, const Command& command) {
    if (command.type == CommandType::Place) {
        avatar.position = {command.a, command.b, 0};
        return;
    }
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

namespace {

// Walks a track from tick 0 to `lastTick`, reporting the position after every tick.
template <typename Visit>
Vec3i replay(const SimConfig& config, const Track& track, std::uint32_t lastTick, Visit visit) {
    Avatar avatar{spawnPoint(config)};
    std::size_t next = 0;
    for (std::uint32_t t = 1; t <= lastTick; ++t) {
        for (; next < track.commands.size() && track.commands[next].tick <= t; ++next) {
            const Command& command = track.commands[next];
            if (!command.touchesWorld()) steer(avatar, command);
        }
        if (track.length != 0 && t > track.length) avatar.moveX = avatar.moveY = 0;
        walk(config, avatar);
        visit(t, avatar.position);
    }
    return avatar.position;
}

}  // namespace

std::vector<Vec3i> trackPath(const SimConfig& config, const Track& track, std::uint32_t lastTick, std::uint32_t every) {
    std::vector<Vec3i> path{spawnPoint(config)};
    replay(config, track, lastTick, [&](std::uint32_t t, const Vec3i& position) {
        if (t % every == 0 || t == lastTick) path.push_back(position);
    });
    return path;
}

Vec3i avatarPositionAt(const SimConfig& config, const Track& track, std::uint32_t tick) {
    return replay(config, track, tick, [](std::uint32_t, const Vec3i&) {});
}

}  // namespace sim
