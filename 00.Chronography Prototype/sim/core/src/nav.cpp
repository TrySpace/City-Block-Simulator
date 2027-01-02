#include "sim/nav.h"

#include <algorithm>
#include <functional>
#include <queue>
#include <utility>

#include "sim/routes.h"

namespace sim {
namespace {

// The eight steps from a cell. A direction and its opposite differ by 4.
constexpr int kStepX[8] = {1, 1, 0, -1, -1, -1, 0, 1};
constexpr int kStepY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
constexpr std::uint8_t kNoStep = 8;
constexpr std::int32_t kBody = 300;  // how far walkers stay from solid things, mm
constexpr std::int32_t kBerth = 600;  // and from what is dropped, so that a rounded corner still misses it

using Queue = std::priority_queue<std::uint64_t, std::vector<std::uint64_t>, std::greater<>>;
// Priority in the high bits and the cell in the low ones: equal priorities order by cell.
std::uint64_t entry(std::uint32_t priority, std::size_t cell) {
    return static_cast<std::uint64_t>(priority) << 24 | cell;
}

// Squared distance from p to the segment a-b.
std::int64_t toSegment(const Vec3i& p, const Vec3i& a, const Vec3i& b) {
    const std::int64_t dx = b.x - a.x, dy = b.y - a.y, px = p.x - a.x, py = p.y - a.y;
    const std::int64_t length = dx * dx + dy * dy;
    const std::int64_t along = length == 0 ? 0 : std::clamp<std::int64_t>(px * dx + py * dy, 0, length);
    const std::int64_t x = px - (length == 0 ? 0 : dx * along / length);
    const std::int64_t y = py - (length == 0 ? 0 : dy * along / length);
    return x * x + y * y;
}

}  // namespace

Nav::Nav(const MapData& map, const Taxonomy& types) {
    const std::int32_t edge = map.sizeMetres * 1000;
    edge_ = edge;
    cell_ = std::max(500, edge / 300);
    side_ = (edge + cell_ - 1) / cell_;
    floors_ = map.floors();
    lowest_ = map.lowest();
    layer_ = static_cast<std::size_t>(side_) * side_;
    cost_.assign(layer_ * floors_, 0);
    // The ground is open unless something is in the way; other floors only where something is.
    const auto ground = cost_.begin() + static_cast<std::ptrdiff_t>(layer_ * static_cast<std::size_t>(-lowest_));
    std::fill(ground, ground + static_cast<std::ptrdiff_t>(layer_), kOpen);

    // Gives every cell of a floor whose centre passes the test a price.
    const auto cover = [&](int floor, Vec3i low, Vec3i high, std::uint8_t price, const auto& inside) {
        const int x0 = std::max(0, low.x / cell_), x1 = std::min(side_ - 1, high.x / cell_);
        const int y0 = std::max(0, low.y / cell_), y1 = std::min(side_ - 1, high.y / cell_);
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                const auto i = (floor - lowest_) * layer_ + static_cast<std::size_t>(y) * side_ + x;
                if (inside(centreOf(i))) cost_[i] = price;
            }
        }
    };
    const auto rectangle = [&](int floor, const Vec3i& at, std::int32_t hx, std::int32_t hy, std::uint8_t price) {
        if (hx <= 0 || hy <= 0) return;
        cover(floor, {at.x - hx, at.y - hy, 0}, {at.x + hx, at.y + hy, 0}, price,
              [&](const Vec3i& p) { return std::abs(p.x - at.x) <= hx && std::abs(p.y - at.y) <= hy; });
    };
    const auto segment = [&](int floor, const Vec3i& a, const Vec3i& b, std::int64_t r, std::uint8_t price) {
        // A thin wall must still close off the cells it runs between.
        r = std::max<std::int64_t>(r, cell_ * 3 / 4);
        const auto reach = static_cast<std::int32_t>(r);
        cover(floor, {std::min(a.x, b.x) - reach, std::min(a.y, b.y) - reach, 0},
              {std::max(a.x, b.x) + reach, std::max(a.y, b.y) + reach, 0}, price,
              [&](const Vec3i& p) { return toSegment(p, a, b) <= r * r; });
    };

    // Footpaths, then roads, then whatever is solid, then the bridges across it, then the
    // inside of buildings that can be entered.
    const auto lay = [&](const MapThing& thing, std::int32_t margin, std::uint8_t price) {
        const int floor = thing.level;
        if (thing.shape == Shape::Box) {
            rectangle(floor, thing.at, thing.half.x + margin, thing.half.y + margin, price);
        } else if (thing.shape == Shape::Circle) {
            const std::int32_t r = thing.radius + margin;
            cover(floor, {thing.at.x - r, thing.at.y - r, 0}, {thing.at.x + r, thing.at.y + r, 0}, price,
                  [&](const Vec3i& p) { return distance(p, thing.at) <= r; });
        } else {
            for (std::size_t s = 1; s < thing.points.size(); ++s) {
                segment(floor, thing.points[s - 1], thing.points[s], thing.radius + margin, price);
            }
        }
    };
    // Upstairs and in a cellar there is floor where something walkable is written.
    for (const MapThing& thing : map.things) {
        const TypeInfo& type = types[thing.type];
        if (thing.level != 0 && thing.floors == 0 && !type.solid && !type.climb) lay(thing, 0, kOpen);
    }
    enum class Pass { Footways, Roads, Solid, Bridges };
    for (const Pass pass : {Pass::Footways, Pass::Roads, Pass::Solid, Pass::Bridges}) {
        for (const MapThing& thing : map.things) {
            const TypeInfo& type = types[thing.type];
            if (thing.floors > 0) continue;
            if (pass == Pass::Footways && type.footway && !type.over) lay(thing, 0, kFootway);
            if (pass == Pass::Roads && type.paved && !type.over) lay(thing, 0, kPaved);
            if (pass == Pass::Solid && type.solid) lay(thing, kBody, 0);
            if (pass == Pass::Bridges && type.over) lay(thing, 0, type.paved ? kPaved : kFootway);
        }
    }
    for (const MapThing& thing : map.things) {
        const std::int32_t hx = thing.half.x, hy = thing.half.y, x = thing.at.x, y = thing.at.y;
        for (int floor = 0; floor < thing.floors; ++floor) {
            rectangle(floor, thing.at, hx, hy, kOpen);
            const Vec3i nw{x - hx, y - hy, 0}, ne{x + hx, y - hy, 0}, sw{x - hx, y + hy, 0}, se{x + hx, y + hy, 0};
            segment(floor, nw, sw, kWall / 2, 0);
            segment(floor, ne, se, kWall / 2, 0);
            // North and south walls; on the ground floor each has a doorway.
            for (const std::int32_t wall : {y - hy, y + hy}) {
                if (floor > 0) {
                    segment(floor, {x - hx, wall, 0}, {x + hx, wall, 0}, kWall / 2, 0);
                } else {
                    segment(floor, {x - hx, wall, 0}, {x - kDoorWidth / 2, wall, 0}, kWall / 2, 0);
                    segment(floor, {x + kDoorWidth / 2, wall, 0}, {x + hx, wall, 0}, kWall / 2, 0);
                }
            }
        }
    }
    if (floors_ == 1) return;
    up_.assign(cost_.size(), kNone);
    down_.assign(cost_.size(), kNone);
    for (const MapThing& thing : map.things) {
        if (!types[thing.type].climb || thing.points.size() < 2 || thing.level + 1 >= lowest_ + floors_) continue;
        const Vec3i a{thing.points.front().x, thing.points.front().y, thing.level * kFloorHeight};
        const Vec3i b{thing.points.back().x, thing.points.back().y, (thing.level + 1) * kFloorHeight};
        const std::size_t low = indexOf(a), high = indexOf(b);
        if (cost_[low] == 0 || cost_[high] == 0) continue;
        up_[low] = static_cast<std::uint32_t>(high);
        down_[high] = static_cast<std::uint32_t>(low);
    }
}

