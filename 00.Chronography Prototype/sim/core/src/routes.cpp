#include "sim/routes.h"

#include <algorithm>

#include "sim/random.h"

namespace sim {
namespace {

// Walkers live their loop in chapters of this length, each starting and ending at home. A
// longer loop adds chapters and leaves the earlier ones as they were.
constexpr std::uint32_t kChapterTicks = 60 * kTicksPerSecond;

// The length of a way that starts at `from`.
std::int64_t lengthOf(const Vec3i& from, const std::vector<Vec3i>& way) {
    std::int64_t length = 0;
    Vec3i here = from;
    for (const Vec3i& p : way) {
        length += distance(here, p);
        here = p;
    }
    return length;
}

std::uint32_t ticksFor(std::int64_t millimetres, std::int32_t speed) {
    return static_cast<std::uint32_t>(std::max<std::int64_t>(1, (millimetres + speed - 1) / speed));
}

// The first `reach` millimetres of a way.
std::vector<Vec3i> shortened(const Vec3i& from, const std::vector<Vec3i>& way, std::int64_t reach) {
    std::vector<Vec3i> part;
    Vec3i here = from;
    for (const Vec3i& p : way) {
        const std::int64_t step = distance(here, p);
        if (step > reach) {
            if (reach > 0) {
                part.push_back({static_cast<std::int32_t>(here.x + (static_cast<std::int64_t>(p.x) - here.x) * reach / step),
                                static_cast<std::int32_t>(here.y + (static_cast<std::int64_t>(p.y) - here.y) * reach / step), 0});
            }
            break;
        }
        part.push_back(p);
        reach -= step;
        here = p;
    }
    return part;
}

// Writes a way into a route: a waypoint per point, at the tick it is reached going at a
// steady speed. Returns the tick of arrival.
std::uint32_t lay(std::vector<Waypoint>& out, std::uint32_t tick, const Vec3i& from, const std::vector<Vec3i>& way,
                  std::int32_t speed) {
    std::int64_t walked = 0;
    Vec3i here = from;
    std::uint32_t last = tick;
    for (std::size_t i = 0; i < way.size(); ++i) {
        walked += distance(here, way[i]);
        here = way[i];
        const std::uint32_t at = tick + ticksFor(walked, speed);
        if (at > last) {
            out.push_back({at, way[i]});
            last = at;
        } else if (i + 1 == way.size()) {
            out.back().position = way[i];  // too short a step to have a tick of its own
        }
    }
    return last;
}

// A route being written, one chapter at a time. Ticks given are counted from the chapter's
// start, and the chapter ends where it began.
struct Chapter {
    std::vector<Waypoint>& out;
    std::vector<Activity>& activity;
    std::uint32_t start, length;
    Vec3i home;
    std::int32_t speed;
    const Nav* nav = nullptr;
    int homeAnchor = -1;
    std::uint32_t tick = 0;
    Vec3i here = home;
    std::uint32_t wayHome = 0;  // ticks it takes from here

