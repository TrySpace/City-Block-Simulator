// Who does what where: a position and a pay level for everyone with a job, and a name for
// every workplace. All of it follows from the seed and the world and changes nothing in how
// a loop plays, so it is not part of the state.
#include <algorithm>
#include <array>
#include <map>

#include "sim/random.h"
#include "sim/simulation.h"

namespace sim {

namespace {

std::uint64_t drawn(std::uint64_t seed, std::uint64_t salt, std::uint64_t what) {
    return Random(seed ^ salt ^ (what * 0x9E3779B97F4A7C15ULL)).next();
}

}  // namespace

PayLevel payOf(Position position) {
    switch (position) {
        case Position::Ceo:
        case Position::Manager: return PayLevel::High;
        case Position::Specialist: return PayLevel::Middle;
        case Position::Staff:
        case Position::Assistant: break;
    }
    return PayLevel::Low;
}

void Simulation::makeJobs() {
    jobs_.assign(entities_.size(), std::nullopt);
    std::map<int, std::vector<std::size_t>> staff;  // by company
    for (std::size_t i = 0; i < entities_.size(); ++i) {
        if (entities_[i].kind != EntityKind::Npc) continue;
        const TypeInfo& type = (*types_)[entities_[i].type];
        if (type.day[static_cast<std::size_t>(Activity::Working)] == 0) continue;
        if (type.atHome) {  // on their own account
            jobs_[i] = Job{Position::Specialist, -1};
            continue;
        }
        const int place = regularPlaceOf(i, Role::Work);
        if (place < 0) continue;
        const auto p = static_cast<std::size_t>(place);
        staff[p < placeThing_.size() ? placeThing_[p] : place].push_back(i);
    }
    // A level's written positions stand, whatever the draw would have made of them.
    const auto written = [&] {
        for (std::size_t i = 0; i < entities_.size(); ++i) {
            const CastMember* member = castOf(i);
            if (member && member->position && jobs_[i]) jobs_[i]->position = *member->position;
        }
    };
    for (auto& [company, people] : staff) {
        // In an order of its own, so that who leads is not simply who comes first.
        std::stable_sort(people.begin(), people.end(), [&](std::size_t a, std::size_t b) {
            return drawn(config_.seed, 0x50B5, a) < drawn(config_.seed, 0x50B5, b);
        });
        const std::size_t count = people.size();
        const std::size_t managers = count >= 3 ? std::max<std::size_t>(1, count / 7) : 0;
        const std::size_t assistants = count / 8, specialists = count * 3 / 10;
        for (std::size_t n = 0; n < count; ++n) {
            const Position position = n == 0                                          ? Position::Ceo
                                      : n <= managers                                 ? Position::Manager
                                      : n <= managers + assistants                    ? Position::Assistant
                                      : n <= managers + assistants + specialists      ? Position::Specialist
                                                                                      : Position::Staff;
            jobs_[people[n]] = Job{position, company};
        }
    }
    written();
}

std::string Simulation::companyName(int company) const {
    if (company < 0) return {};
    const MapData* data = map();
    // A name given to the building in its map wins.
    if (data && static_cast<std::size_t>(company) < data->things.size() &&
        !data->things[static_cast<std::size_t>(company)].name.empty()) {
        return data->things[static_cast<std::size_t>(company)].name;
    }
    // A public body goes by what it is.
    if (data && static_cast<std::size_t>(company) < data->things.size()) {
        const std::uint8_t type = data->things[static_cast<std::size_t>(company)].type;
        if (types_->isA(type, types_->find("civic"))) return (*types_)[type].name;
    }
    static constexpr std::array<const char*, 24> kFirst = {
        "Northwind", "Bluebird", "Harbour", "Copper", "Summit", "Juniper", "Lantern", "Meridian",
        "Foxglove",  "Granite",  "Orbit",   "Willow", "Anchor", "Cobalt",  "Maple",   "Quarry",
        "Saffron",   "Beacon",   "Tidal",   "Falcon", "Ember",  "Linden",  "Pioneer", "Vantage"};
    static constexpr std::array<const char*, 12> kSecond = {
        "Logistics", "Labs", "& Sons", "Insurance", "Foods", "Systems",
        "Partners",  "Print", "Studio", "Supply",   "Bank",  "Works"};
    // Which number of workplace this is, so that no two of the first 24 share a first word.
    std::size_t number = 0;
    for (int other = 0; data && other < company && static_cast<std::size_t>(other) < data->things.size(); ++other) {
        number += (*types_)[data->things[static_cast<std::size_t>(other)].type].role == Role::Work;
    }
    if (!data) number = static_cast<std::size_t>(company);
    const std::uint64_t start = drawn(config_.seed, 0xC0, 0);
    const std::size_t first = (start + number) % kFirst.size();
    const std::size_t second = drawn(config_.seed, 0xC1, number) % kSecond.size();
    return std::string(kFirst[first]) + " " + kSecond[second];
}

}  // namespace sim