std::size_t Nav::indexOf(const Vec3i& p) const {
    const int x = std::clamp(p.x / cell_, 0, side_ - 1), y = std::clamp(p.y / cell_, 0, side_ - 1);
    const int floor = std::clamp(floorOf(p) - lowest_, 0, floors_ - 1);
    return floor * layer_ + static_cast<std::size_t>(y) * side_ + x;
}

void Nav::avoid(const std::vector<Obstacle>& rocks) const {
    avoiding_ = true;
    const auto same = [](const Obstacle& a, const Obstacle& b) { return a.at == b.at && a.radius == b.radius; };
    if (!under_.empty() && std::equal(rocks.begin(), rocks.end(), rocks_.begin(), rocks_.end(), same)) return;
    rocks_ = rocks;
    areas_.clear();
    under_.assign(cost_.size(), 0);
    for (const Obstacle& o : rocks_) {
        const int floor = floorOf(o.at) - lowest_;
        if (floor < 0 || floor >= floors_) continue;
        const std::int64_t r = o.radius + kBerth;
        const auto reach = static_cast<std::int32_t>(r);
        const int x0 = std::max(0, (o.at.x - reach) / cell_), x1 = std::min(side_ - 1, (o.at.x + reach) / cell_);
        const int y0 = std::max(0, (o.at.y - reach) / cell_), y1 = std::min(side_ - 1, (o.at.y + reach) / cell_);
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                const auto i = floor * layer_ + static_cast<std::size_t>(y) * side_ + x;
                const Vec3i p = centreOf(i);
                const std::int64_t dx = p.x - o.at.x, dy = p.y - o.at.y;
                if (dx * dx + dy * dy < r * r) under_[i] = 1;
            }
        }
    }
}

