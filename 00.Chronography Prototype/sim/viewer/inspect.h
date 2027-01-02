// What can be looked into: buildings and other things on the map, who lives and works where,
// an entity's day as a list of destinations, and what a click picks. Kept free of SDL so
// that it can be tested.
#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "pick.h"
#include "sim/map.h"
#include "sim/routes.h"
#include "sim/simulation.h"

namespace viewer {

// A "site" is a building or a piece of terrain: on a map the thing's number in it, on open
// ground the place's.
inline int siteCount(const sim::Simulation& sim) {
    return static_cast<int>(sim.map() ? sim.map()->things.size() : sim.places().size());
}
inline std::uint8_t siteType(const sim::Simulation& sim, int site) {
    return sim.map() ? sim.map()->things[static_cast<std::size_t>(site)].type
                     : sim.places()[static_cast<std::size_t>(site)].type;
}
inline sim::Vec3i siteCentre(const sim::Simulation& sim, int site) {
    if (!sim.map()) return sim.places()[static_cast<std::size_t>(site)].position;
    const sim::MapThing& thing = sim.map()->things[static_cast<std::size_t>(site)];
    if (thing.shape != sim::Shape::Line || thing.points.empty()) return thing.at;
    return thing.points[thing.points.size() / 2];
}
// "House 3": the type and which of that type it is.
inline std::string siteName(const sim::Simulation& sim, int site) {
    const std::uint8_t type = siteType(sim, site);
    // A level's own name for a place that is not a company: "Porch" rather than "Park 2".
    if (sim.map() && sim.types()[type].role != sim::Role::Work) {
        const std::string& own = sim.map()->things[static_cast<std::size_t>(site)].name;
        if (!own.empty()) return own;
    }
    int number = 1;
    for (int s = 0; s < site; ++s) number += siteType(sim, s) == type;
    return sim.types()[type].name + " " + std::to_string(number);
}

// Distance from a point to the edge of a thing on the map, 0 inside it.
inline std::int64_t distanceToThing(const sim::MapThing& thing, const sim::Vec3i& p) {
    const sim::Vec3i flat{p.x, p.y, 0};
    if (thing.shape == sim::Shape::Box) {
        const std::int32_t x = std::clamp(p.x, thing.at.x - thing.half.x, thing.at.x + thing.half.x);
        const std::int32_t y = std::clamp(p.y, thing.at.y - thing.half.y, thing.at.y + thing.half.y);
        return sim::distance(flat, {x, y, 0});
    }
    if (thing.shape == sim::Shape::Circle) {
        return std::max<std::int64_t>(0, sim::distance(flat, thing.at) - thing.radius);
    }
    std::int64_t least = INT64_MAX;
    for (std::size_t s = 1; s < thing.points.size(); ++s) {
        const sim::Vec3i a = thing.points[s - 1], b = thing.points[s];
        const std::int64_t dx = b.x - a.x, dy = b.y - a.y, length = dx * dx + dy * dy;
        std::int64_t along = (static_cast<std::int64_t>(p.x) - a.x) * dx + (static_cast<std::int64_t>(p.y) - a.y) * dy;
        along = std::clamp<std::int64_t>(along, 0, length);
        const sim::Vec3i nearest{static_cast<std::int32_t>(a.x + (length ? dx * along / length : 0)),
                                 static_cast<std::int32_t>(a.y + (length ? dy * along / length : 0)), 0};
        least = std::min(least, std::max<std::int64_t>(0, sim::distance(flat, nearest) - thing.radius));
    }
    return least;
}

// The site a place (a door, a spot indoors) belongs to; -1 if none.
inline int siteOfPlace(const sim::Simulation& sim, int place) {
    if (place < 0 || !sim.map()) return place;
    const sim::Place& at = sim.places()[static_cast<std::size_t>(place)];
    int best = -1;
    std::int64_t least = INT64_MAX;
    for (int s = 0; s < siteCount(sim); ++s) {
        if (siteType(sim, s) != at.type) continue;
        const std::int64_t away = distanceToThing(sim.map()->things[static_cast<std::size_t>(s)], at.position);
        if (away < least) {
            least = away;
            best = s;
        }
    }
    return best;
}

// The place whose building or park a point is inside, on its floor; -1 if none.
inline int placeAround(const sim::Simulation& sim, const sim::Vec3i& p, std::optional<sim::Role> role = std::nullopt) {
    const auto rooms = sim.rooms();
    for (std::size_t i = 0; i < rooms.size() && sim.map(); ++i) {
        const sim::Room& room = rooms[i];
        if (role && sim.types()[sim.places()[i].type].role != *role) continue;
        if (sim::floorOf(room.centre) != sim::floorOf(p)) continue;
        if (std::abs(p.x - room.centre.x) <= room.halfX && std::abs(p.y - room.centre.y) <= room.halfY) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// The nearest place within reach of a point on its floor; with `role`, only those of it.
inline int placeNear(const sim::Simulation& sim, const sim::Vec3i& p, std::int64_t reach,
                     std::optional<sim::Role> role = std::nullopt) {
    int best = -1;
    std::int64_t least = reach + 1;
    const auto places = sim.places();
    for (std::size_t i = 0; i < places.size(); ++i) {
        if (sim::floorOf(places[i].position) != sim::floorOf(p)) continue;
        if (role && sim.types()[places[i].type].role != *role) continue;
        const std::int64_t away = sim::distance(p, places[i].position);
        if (away < least) {
            least = away;
            best = static_cast<int>(i);
        }
    }
    return best;
}

inline constexpr std::int64_t kAtPlace = 4'000;  // standing this near a door is being there

// The building someone lives in; -1 for those without one (and on open ground).
inline int homeSiteOf(const sim::Simulation& sim, std::size_t i) {
    const sim::Vec3i house = sim.homeOf(i);
    int place = placeAround(sim, house, sim::Role::Home);
    if (place < 0) place = placeNear(sim, house, kAtPlace, sim::Role::Home);
    return siteOfPlace(sim, place);
}
// Where an NPC works or studies, if its occupation does that away from home; -1 otherwise.
inline int regularSiteOf(const sim::Simulation& sim, std::size_t i, sim::Role role) {
    const sim::Entity& e = sim.entities()[i];
    if (e.kind != sim::EntityKind::Npc) return -1;
    const sim::TypeInfo& type = sim.types()[e.type];
    const auto activity = role == sim::Role::Work ? sim::Activity::Working : sim::Activity::Studying;
    if (type.day[static_cast<std::size_t>(activity)] == 0) return -1;
    if (role == sim::Role::Work && type.atHome) return -1;
    return siteOfPlace(sim, sim.regularPlaceOf(i, role));
}

// One leg of a day: what is being done and where it leads. The corners on the way are left out.
struct Stop {
    std::uint32_t from = 0, to = 0;  // ticks
    sim::Activity activity = sim::Activity::AtHome;
    sim::Vec3i where{};
    int site = -1;  // the building or park meant, if it is one
    bool home = false;
    bool reached = true;  // false: too far for the time, so they turn back
    std::uint32_t arrive = 0;  // the tick they are there
};

inline std::vector<Stop> itinerary(const sim::Simulation& sim, std::size_t index) {
    const auto route = sim.routeOf(index);
    const auto plan = sim.planOf(index);
    const sim::Vec3i house = route.front().position;
    const int houseSite = homeSiteOf(sim, index);
    std::vector<Stop> stops;
    std::optional<std::uint32_t> unsaid;  // the start of moments too short to be worth a line
    for (std::size_t i = 0; i + 1 < route.size();) {
        std::size_t end = i;
        while (end + 1 < route.size() && plan[end] == plan[i]) ++end;
        Stop stop;
        stop.from = unsaid.value_or(route[i].tick);
        stop.to = route[end].tick;
        if (stop.to - stop.from < sim::kTicksPerSecond && end + 1 < route.size()) {
            unsaid = stop.from;
            i = end;
            continue;
        }
        unsaid.reset();
        stop.activity = plan[i];
        stop.arrive = stop.to;
        // It leads to where the most time is spent standing: at a place, or at home.
        struct Spot {
            int place;  // -1 for home
            std::uint32_t ticks;
            sim::Vec3i where;
            std::uint32_t since;
        };
        std::vector<Spot> spots;
        sim::Vec3i farthest = route[i].position;
        for (std::size_t w = i; w < end; ++w) {
            const sim::Vec3i p = route[w + 1].position;
            if (sim::distance(route[i].position, p) > sim::distance(route[i].position, farthest)) farthest = p;
            if (!(route[w].position == p)) continue;
            const int around = placeAround(sim, p);
            const bool atHome = (sim::distance(p, house) <= 3'000 && sim::floorOf(p) == sim::floorOf(house)) ||
                                (around >= 0 && siteOfPlace(sim, around) == houseSite);
            const int place = atHome ? -1 : around >= 0 ? around : placeNear(sim, p, kAtPlace);
            if (!atHome && place < 0) continue;
            const auto found = std::find_if(spots.begin(), spots.end(), [&](const Spot& s) { return s.place == place; });
            const std::uint32_t ticks = route[w + 1].tick - route[w].tick;
            if (found == spots.end()) spots.push_back({place, ticks, atHome ? house : p, route[w].tick});
            else found->ticks += ticks;
        }
        const auto longest = std::max_element(spots.begin(), spots.end(),
                                              [](const Spot& a, const Spot& b) { return a.ticks < b.ticks; });
        if (longest != spots.end()) {
            stop.home = longest->place < 0;
            stop.where = longest->where;
            stop.arrive = longest->since;
            stop.site = stop.home ? houseSite : siteOfPlace(sim, longest->place);
        } else if (stop.activity == sim::Activity::AtHome) {
            stop.home = true;
            stop.where = house;
            stop.site = houseSite;
        } else {
            stop.where = farthest;  // out and about, or on the way to a place too far to reach
            const bool working = stop.activity == sim::Activity::Working;
            if (working || stop.activity == sim::Activity::Studying) {
                stop.site = regularSiteOf(sim, index, working ? sim::Role::Work : sim::Role::Study);
            }
            stop.reached = !(working || stop.activity == sim::Activity::Studying ||
                             stop.activity == sim::Activity::Shopping);
        }
        if (!stops.empty() && stop.to - stop.from < sim::kTicksPerSecond) {
            stops.back().to = stop.to;  // a last moment belongs to what came before
        } else if (!stops.empty() && stops.back().activity == stop.activity && stops.back().home == stop.home &&
            stops.back().site == stop.site && stops.back().reached == stop.reached && (stop.site >= 0 || stop.home)) {
            stops.back().to = stop.to;
        } else {
            stops.push_back(stop);
        }
        i = end;
    }
    return stops;
}

// Whether most of a stop falls in a change to their day, so that it will not happen.
inline bool calledOff(const sim::Simulation& sim, std::size_t index, const Stop& stop) {
    std::uint32_t lost = 0;
    for (const sim::Simulation::PlanChange& change : sim.changesOf(index)) {
        const std::uint32_t from = std::max(change.from, stop.from), to = std::min(change.until, stop.to);
        if (to > from) lost += to - from;
    }
    return lost * 2 > stop.to - stop.from;
}

// When an NPC's plan has it at a building or park, and when it sets off there.
struct Visit {
    std::uint32_t leave = 0, arrive = 0;
    int site = -1;
};

// Every NPC's visits, in order; empty for everything else. Made once for a world, as it
// takes a moment with many people.
inline std::vector<std::vector<Visit>> planVisits(const sim::Simulation& sim) {
    std::vector<std::vector<Visit>> all(sim.entities().size());
    for (std::size_t i = 0; i < all.size(); ++i) {
        if (sim.entities()[i].kind != sim::EntityKind::Npc) continue;
        for (const Stop& stop : itinerary(sim, i)) {
            if (stop.site >= 0 && stop.reached) all[i].push_back({stop.from, stop.arrive, stop.site});
        }
    }
    return all;
}

// Someone on the way to a site, or going to be.
struct Comer {
    std::uint32_t entity = 0;
    std::uint32_t leave = 0, arrive = 0;  // ticks of the leg that takes them there
    bool offPlan = false;  // heading there because of something that happened
};
struct Comers {
    std::vector<Comer> next;   // it is the next place they get to
    std::vector<Comer> later;  // they get to it this loop, after somewhere else
};

inline Comers comersTo(const sim::Simulation& sim, const std::vector<std::vector<Visit>>& plans, int site) {
    Comers comers;
    const std::uint32_t now = sim.tick();
    for (std::size_t i = 0; i < plans.size() && i < sim.entities().size(); ++i) {
        const sim::Entity& e = sim.entities()[i];
        if (e.kind != sim::EntityKind::Npc || e.condition == sim::Condition::Dead) continue;
        const auto id = static_cast<std::uint32_t>(i);
        switch (e.state) {
            case sim::EntityState::SeekingCare:
            case sim::EntityState::GoingHome: {
                // Off their plan: what counts is where they are walking to.
                const sim::Vec3i goal = sim.wayAhead(i).back();
                const int around = placeAround(sim, goal);
                const int to = siteOfPlace(sim, around >= 0 ? around : placeNear(sim, goal, kAtPlace));
                if (to == site) comers.next.push_back({id, now, sim.motionOf(i).to.tick, true});
                continue;
            }
            case sim::EntityState::Possessed:
            case sim::EntityState::Held:
            case sim::EntityState::Knocked:
            case sim::EntityState::Displaced:
            case sim::EntityState::Resting: continue;  // going nowhere
            default: break;
        }
        bool first = true;
        for (const Visit& visit : plans[i]) {
            if (visit.arrive <= now) continue;
            if (visit.site == site) {
                (first ? comers.next : comers.later).push_back({id, visit.leave, visit.arrive, false});
                break;
            }
            first = false;
        }
    }
    const auto sooner = [](const Comer& a, const Comer& b) { return a.arrive < b.arrive; };
    std::stable_sort(comers.next.begin(), comers.next.end(), sooner);
    std::stable_sort(comers.later.begin(), comers.later.end(), sooner);
    return comers;
}

// Something that can be clicked on the map.
struct Pickable {
    bool entity = true;  // else a site
    int index = 0;
    friend bool operator==(const Pickable&, const Pickable&) = default;
};

// Everything under a point, from the top down: entities nearest first, then things, the
// smallest first. `reach` is how near the pointer must be, mm. With `floor` 0 or more only
// what is on it counts.
inline std::vector<Pickable> pickables(const sim::Simulation& sim, const sim::Vec3i& at, std::int64_t reach,
                                       int floor) {
    struct Found {
        Pickable what;
        std::int64_t order;
    };
    std::vector<Found> entities, sites;
    const auto positions = sim.positions();
    for (std::size_t i = 0; i < positions.size(); ++i) {
        if (floor != kAllFloors && sim::floorOf(positions[i]) != floor) continue;
        const std::int64_t away = sim::distance({at.x, at.y, 0}, {positions[i].x, positions[i].y, 0});
        if (away <= reach) entities.push_back({{true, static_cast<int>(i)}, away});
    }
    for (int s = 0; s < siteCount(sim); ++s) {
        if (!sim.map()) {
            const std::int64_t away = sim::distance({at.x, at.y, 0}, siteCentre(sim, s));
            if (away <= reach * 2) sites.push_back({{false, s}, away});
            continue;
        }
        const sim::MapThing& thing = sim.map()->things[static_cast<std::size_t>(s)];
        if (floor != kAllFloors) {
            const bool climb = sim.types()[thing.type].climb;
            const bool here = climb ? thing.level == floor || thing.level + 1 == floor
                                    : thing.floors ? floor >= 0 && floor < thing.floors : floor == thing.level;
            if (!here) continue;
        }
        const std::int64_t away = distanceToThing(thing, at);
        if (away > (thing.shape == sim::Shape::Box ? 0 : reach)) continue;
        std::int64_t size = 4LL * thing.half.x * thing.half.y;
        if (thing.shape == sim::Shape::Circle) size = 3LL * thing.radius * thing.radius;
        if (thing.shape == sim::Shape::Line && thing.points.size() > 1) {
            std::int64_t length = 0;  // of all of it: a road that comes round ends where it began
            for (std::size_t p = 1; p < thing.points.size(); ++p) length += sim::distance(thing.points[p - 1], thing.points[p]);
            size = 2LL * thing.radius * length;
        }
        sites.push_back({{false, s}, size});
    }
    const auto before = [](const Found& a, const Found& b) { return a.order < b.order; };
    std::stable_sort(entities.begin(), entities.end(), before);
    std::stable_sort(sites.begin(), sites.end(), before);
    std::vector<Pickable> result;
    for (const Found& f : entities) result.push_back(f.what);
    for (const Found& f : sites) result.push_back(f.what);
    return result;
}

// What a click selects: the topmost, or, clicking the same spot again, the one under what is
// selected now.
inline std::optional<Pickable> nextPick(const std::vector<Pickable>& under, const std::optional<Pickable>& current,
                                        bool sameSpot) {
    if (under.empty()) return std::nullopt;
    if (sameSpot && current) {
        const auto found = std::find(under.begin(), under.end(), *current);
        if (found != under.end()) return under[static_cast<std::size_t>(found - under.begin() + 1) % under.size()];
    }
    return under.front();
}

}  // namespace viewer