    // The way from one point to another: straight on open ground, round things on a map.
    std::vector<Vec3i> way(const Vec3i& from, const Vec3i& to, int anchor) const {
        std::vector<Vec3i> points;
        if (!nav) points = {to};
        else if (anchor >= 0) {
            points = nav->pathToAnchor(from, anchor);
            if (points.back() != to) points.push_back(to);
        } else {
            points = nav->path(from, to);
        }
        return smoothed(from, std::move(points), nav);
    }
    // What is done from the last waypoint on.
    void doing(Activity now) { activity.back() = now; }
    // Follows a way that has been checked to fit.
    void follow(const std::vector<Vec3i>& points, const Vec3i& to, std::uint32_t way_, Activity why) {
        doing(why);
        tick = lay(out, start + tick, here, points, speed) - start;
        activity.resize(out.size(), why);
        here = to;
        wayHome = way_;
    }
    // Walks there if it still leaves time to get home. Returns false if it does not.
    bool walk(const Vec3i& to, Activity why, int anchor = -1) {
        if (to == here) return true;
        const auto points = way(here, to, anchor);
        const std::uint32_t arrive = tick + ticksFor(lengthOf(here, points), speed);
        const std::uint32_t back = to == home ? 0 : ticksFor(lengthOf(to, way(to, home, homeAnchor)), speed);
        if (arrive + back + 2 > length) return false;
        follow(points, to, back, why);
        return true;
    }
    // Goes part of the way towards a place that is too far to reach and return from.
    void walkTowards(const Vec3i& to, Activity why, int anchor) {
        const std::int64_t reach = static_cast<std::int64_t>(speed) * (length - tick) * 2 / 5;
        const auto part = shortened(here, way(here, to, anchor), reach);
        if (!part.empty()) walk(part.back(), why);
    }
    // Stands still for a while, as far as there is time.
    void wait(std::uint32_t ticks, Activity why) {
        if (tick + wayHome >= length) return;
        ticks = std::min(ticks, length - wayHome - tick);
        if (ticks == 0) return;
        doing(why);
        tick += ticks;
        out.push_back({start + tick, here});
        activity.push_back(why);
    }
    void end() {
        if (here != home) follow(way(here, home, homeAnchor), home, 0, Activity::AtHome);
        if (tick < length) {
            doing(Activity::AtHome);
            tick = length;
            out.push_back({start + tick, home});
            activity.push_back(Activity::AtHome);
        } else if (out.back().tick > start + length) {
            out.back().tick = start + length;  // rounding, a tick at most
        }
    }
};

// A random point near another, moved off anything solid.
Vec3i near(Random& random, const Vec3i& around, std::int32_t reach, std::int32_t mapSize, const Nav* nav) {
    const Vec3i p{std::clamp(around.x + random.between(-reach, reach), 0, mapSize),
                  std::clamp(around.y + random.between(-reach, reach), 0, mapSize), around.z};
    return nav ? nav->freeNear(p) : p;
}

// Short hops around the current spot, with pauses. Each hop is the one of a few that turns
// the least, so that the walk does not double back on itself all the time.
void potter(Chapter& chapter, Random& random, std::int32_t reach, std::int32_t mapSize, std::uint32_t longestPause,
            Activity why) {
    // Shorter steps for short chapters, so that walks still fit.
    reach = static_cast<std::int32_t>(
        std::min<std::int64_t>(reach, static_cast<std::int64_t>(chapter.speed) * chapter.length / 3));
    const Vec3i middle = chapter.here;
    Vec3i before = middle;
    while (chapter.tick < chapter.length) {
        Vec3i next;
        std::int64_t straightest = INT64_MIN;
        for (int attempt = 0; attempt < 4; ++attempt) {
            const Vec3i p = near(random, middle, reach, mapSize, chapter.nav);
            const std::int64_t length = std::max<std::int64_t>(1, distance(chapter.here, p));
            const std::int64_t ahead = (static_cast<std::int64_t>(chapter.here.x - before.x) * (p.x - chapter.here.x) +
                                        static_cast<std::int64_t>(chapter.here.y - before.y) * (p.y - chapter.here.y)) /
                                       length;
            if (ahead > straightest) {
                straightest = ahead;
                next = p;
            }
        }
        const Vec3i from = chapter.here;
        const std::uint32_t start = chapter.tick;
        if (!chapter.walk(next, why)) break;
        before = from;
        if (random.between(0, 1) == 1) {
            chapter.wait(static_cast<std::uint32_t>(random.between(1, static_cast<std::int32_t>(longestPause))), why);
        }
        if (chapter.tick == start) break;
    }
}

// Walks from place to place across the whole map: on a map, from sight to sight.
void roam(Chapter& chapter, Random& random, std::int32_t mapSize, const Ground& ground) {
    for (int stop = 0; stop < 64 && chapter.tick < chapter.length; ++stop) {
        int anchor = -1;
        Vec3i next;
        if (chapter.nav && !ground.sights.empty()) {
            anchor = ground.sights[random.next() % ground.sights.size()];
            next = ground.nav->anchor(anchor);
        } else {
            next = {random.between(0, mapSize), random.between(0, mapSize), 0};
        }
        if (next == chapter.here) continue;
        if (!chapter.walk(next, Activity::FreeTime, anchor)) {
            // Too far to get home from: head that way, but not so far.
            chapter.walkTowards(next, Activity::FreeTime, anchor);
            break;
        }
        if (random.between(0, 1) == 1) {
            chapter.wait(static_cast<std::uint32_t>(random.between(1, 2 * kTicksPerSecond)), Activity::FreeTime);
        }
    }
}

// Goes to a building, spends the chapter there and comes home. A place that is too far to
// reach and return from is only headed towards.
void visit(Chapter& chapter, Random& random, const Vec3i& place, int anchor, std::int32_t mapSize, Activity why) {
    chapter.wait(static_cast<std::uint32_t>(random.between(0, 8 * kTicksPerSecond)), Activity::AtHome);
    Vec3i door = near(random, place, chapter.nav ? 1'500 : 3'000, mapSize, chapter.nav);
    if (chapter.nav && !chapter.nav->clear(place, door)) door = place;
    if (!chapter.walk(door, why, anchor)) {
        chapter.walkTowards(door, why, anchor);
        return;
    }
    // Stay until it is time to go, moving about a little.
    const std::uint32_t leave = chapter.length > chapter.wayHome + 2 ? chapter.length - chapter.wayHome - 2 : 0;
    while (chapter.tick + 4 * kTicksPerSecond < leave) {
        chapter.wait(static_cast<std::uint32_t>(random.between(2 * kTicksPerSecond, 10 * kTicksPerSecond)), why);
        const Vec3i step = near(random, door, 1'500, mapSize, chapter.nav);
        if (chapter.tick + ticksFor(distance(chapter.here, step) + distance(step, door), chapter.speed) >= leave) break;
        if (!chapter.walk(step, why)) break;
    }
    if (chapter.tick < leave) chapter.wait(leave - chapter.tick, why);
}

// One chapter of a person's day: one activity, drawn from their occupation's mix.
void personChapter(Chapter& chapter, Random& random, const TypeInfo& type, const Taxonomy& types,
                   const Ground& ground, std::int32_t mapSize, std::uint64_t habit) {
    std::uint32_t total = 0;
    for (const std::uint32_t share : type.day) total += share;
    std::uint32_t left = total == 0 ? 0 : static_cast<std::uint32_t>(random.next() % total);
    auto activity = Activity::AtHome;
    for (std::size_t a = 0; a < type.day.size(); ++a) {
        if (left < type.day[a]) {
            activity = static_cast<Activity>(a);
            break;
        }
        left -= type.day[a];
    }
    // Work and school are always the same place; shops and outings vary.
    const auto goTo = [&](Role role, bool regular) {
        if (placeWithRole(ground.places, types, role, 0) < 0) return false;
        const auto p = static_cast<std::size_t>(
            placeWithRole(ground.places, types, role, regular ? habit : random.next()));
        const int anchor = ground.anchors.empty() ? -1 : ground.anchors[p];
        visit(chapter, random, ground.places[p].position, anchor, mapSize, activity);
        return true;
    };
    switch (activity) {
        case Activity::Working:
            if (type.atHome) {
                chapter.wait(chapter.length, Activity::Working);
                chapter.doing(Activity::Working);
            } else {
                goTo(Role::Work, true);
            }
            return;
        case Activity::Studying: goTo(Role::Study, true); return;
        case Activity::Shopping: goTo(Role::Shop, false); return;
        case Activity::FreeTime:
            if (random.between(0, 1) == 0 && goTo(Role::Leisure, false)) return;
            chapter.wait(static_cast<std::uint32_t>(random.between(0, 4 * kTicksPerSecond)), Activity::AtHome);
            roam(chapter, random, mapSize, ground);
            return;
        case Activity::AtHome:
            // Half of the time in the garden or about the house.
            if (random.between(0, 1) == 0) potter(chapter, random, 8'000, mapSize, 5 * kTicksPerSecond, activity);
            return;
    }
}

// Rolls to a far end and back, in any direction, as often as whole round trips fit.
void roll(Random& random, std::int32_t speed, std::int32_t mapSize, std::uint32_t loopTicks, const Vec3i& home,
          const Nav* nav, std::vector<Waypoint>& out) {
    Vec3i end = home;
    for (int attempt = 0; attempt < 8 && end == home; ++attempt) {
        const Vec3i p{std::clamp(home.x + random.between(-10'000, 10'000), 0, mapSize),
                      std::clamp(home.y + random.between(-10'000, 10'000), 0, mapSize), 0};
        end = nav ? nav->stopBefore(home, p) : p;
    }
    if (end == home) return;
    const std::uint32_t oneWay = ticksFor(distance(home, end), speed);
    for (std::uint32_t tick = 0; tick + 2 * oneWay <= loopTicks; tick += 2 * oneWay) {
        out.push_back({tick + oneWay, end});
        out.push_back({tick + 2 * oneWay, home});
    }
}

// Drives a circuit, as often as whole laps fit: round a block on open ground, by road
// between points on the roads of a map.
void drive(Random& random, std::int32_t speed, std::int32_t mapSize, std::uint32_t loopTicks, const Vec3i& home,
           const Nav* nav, std::vector<Waypoint>& out) {
    std::vector<Vec3i> lap;
    if (!nav) {
        const auto side = [&](std::int32_t from) {
            const std::int32_t length = random.between(10'000, 40'000);
            return from + length <= mapSize ? from + length : std::max(0, from - length);
        };
        const std::int32_t x = side(home.x), y = side(home.y);
        lap = {{x, home.y, 0}, {x, y, 0}, {home.x, y, 0}, home};
    } else {
        Vec3i here = home;
        for (int stop = 0; stop < 3; ++stop) {
            Vec3i to = home;
            for (int attempt = 0; attempt < 40; ++attempt) {
                const Vec3i p{random.between(0, mapSize), random.between(0, mapSize), 0};
                if (nav->paved(p)) {
                    to = p;
                    break;
                }
            }
            if (stop == 2) to = home;
            if (to == here) continue;
            const auto leg = nav->path(here, to, true);
            lap.insert(lap.end(), leg.begin(), leg.end());
            here = to;
        }
        if (here != home) {
            const auto leg = nav->path(here, home, true);
            lap.insert(lap.end(), leg.begin(), leg.end());
        }
        if (lap.empty()) return;
    }
    lap = smoothed(home, std::move(lap), nav);
    const std::uint32_t ticks = ticksFor(lengthOf(home, lap), speed);
    for (std::uint32_t tick = 0; tick + ticks + lap.size() <= loopTicks;) {
        tick = lay(out, tick, home, lap, speed);
    }
}

// Goes up a few floors and back down, waiting at both ends.
void lift(Random& random, std::int32_t speed, std::uint32_t loopTicks, const Vec3i& home, std::vector<Waypoint>& out) {
    const Vec3i top{home.x, home.y, 3'000 * random.between(2, 6)};
    const auto ride = static_cast<std::uint32_t>(std::max(1, (top.z + speed - 1) / speed));
    const auto wait = static_cast<std::uint32_t>(random.between(kTicksPerSecond, 4 * kTicksPerSecond));
    for (std::uint32_t tick = 0; tick + 2 * (ride + wait) <= loopTicks; tick += 2 * (ride + wait)) {
        out.push_back({tick + wait, home});
        out.push_back({tick + wait + ride, top});
        out.push_back({tick + 2 * wait + ride, top});
        out.push_back({tick + 2 * (wait + ride), home});
    }
}

}  // namespace

std::uint64_t isqrt(std::uint64_t value) {
    std::uint64_t result = 0;
    std::uint64_t bit = 1ULL << 62;
    while (bit > value) bit >>= 2;
    while (bit != 0) {
        if (value >= result + bit) {
            value -= result + bit;
            result = (result >> 1) + bit;
        } else {
            result >>= 1;
        }
        bit >>= 2;
    }
    return result;
}

std::int64_t distance(const Vec3i& a, const Vec3i& b) {
    const std::int64_t dx = static_cast<std::int64_t>(b.x) - a.x;
    const std::int64_t dy = static_cast<std::int64_t>(b.y) - a.y;
    return static_cast<std::int64_t>(isqrt(static_cast<std::uint64_t>(dx * dx + dy * dy)));
}

std::vector<Vec3i> smoothed(const Vec3i& from, std::vector<Vec3i> way, const Nav* nav) {
    constexpr std::int32_t kRound = 1'500;  // how far before a corner the turn begins, mm
    std::vector<Vec3i> result;
    result.reserve(way.size() * 5);
    Vec3i here = from;
    for (std::size_t i = 0; i < way.size(); ++i) {
        const Vec3i corner = way[i];
        if (i + 1 == way.size()) {
            result.push_back(corner);
            break;
        }
        const Vec3i next = way[i + 1];
        const std::int64_t in = distance(here, corner), out = distance(corner, next);
        const std::int64_t cut = std::min({static_cast<std::int64_t>(kRound), in / 2, out / 2});
        // Nearly straight on needs no rounding.
        const std::int64_t cross = static_cast<std::int64_t>(corner.x - here.x) * (next.y - corner.y) -
                                   static_cast<std::int64_t>(corner.y - here.y) * (next.x - corner.x);
        here = corner;
        const Vec3i before = i == 0 ? from : way[i - 1];
        if (cut < 100 || std::abs(cross) < in * out / 10 || before.z != corner.z || next.z != corner.z) {
            result.push_back(corner);
            continue;
        }
        const auto towards = [&](const Vec3i& p, std::int64_t length) {
            return Vec3i{static_cast<std::int32_t>(corner.x + (static_cast<std::int64_t>(p.x) - corner.x) * cut / length),
                         static_cast<std::int32_t>(corner.y + (static_cast<std::int64_t>(p.y) - corner.y) * cut / length),
                         corner.z};
        };
        const Vec3i a = towards(i == 0 ? from : way[i - 1], std::max<std::int64_t>(1, distance(corner, i == 0 ? from : way[i - 1])));
        const Vec3i b = towards(next, std::max<std::int64_t>(1, out));
        // A curve from a to b that bends towards the corner.
        Vec3i points[5];
        bool free = true;
        for (std::int64_t k = 0; k <= 4; ++k) {
            const std::int64_t u = 4 - k;
            points[k] = {static_cast<std::int32_t>((u * u * a.x + 2 * u * k * corner.x + k * k * b.x) / 16),
                         static_cast<std::int32_t>((u * u * a.y + 2 * u * k * corner.y + k * k * b.y) / 16), corner.z};
            free = free && (!nav || !nav->blocked(points[k]));
        }
        if (free) result.insert(result.end(), std::begin(points), std::end(points));
        else result.push_back(corner);
    }
    return result;
}

int placeWithRole(std::span<const Place> places, const Taxonomy& types, Role role, std::uint64_t choice) {
    std::size_t count = 0;
    for (const Place& p : places) count += types[p.type].role == role;
    if (count == 0) return -1;
    std::size_t which = static_cast<std::size_t>(choice % count);
    for (std::size_t p = 0; p < places.size(); ++p) {
        if (types[places[p].type].role == role && which-- == 0) return static_cast<int>(p);
    }
    return -1;
}

std::uint8_t appendRoute(const SimConfig& config, const Taxonomy& types, const Ground& ground, std::uint32_t id,
                         std::vector<Waypoint>& out, std::vector<Activity>& activity, std::uint64_t* habitOut) {
    // Each entity gets its own random stream, so changing the entity count keeps routes.
    Random random(Random(config.seed).next() ^ (static_cast<std::uint64_t>(id) + 1) * 0xD1342543DE82EF95ULL);

    const std::uint32_t loopTicks = config.loopSeconds * kTicksPerSecond;
    const std::int32_t mapSize = config.mapSizeMetres * 1000;
    Vec3i home{random.between(0, mapSize), random.between(0, mapSize), 0};

    const std::uint8_t number =
        types.pick([&](std::uint32_t total) { return static_cast<std::uint32_t>(random.next() % total); });
    const TypeInfo& type = types[number];
    const std::int32_t speed = type.fastest > 0 ? random.between(type.slowest, type.fastest) : 1;
    const std::uint64_t habit = random.next();
    if (habitOut) *habitOut = habit;

    // On a map, people live in its homes, by how many each holds; the rest keep off what is solid.
    const bool person = type.kind == EntityKind::Npc;
    int homeAnchor = -1;
    if (ground.nav) {
        std::uint64_t total = 0;
        for (const std::uint32_t residents : ground.residents) total += residents;
        if (person && total > 0) {
            std::uint64_t left = random.next() % total;
            for (std::size_t h = 0; h < ground.homes.size(); ++h) {
                if (left < ground.residents[h]) {
                    homeAnchor = ground.homes[h];
                    break;
                }
                left -= ground.residents[h];
            }
            const Vec3i door = ground.nav->anchor(homeAnchor);
            home = near(random, door, 2'500, mapSize, ground.nav);
            if (!ground.nav->clear(door, home)) home = door;
        } else if (type.movement == Movement::Drive) {
            for (int attempt = 0; attempt < 200 && !ground.nav->paved(home); ++attempt) {
                home = {random.between(0, mapSize), random.between(0, mapSize), 0};
            }
        }
        home = ground.nav->freeNear(home);
    }

    out.push_back({0, home});
    activity.push_back(Activity::AtHome);
    if (person || type.movement == Movement::Wander) {
        for (std::uint32_t start = 0; start < loopTicks; start += kChapterTicks) {
            Chapter chapter{out, activity, start, std::min(kChapterTicks, loopTicks - start), home, speed, ground.nav,
                            homeAnchor};
            if (person) personChapter(chapter, random, type, types, ground, mapSize, habit);
            else potter(chapter, random, 10'000, mapSize, 2 * kTicksPerSecond, Activity::AtHome);
            chapter.end();
        }
        return number;
    }
    switch (type.movement) {
        case Movement::Roll: roll(random, speed, mapSize, loopTicks, home, ground.nav, out); break;
        case Movement::Drive: drive(random, speed, mapSize, loopTicks, home, ground.nav, out); break;
        case Movement::Lift: lift(random, speed, loopTicks, home, out); break;
        case Movement::None:
        case Movement::Wander: break;
    }
    if (out.back().tick < loopTicks) out.push_back({loopTicks, home});
    activity.resize(out.size(), Activity::AtHome);
    return number;
}

std::uint32_t segmentAt(std::span<const Waypoint> route, std::uint32_t tick) {
    const auto after = std::upper_bound(route.begin(), route.end(), tick,
        [](std::uint32_t value, const Waypoint& waypoint) { return value < waypoint.tick; });
    const auto index = static_cast<std::uint32_t>(after - route.begin());
    // The last tick belongs to the final segment.
    return std::min(index - 1, static_cast<std::uint32_t>(route.size()) - 2);
}

}  // namespace sim