const std::vector<std::uint32_t>& Nav::areas() const {
    if (!areas_.empty()) return areas_;
    areas_.assign(cost_.size(), 0);
    std::vector<std::size_t> open;
    std::uint32_t number = 0;
    for (std::size_t first = 0; first < cost_.size(); ++first) {
        if (areas_[first] != 0 || costOf(first) == 0) continue;
        areas_[first] = ++number;
        open.push_back(first);
        while (!open.empty()) {
            const std::size_t here = open.back();
            open.pop_back();
            neighbours(here, [&](std::size_t next, std::uint32_t, std::uint8_t) {
                if (areas_[next] != 0) return;
                areas_[next] = number;
                open.push_back(next);
            });
        }
    }
    return areas_;
}

bool Nav::joined(const Vec3i& from, const Vec3i& to) const {
    if (avoiding_ && under_[indexOf(to)]) return false;
    return areas()[nearestFree(indexOf(from))] == areas()[nearestFree(indexOf(to))];
}

Vec3i Nav::centreOf(std::size_t index) const {
    const auto floor = static_cast<int>(index / layer_);
    const auto flat = index % layer_;
    const int x = static_cast<int>(flat % side_), y = static_cast<int>(flat / side_);
    // The last cells may reach over the edge of the map.
    return {std::min(edge_, x * cell_ + cell_ / 2), std::min(edge_, y * cell_ + cell_ / 2), (floor + lowest_) * kFloorHeight};
}

template <typename Visit>
void Nav::neighbours(std::size_t here, Visit visit) const {
    const std::size_t base = here / layer_ * layer_, flat = here - base;
    const int x = static_cast<int>(flat % side_), y = static_cast<int>(flat / side_);
    for (int d = 0; d < 8; ++d) {
        const int nx = x + kStepX[d], ny = y + kStepY[d];
        if (nx < 0 || ny < 0 || nx >= side_ || ny >= side_) continue;
        const auto next = base + static_cast<std::size_t>(ny) * side_ + nx;
        if (costOf(next) == 0) continue;
        // No squeezing diagonally between two solid corners.
        if ((d & 1) && (costOf(here + kStepX[d]) == 0 || costOf(next - kStepX[d]) == 0)) continue;
        visit(next, (d & 1) ? 14u : 10u, static_cast<std::uint8_t>(d));
    }
    if (up_.empty()) return;
    // A flight counts as so many cells of walking.
    const auto flight = static_cast<std::uint32_t>(10 * kFloorHeight / cell_);
    if (up_[here] != kNone) visit(static_cast<std::size_t>(up_[here]), flight, std::uint8_t{9});
    if (down_[here] != kNone) visit(static_cast<std::size_t>(down_[here]), flight, std::uint8_t{10});
}

std::size_t Nav::nearestFree(std::size_t index) const {
    if (costOf(index) != 0) return index;
    const std::size_t base = index / layer_ * layer_, flat = index - base;
    const int x = static_cast<int>(flat % side_), y = static_cast<int>(flat / side_);
    for (int ring = 1; ring < side_; ++ring) {
        for (int dy = -ring; dy <= ring; ++dy) {
            for (int dx = -ring; dx <= ring; dx += std::abs(dy) == ring ? 1 : 2 * ring) {
                const int nx = x + dx, ny = y + dy;
                if (nx < 0 || ny < 0 || nx >= side_ || ny >= side_) continue;
                const auto i = base + static_cast<std::size_t>(ny) * side_ + nx;
                if (costOf(i) != 0) return i;
            }
        }
    }
    return index;
}

