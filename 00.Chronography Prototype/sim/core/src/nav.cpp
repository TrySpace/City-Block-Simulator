#include "sim/nav.h"

#include <algorithm>
#include <functional>
#include <queue>

#include "sim/routes.h"

namespace sim {
namespace {

// The eight steps from a cell. A direction and its opposite differ by 4.
constexpr int kStepX[8] = {1, 1, 0, -1, -1, -1, 0, 1};
constexpr int kStepY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
constexpr std::uint8_t kNoStep = 8;
constexpr std::int32_t kBody = 300;  // how far walkers stay from solid things, mm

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
    cell_ = std::max(500, edge / 300);
    side_ = (edge + cell_ - 1) / cell_;
    cost_.assign(static_cast<std::size_t>(side_) * side_, kOpen);
    // Roads first, then whatever is solid on top.
    for (const bool solidPass : {false, true}) {
        for (const MapThing& thing : map.things) {
            const TypeInfo& type = types[thing.type];
            if (solidPass ? !type.solid : !type.paved) continue;
            const std::int32_t margin = solidPass ? kBody : 0;
            // The cells a piece could touch, then a test of each cell's centre.
            const auto cover = [&](Vec3i low, Vec3i high, const auto& inside) {
                const int x0 = std::max(0, low.x / cell_), x1 = std::min(side_ - 1, high.x / cell_);
                const int y0 = std::max(0, low.y / cell_), y1 = std::min(side_ - 1, high.y / cell_);
                for (int y = y0; y <= y1; ++y) {
                    for (int x = x0; x <= x1; ++x) {
                        const auto i = static_cast<std::size_t>(y) * side_ + x;
                        if (inside(centreOf(i))) cost_[i] = solidPass ? 0 : kPaved;
                    }
                }
            };
            if (thing.shape == Shape::Box) {
                const Vec3i h{thing.half.x + margin, thing.half.y + margin, 0};
                cover({thing.at.x - h.x, thing.at.y - h.y, 0}, {thing.at.x + h.x, thing.at.y + h.y, 0},
                      [&](const Vec3i& p) { return std::abs(p.x - thing.at.x) <= h.x && std::abs(p.y - thing.at.y) <= h.y; });
            } else if (thing.shape == Shape::Circle) {
                const std::int32_t r = thing.radius + margin;
                cover({thing.at.x - r, thing.at.y - r, 0}, {thing.at.x + r, thing.at.y + r, 0},
                      [&](const Vec3i& p) { return distance(p, thing.at) <= r; });
            } else {
                // A thin wall must still close off the cells it runs between.
                const std::int64_t r = std::max<std::int64_t>(thing.radius + margin, cell_ * 3 / 4);
                for (std::size_t s = 1; s < thing.points.size(); ++s) {
                    const Vec3i a = thing.points[s - 1], b = thing.points[s];
                    const auto reach = static_cast<std::int32_t>(r);
                    cover({std::min(a.x, b.x) - reach, std::min(a.y, b.y) - reach, 0},
                          {std::max(a.x, b.x) + reach, std::max(a.y, b.y) + reach, 0},
                          [&](const Vec3i& p) { return toSegment(p, a, b) <= r * r; });
                }
            }
        }
    }
}

std::size_t Nav::indexOf(const Vec3i& p) const {
    const int x = std::clamp(p.x / cell_, 0, side_ - 1), y = std::clamp(p.y / cell_, 0, side_ - 1);
    return static_cast<std::size_t>(y) * side_ + x;
}

Vec3i Nav::centreOf(std::size_t index) const {
    const int x = static_cast<int>(index % side_), y = static_cast<int>(index / side_);
    return {x * cell_ + cell_ / 2, y * cell_ + cell_ / 2, 0};
}

std::size_t Nav::nearestFree(std::size_t index) const {
    if (cost_[index] != 0) return index;
    const int x = static_cast<int>(index % side_), y = static_cast<int>(index / side_);
    for (int ring = 1; ring < side_; ++ring) {
        for (int dy = -ring; dy <= ring; ++dy) {
            for (int dx = -ring; dx <= ring; dx += std::abs(dy) == ring ? 1 : 2 * ring) {
                const int nx = x + dx, ny = y + dy;
                if (nx < 0 || ny < 0 || nx >= side_ || ny >= side_) continue;
                const auto i = static_cast<std::size_t>(ny) * side_ + nx;
                if (cost_[i] != 0) return i;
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
    const std::int64_t length = distance(from, to);
    const std::int64_t steps = length / (cell_ / 2) + 1;
    for (std::int64_t s = 0; s <= steps; ++s) {
        const Vec3i p{static_cast<std::int32_t>(from.x + (static_cast<std::int64_t>(to.x) - from.x) * s / steps),
                      static_cast<std::int32_t>(from.y + (static_cast<std::int64_t>(to.y) - from.y) * s / steps), 0};
        const std::uint8_t cost = cost_[indexOf(p)];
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
    // A short walk with nothing in the way needs no search.
    if (!vehicle && distance(from, to) < 12'000 && clear(from, to)) return {to};
    if (best_.size() != cost_.size()) {
        best_.assign(cost_.size(), 0);
        mark_.assign(cost_.size(), 0);
        from_.assign(cost_.size(), kNoStep);
    }
    ++search_;
    const int gx = static_cast<int>(goal % side_), gy = static_cast<int>(goal / side_);
    const auto price = [&](std::uint8_t cost) -> std::uint32_t { return vehicle && cost != kPaved ? 60 : cost; };
    const auto guess = [&](int x, int y) {
        const int dx = std::abs(x - gx), dy = std::abs(y - gy);
        return static_cast<std::uint32_t>(kPaved * (10 * std::max(dx, dy) + 4 * std::min(dx, dy)));
    };
    Queue open;
    best_[start] = 0;
    mark_[start] = search_;
    from_[start] = kNoStep;
    open.push(entry(guess(static_cast<int>(start % side_), static_cast<int>(start / side_)), start));
    bool found = false;
    while (!open.empty()) {
        const std::uint64_t top = open.top();
        open.pop();
        const auto here = static_cast<std::size_t>(top & 0xFFFFFF);
        if (here == goal) {
            found = true;
            break;
        }
        const int x = static_cast<int>(here % side_), y = static_cast<int>(here / side_);
        if ((top >> 24) > best_[here] + guess(x, y)) continue;  // an outdated entry
        for (int d = 0; d < 8; ++d) {
            const int nx = x + kStepX[d], ny = y + kStepY[d];
            if (nx < 0 || ny < 0 || nx >= side_ || ny >= side_) continue;
            const auto next = static_cast<std::size_t>(ny) * side_ + nx;
            if (cost_[next] == 0) continue;
            // No squeezing diagonally between two solid corners.
            if ((d & 1) && (cost_[here + kStepX[d]] == 0 || cost_[next - kStepX[d]] == 0)) continue;
            const std::uint32_t total = best_[here] + price(cost_[next]) * ((d & 1) ? 14 : 10);
            if (mark_[next] == search_ && best_[next] <= total) continue;
            mark_[next] = search_;
            best_[next] = total;
            from_[next] = static_cast<std::uint8_t>(d);
            open.push(entry(total + guess(nx, ny), next));
        }
    }
    if (!found) return {to};  // walled in: go straight, as a ghost would
    std::vector<std::size_t> cells;
    for (std::size_t at = goal; at != start;) {
        cells.push_back(at);
        const std::uint8_t d = from_[at];
        at = static_cast<std::size_t>(static_cast<std::int64_t>(at) - kStepX[d] - kStepY[d] * side_);
    }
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
        const int x = static_cast<int>(here % side_), y = static_cast<int>(here / side_);
        for (int d = 0; d < 8; ++d) {
            const int nx = x + kStepX[d], ny = y + kStepY[d];
            if (nx < 0 || ny < 0 || nx >= side_ || ny >= side_) continue;
            const auto next = static_cast<std::size_t>(ny) * side_ + nx;
            if (cost_[next] == 0) continue;
            if ((d & 1) && (cost_[here + kStepX[d]] == 0 || cost_[next - kStepX[d]] == 0)) continue;
            const std::uint32_t through = total[here] + cost_[here] * ((d & 1) ? 14 : 10);
            if (through >= total[next]) continue;
            total[next] = through;
            steps[next] = static_cast<std::uint8_t>((d + 4) % 8);
            open.push(entry(through, next));
        }
    }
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
        at = static_cast<std::size_t>(static_cast<std::int64_t>(at) + kStepX[d] + kStepY[d] * side_);
        cells.push_back(at);
    }
    if (at != goal || cells.empty()) return {to};
    return straighten(from, cells, to);
}

}  // namespace sim
