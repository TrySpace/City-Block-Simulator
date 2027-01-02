// Path finding on a map: a grid of cells that are blocked, paved or open.
//
// Long walks go to a limited set of destinations (doors, points of interest), so each of
// those gets a flow field, made once when first needed: every cell knows its next step. Any
// other walk is searched with A*. Both are then straightened where nothing is in the way.
// Integer maths throughout, and fixed tie breaking, so that every machine finds the same way.
#pragma once

#include <cstdint>
#include <vector>

#include "sim/map.h"
#include "sim/player.h"
#include "sim/taxonomy.h"
#include "sim/types.h"

namespace sim {

class Nav {
public:
    Nav(const MapData& map, const Taxonomy& types);

    std::int32_t cellSize() const { return cell_; }
    int floors() const { return floors_; }
    int lowest() const { return lowest_; }  // the floor the first layer is
    bool blocked(const Vec3i& p) const { return costOf(indexOf(p)) == 0; }
    // What has been dropped in the way, for the searches that follow, until rest(). The flow
    // fields are made without it: a way that would run into something is searched instead.
    void avoid(const std::vector<Obstacle>& rocks) const;
    void rest() const { avoiding_ = false; }
    // Whether there is any way between the two, with what is being avoided in the way.
    bool joined(const Vec3i& from, const Vec3i& to) const;
    bool paved(const Vec3i& p) const { return cost_[indexOf(p)] == kPaved; }
    // The point itself if it is free, else the centre of the nearest free cell.
    Vec3i freeNear(const Vec3i& p) const;
    // True if the straight line between the points crosses nothing solid.
    bool clear(const Vec3i& from, const Vec3i& to) const { return clearWithin(from, to, kOpen); }
    // The last free point on the way from `from` to `to`.
    Vec3i stopBefore(const Vec3i& from, const Vec3i& to) const;

    // The way from `from` to `to`, without `from`, ending at `to`. Vehicles keep to roads.
    std::vector<Vec3i> path(const Vec3i& from, const Vec3i& to, bool vehicle = false) const;

    // Registers a destination that many will walk to, and finds one near a point (or -1).
    int addAnchor(const Vec3i& at);
    int anchorNear(const Vec3i& at, std::int32_t reach) const;
    int anchors() const { return static_cast<int>(anchors_.size()); }
    const Vec3i& anchor(int number) const { return anchors_[static_cast<std::size_t>(number)]; }
    // The way from `from` to an anchor, without `from`.
    std::vector<Vec3i> pathToAnchor(const Vec3i& from, int number) const;

private:
    static constexpr std::uint8_t kPaved = 10, kFootway = 11, kOpen = 14;

    static constexpr std::uint32_t kNone = 0xFFFFFFFF;

    std::size_t indexOf(const Vec3i& p) const;
    std::uint8_t costOf(std::size_t index) const {
        return avoiding_ && under_[index] ? 0 : cost_[index];
    }
    const std::vector<std::uint32_t>& areas() const;  // which cells reach each other
    // Calls `visit(cell, steps, step)` for every cell one step away; `step` is 0..7 for the
    // eight directions, 9 up a floor and 10 down one.
    template <typename Visit>
    void neighbours(std::size_t here, Visit visit) const;
    Vec3i centreOf(std::size_t index) const;
    std::size_t nearestFree(std::size_t index) const;
    bool clearWithin(const Vec3i& from, const Vec3i& to, std::uint8_t worst) const;
    const std::vector<std::uint8_t>& field(int number) const;
    std::vector<Vec3i> straighten(const Vec3i& from, const std::vector<std::size_t>& cells, const Vec3i& to) const;

    std::int32_t cell_ = 500, side_ = 1, floors_ = 1, edge_ = 0;
    int lowest_ = 0;
    std::size_t layer_ = 1;  // cells per floor
    std::vector<std::uint32_t> up_, down_;  // per cell, where its stairs or lift lead, or kNone
    std::vector<std::uint8_t> cost_;  // per cell: 0 blocked, else the price of crossing it
    std::vector<Vec3i> anchors_;
    // What is being avoided: the rocks, the cells under them, and what that leaves connected.
    // Made again only when the rocks change.
    mutable std::vector<Obstacle> rocks_;
    mutable std::vector<std::uint8_t> under_;
    mutable std::vector<std::uint32_t> areas_;
    mutable bool avoiding_ = false;
    mutable std::vector<std::vector<std::uint8_t>> fields_;  // per anchor: direction to step, per cell
    // Working memory of a search, kept so that it is not allocated every time.
    mutable std::vector<std::uint32_t> best_, mark_;
    mutable std::vector<std::uint32_t> from_;
    mutable std::uint32_t search_ = 0;
};

}  // namespace sim