Vec3i Nav::freeNear(const Vec3i& p) const {
    if (!blocked(p)) return p;
    return centreOf(nearestFree(indexOf(p)));
}

bool Nav::clearWithin(const Vec3i& from, const Vec3i& to, std::uint8_t worst) const {
    if (floorOf(from) != floorOf(to)) return false;
    const std::int64_t length = distance(from, to);
    const std::int64_t steps = length / (cell_ / 2) + 1;
    for (std::int64_t s = 0; s <= steps; ++s) {
        const Vec3i p{static_cast<std::int32_t>(from.x + (static_cast<std::int64_t>(to.x) - from.x) * s / steps),
                      static_cast<std::int32_t>(from.y + (static_cast<std::int64_t>(to.y) - from.y) * s / steps), from.z};
        const std::uint8_t cost = costOf(indexOf(p));
        if (cost == 0 || cost > worst) return false;
    }
    return true;
}

Vec3i Nav::stopBefore(const Vec3i& from, const Vec3i& to) const {
    const std::int64_t length = distance(from, to);
    const std::int64_t steps = length / (cell_ / 2) + 1;
    Vec3i last = from;
    for (std::int64_t s = 1; s <= steps; ++s) {
        const Vec3i p{static_cast<std::int32_t>(from.x + (static_cast<std::int64_t>(to.x) - from.x) * s / steps),
                      static_cast<std::int32_t>(from.y + (static_cast<std::int64_t>(to.y) - from.y) * s / steps), from.z};
        if (blocked(p)) break;
        last = p;
    }
    return last;
}

// Cuts the corners out of a way given as cells: from each point, head straight for the
// furthest one in view, without leaving a road for open ground.
std::vector<Vec3i> Nav::straighten(const Vec3i& from, const std::vector<std::size_t>& cells, const Vec3i& to) const {
    constexpr std::size_t kLook = 48;  // how many cells ahead are tried
    std::vector<Vec3i> points;
    Vec3i here = from;
    std::size_t at = 0;
    while (at < cells.size()) {
        std::size_t next = at;
        std::uint8_t worst = cost_[cells[at]];
        for (std::size_t ahead = at + 1; ahead < cells.size() && ahead <= at + kLook; ++ahead) {
            if (cells[ahead] / layer_ != cells[at] / layer_) break;  // stairs are taken one by one
            worst = std::max(worst, cost_[cells[ahead]]);
            if (clearWithin(here, ahead + 1 == cells.size() ? to : centreOf(cells[ahead]), worst)) next = ahead;
        }
        here = next + 1 == cells.size() ? to : centreOf(cells[next]);
        points.push_back(here);
        at = next + 1;
    }
    if (points.empty() || points.back() != to) points.push_back(to);
    return points;
}

