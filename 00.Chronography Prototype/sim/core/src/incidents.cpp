// What happens in a day without any player: fixed by the seed and the world, so every loop
// and every replay has it again. A player can still prevent it, by moving who or what it
// needs out of the way.
#include <algorithm>

#include "sim/random.h"
#include "sim/simulation.h"

namespace sim {

namespace {

constexpr std::int32_t kCrashReach = 9'000;   // of a car crash, mm
constexpr std::int32_t kGasReach = 10'000;    // of a gas explosion
constexpr std::int32_t kHelpReach = 12'000;   // how near someone must be to help who collapses
constexpr std::size_t kMostSick = 8;          // from one bad lunch

}  // namespace

void Simulation::makeIncidents() {
    incidents_.clear();
    if (config_.events == 0 || config_.routine != kDailyRoutine) return;
    if (map() && !map()->cast.empty()) {
        writtenIncidents();
        return;
    }
    Random random(config_.seed ^ 0x1C1DE2754E7A11ULL);
    // Every day has its own; a time is a share of the day in permille.
    const std::uint32_t dayTicks = config_.loopSeconds * kTicksPerSecond;
    std::uint32_t dawn = 0;  // of the day being filled
    const auto span = [&](int low, int high) {
        const auto permille = static_cast<std::uint64_t>(random.between(low, high));
        return static_cast<std::uint32_t>(std::max<std::uint64_t>(1, std::uint64_t{dayTicks} * permille / 1000));
    };
    const auto at = [&](int low, int high) { return dawn + span(low, high); };
    const auto planned = [&](std::size_t i, std::uint32_t tick) { return plannedPosition(i, tick); };
    // Who the plan has within reach of a spot, on its floor.
    const auto around = [&](const Vec3i& where, std::int64_t reach, std::uint32_t tick) {
        std::vector<std::uint32_t> found;
        for (std::size_t i = 0; i < entities_.size(); ++i) {
            if (!living(i)) continue;
            const Vec3i p = planned(i, tick);
            if (floorOf(p) == floorOf(where) && distance(p, where) <= reach) found.push_back(static_cast<std::uint32_t>(i));
        }
        return found;
    };
    std::vector<std::uint32_t> people;
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        if (entities_[i].kind == EntityKind::Npc) people.push_back(static_cast<std::uint32_t>(i));
    }
    // The room of a role that the plan has the most people in, -1 if all are empty.
    const auto busiest = [&](std::uint32_t tick, Role first, Role second) {
        int best = -1;
        std::size_t most = 0;
        for (std::size_t p = 0; p < places_.size() && p < rooms_.size(); ++p) {
            const Role role = (*types_)[places_[p].type].role;
            if (role != first && role != second) continue;
            if (!types_->isA(places_[p].type, types_->find("building"))) continue;  // not a park
            const Room& room = rooms_[p];
            const std::size_t inside = around(room.centre, std::max(room.halfX, room.halfY) + 1'000, tick).size();
            if (inside > most) most = inside, best = static_cast<int>(p);
        }
        return best;
    };

    for (std::uint32_t day = 0; day < config_.days; ++day) {
    dawn = day * dayTicks;

    // A car runs someone over: the one with the most people near it at the time.
    const std::uint8_t car = types_->find("car");
    const std::uint32_t crashAt = at(200, 300);
    std::size_t crashing = entities_.size(), most = 0;
    for (std::size_t i = 0; i < entities_.size() && car != kNoType; ++i) {
        if (!types_->isA(entities_[i].type, car)) continue;
        const std::size_t near = around(planned(i, crashAt), kCrashReach, crashAt).size();
        if (crashing == entities_.size() || near > most) crashing = i, most = near;
    }
    if (crashing != entities_.size()) {
        const Vec3i where = planned(crashing, crashAt);
        incidents_.push_back({crashAt, IncidentKind::CarCrash, where, kCrashReach, -1,
                              static_cast<std::uint32_t>(crashing), around(where, kCrashReach, crashAt)});
    }

    // Gas goes up in a busy shop or cafe.
    const std::uint32_t gasAt = at(470, 540);
    if (const int place = busiest(gasAt, Role::Shop, Role::Leisure); place >= 0) {
        const Vec3i where = rooms_[static_cast<std::size_t>(place)].centre;
        incidents_.push_back({gasAt, IncidentKind::GasExplosion, where, kGasReach, place, kNobody,
                              around(where, kGasReach, gasAt)});
    }

    // Something was off at lunch.
    const std::uint32_t lunchAt = at(380, 400);
    if (const int place = busiest(lunchAt, Role::Leisure, Role::Leisure); place >= 0) {
        const Room& room = rooms_[static_cast<std::size_t>(place)];
        const std::int32_t reach = std::max(room.halfX, room.halfY) + 1'000;
        auto eaters = around(room.centre, reach, lunchAt);
        if (eaters.size() > kMostSick) eaters.resize(kMostSick);
        // It shows a while after the meal.
        incidents_.push_back({std::min(loopTicks_ - 1, lunchAt + span(40, 60)), IncidentKind::FoodPoisoning,
                              room.centre, reach, place, kNobody, std::move(eaters)});
    }

    if (people.empty()) continue;
    const auto someone = [&] { return people[random.next() % people.size()]; };

    // Someone collapses, wherever they are.
    const std::uint32_t fallsAt = at(660, 730), falls = someone();
    incidents_.push_back({fallsAt, IncidentKind::Collapse, planned(falls, fallsAt), 0, -1, falls, {falls}});

    // Someone gets a phone call they did not want, and goes home.
    const std::uint32_t callAt = at(150, 250), called = someone();
    incidents_.push_back({callAt, IncidentKind::BadNews, planned(called, callAt), 0, -1, called, {called}});
    }

    std::stable_sort(incidents_.begin(), incidents_.end(),
                     [](const Incident& a, const Incident& b) { return a.tick < b.tick; });
}

// A level's events: the ones it writes, at its times.
void Simulation::writtenIncidents() {
    for (const LevelEvent& event : map()->events) {
        const auto kind = static_cast<IncidentKind>(event.kind);
        if (event.day >= config_.days) continue;
        const std::uint64_t dayTicks = config_.loopSeconds * kTicksPerSecond;
        const auto tick = static_cast<std::uint32_t>(
            std::clamp<std::uint64_t>(dayTicks * event.day + dayTicks * event.at / 1000, 1, loopTicks_ - 1));
        const int place = placeOfThing(event.thing);
        const std::uint32_t subject = event.who < 0 ? kNobody : static_cast<std::uint32_t>(event.who);
        Incident incident{tick, kind, {}, 0, place, subject, {}};
        std::int64_t reach = 0;
        if (subject != kNobody) {
            incident.where = plannedPosition(subject, tick);
            reach = kind == IncidentKind::CarCrash ? kCrashReach : 0;
        } else if (place >= 0 && static_cast<std::size_t>(place) < rooms_.size()) {
            const Room& room = rooms_[static_cast<std::size_t>(place)];
            incident.where = room.centre;
            reach = kind == IncidentKind::GasExplosion ? kGasReach : std::max(room.halfX, room.halfY) + 1'000;
        } else {
            continue;
        }
        incident.radius = static_cast<std::int32_t>(reach);
        if (reach == 0) {
            incident.involved = {subject};
        } else {
            for (std::size_t i = 0; i < entities_.size(); ++i) {
                const Vec3i p = plannedPosition(i, tick);
                if (living(i) && floorOf(p) == floorOf(incident.where) && distance(p, incident.where) <= reach) {
                    incident.involved.push_back(static_cast<std::uint32_t>(i));
                }
            }
        }
        incidents_.push_back(std::move(incident));
    }
    std::stable_sort(incidents_.begin(), incidents_.end(),
                     [](const Incident& a, const Incident& b) { return a.tick < b.tick; });
}

void Simulation::happen(const Incident& incident) {
    const auto free = [&](std::size_t i) {
        const Entity& e = entities_[i];
        return e.condition == Condition::Healthy &&
               (e.state == EntityState::Neutral || e.state == EntityState::Returning);
    };
    const std::size_t subject = incident.subject;
    switch (incident.kind) {
        case IncidentKind::CarCrash: {
            // No crash for a car that someone has got hold of or thrown off its way.
            if (entities_[subject].state != EntityState::Neutral) break;
            const Vec3i p = positions_[subject];
            explode(Command::explode(p.x, p.y, incident.radius, floorOf(p)));
            break;
        }
        case IncidentKind::GasExplosion:
            explode(Command::explode(incident.where.x, incident.where.y, incident.radius, floorOf(incident.where)));
            break;
        case IncidentKind::FoodPoisoning:
            for (const std::uint32_t i : incident.involved) {
                // Only those who really were there for it.
                if (!free(i) || distance(positions_[i], incident.where) > incident.radius + 30'000) continue;
                moods_[i] |= kSick;
                seekCare(i);
            }
            break;
        case IncidentKind::Collapse: {
            if (!free(subject)) break;
            const Vec3i here = positions_[subject];
            entities_[subject].condition = Condition::Injured;
            entities_[subject].state = EntityState::Knocked;
            moods_[subject] |= kSick;
            ways_[subject].reset();
            motions_[subject] = {{tick_, here}, {tick_ + kKnockTicks, here}};
            int helpers = 0;
            for (std::size_t i = 0; i < entities_.size() && helpers < 2; ++i) {
                if (i == subject || !free(i) || !(*types_)[entities_[i].type].phones) continue;
                if (floorOf(positions_[i]) != floorOf(here) || distance(positions_[i], here) > kHelpReach) continue;
                ++helpers;
                moods_[i] |= kDistressed;
                entities_[i].state = EntityState::CallingAmbulance;
                ways_[i].reset();
                motions_[i] = {{tick_, positions_[i]}, {tick_ + kCallTicks, positions_[i]}};
            }
            break;
        }
        case IncidentKind::BadNews:
            if (!free(subject)) break;
            moods_[subject] |= kGrieving;
            walkTo(subject, routeOf(subject).front().position, (*types_)[entities_[subject].type].catchUp,
                   EntityState::GoingHome);
            break;
    }
}

}  // namespace sim