std::vector<Vec3i> Nav::path(const Vec3i& from, const Vec3i& to, bool vehicle) const {
    const std::size_t start = nearestFree(indexOf(from)), goal = nearestFree(indexOf(to));
    if (start == goal) return {to};
    // No way at all is known without searching the whole map for one.
    if (avoiding_ && !joined(from, to)) return {to};
    // A short walk with nothing in the way needs no search.
    if (!vehicle && distance(from, to) < 12'000 && clear(from, to)) return {to};
    if (best_.size() != cost_.size()) {
        best_.assign(cost_.size(), 0);
        mark_.assign(cost_.size(), 0);
        from_.assign(cost_.size(), kNone);
    }
    ++search_;
    const int gx = static_cast<int>(goal % layer_ % side_), gy = static_cast<int>(goal % layer_ / side_);
    const auto price = [&](std::uint8_t cost) -> std::uint32_t { return vehicle && cost != kPaved ? 60 : cost; };
    const auto guess = [&](std::size_t cell) {
        const int dx = std::abs(static_cast<int>(cell % layer_ % side_) - gx);
        const int dy = std::abs(static_cast<int>(cell % layer_ / side_) - gy);
        return static_cast<std::uint32_t>(kPaved * (10 * std::max(dx, dy) + 4 * std::min(dx, dy)));
    };
    Queue open;
    best_[start] = 0;
    mark_[start] = search_;
    open.push(entry(guess(start), start));
    bool found = false;
    while (!open.empty()) {
        const std::uint64_t top = open.top();
        open.pop();
        const auto here = static_cast<std::size_t>(top & 0xFFFFFF);
        if (here == goal) {
            found = true;
            break;
        }
        if ((top >> 24) > best_[here] + guess(here)) continue;  // an outdated entry
        neighbours(here, [&](std::size_t next, std::uint32_t steps, std::uint8_t) {
            const std::uint32_t total = best_[here] + price(cost_[next]) * steps;
            if (mark_[next] == search_ && best_[next] <= total) return;
            mark_[next] = search_;
            best_[next] = total;
            from_[next] = static_cast<std::uint32_t>(here);
            open.push(entry(total + guess(next), next));
        });
    }
    if (!found) return {to};  // walled in: go straight, as a ghost would
    std::vector<std::size_t> cells;
    for (std::size_t at = goal; at != start; at = from_[at]) cells.push_back(at);
    std::reverse(cells.begin(), cells.end());
    return straighten(from, cells, to);
}

int Nav::addAnchor(const Vec3i& at) {
    anchors_.push_back(at);
    fields_.emplace_back();
    return static_cast<int>(anchors_.size()) - 1;
}

int Nav::anchorNear(const Vec3i& at, std::int32_t reach) const {
    int best = -1;
    std::int64_t nearest = reach;
    for (std::size_t i = 0; i < anchors_.size(); ++i) {
        if (floorOf(anchors_[i]) != floorOf(at)) continue;
        const std::int64_t away = distance(at, anchors_[i]);
        if (away <= nearest) {
            nearest = away;
            best = static_cast<int>(i);
        }
    }
    return best;
}

// Dijkstra outwards from the destination: each cell remembers the step back towards it.
const std::vector<std::uint8_t>& Nav::field(int number) const {
    auto& steps = fields_[static_cast<std::size_t>(number)];
    if (!steps.empty()) return steps;
    // The field is kept, so it is made of the map alone.
    const bool avoiding = std::exchange(avoiding_, false);
    steps.assign(cost_.size(), kNoStep);
    std::vector<std::uint32_t> total(cost_.size(), 0xFFFFFFFF);
    const std::size_t goal = nearestFree(indexOf(anchors_[static_cast<std::size_t>(number)]));
    Queue open;
    total[goal] = 0;
    open.push(entry(0, goal));
    while (!open.empty()) {
        const std::uint64_t top = open.top();
        open.pop();
        const auto here = static_cast<std::size_t>(top & 0xFFFFFF);
        if ((top >> 24) > total[here]) continue;
        neighbours(here, [&](std::size_t next, std::uint32_t length, std::uint8_t step) {
            const std::uint32_t through = total[here] + cost_[here] * length;
            if (through >= total[next]) return;
            total[next] = through;
            // The step that leads back: the opposite direction, or the stairs the other way.
            steps[next] = static_cast<std::uint8_t>(step < 8 ? (step + 4) % 8 : 19 - step);
            open.push(entry(through, next));
        });
    }
    avoiding_ = avoiding;
    return steps;
}

std::vector<Vec3i> Nav::pathToAnchor(const Vec3i& from, int number) const {
    const Vec3i to = anchor(number);
    if (distance(from, to) < 12'000 && clear(from, to)) return {to};
    const auto& steps = field(number);
    std::size_t at = nearestFree(indexOf(from));
    const std::size_t goal = nearestFree(indexOf(to));
    std::vector<std::size_t> cells;
    while (at != goal && steps[at] != kNoStep) {
        const std::uint8_t d = steps[at];
        if (d == 9) at = up_[at];
        else if (d == 10) at = down_[at];
        else at = static_cast<std::size_t>(static_cast<std::int64_t>(at) + kStepX[d] + kStepY[d] * side_);
        cells.push_back(at);
    }
    if (at != goal || cells.empty()) return {to};
    // The usual way runs into something that has been dropped: search for another.
    if (std::any_of(cells.begin(), cells.end(), [&](std::size_t cell) { return costOf(cell) == 0; })) {
        return path(from, to);
    }
    return straighten(from, cells, to);
}

}  // namespace sim
