#pragma once

// Drawing the map: ground, paths, places, things and entities.
// Part of the viewer, which is built as one file: main.cpp includes the last of these parts,
// and each part the one before it.
#include "filter.h"

namespace {

// One-pixel lines of the map, as thick as the monitor's scale asks, in the current colour.
void mapLines(SDL_Renderer* renderer, const SDL_FPoint* points, int count) {
    if (gMap <= 1.01f) {
        SDL_RenderLines(renderer, points, count);
        return;
    }
    SDL_FColor tint{};
    SDL_GetRenderDrawColorFloat(renderer, &tint.r, &tint.g, &tint.b, &tint.a);
    for (int i = 1; i < count; ++i) {
        const SDL_FPoint from = points[i - 1], to = points[i];
        const float dx = to.x - from.x, dy = to.y - from.y;
        const float length = SDL_sqrtf(dx * dx + dy * dy);
        if (length <= 0) continue;
        // Half the width, along the line (so that corners close) and across it.
        const float ax = dx / length * gMap / 2, ay = dy / length * gMap / 2;
        const SDL_Vertex corners[4] = {{{from.x - ax - ay, from.y - ay + ax}, tint, {}},
                                       {{to.x + ax - ay, to.y + ay + ax}, tint, {}},
                                       {{to.x + ax + ay, to.y + ay - ax}, tint, {}},
                                       {{from.x - ax + ay, from.y - ay - ax}, tint, {}}};
        const int order[6] = {0, 1, 2, 0, 2, 3};
        SDL_RenderGeometry(renderer, nullptr, corners, 4, order, 6);
    }
}
void mapLine(SDL_Renderer* renderer, float x1, float y1, float x2, float y2) {
    const SDL_FPoint points[2] = {{x1, y1}, {x2, y2}};
    mapLines(renderer, points, 2);
}
void mapRect(SDL_Renderer* renderer, const SDL_FRect* r) {
    const SDL_FPoint points[5] = {{r->x, r->y}, {r->x + r->w, r->y}, {r->x + r->w, r->y + r->h}, {r->x, r->y + r->h},
                                  {r->x, r->y}};
    mapLines(renderer, points, 5);
}

void drawPattern(SDL_Renderer* renderer, const viewer::Pattern& pattern, SDL_FPoint c, float radius, SDL_Color colour) {
    SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, colour.a);
    for (const viewer::Segment& s : pattern) {
        mapLine(renderer, c.x + s.x1 * radius, c.y + s.y1 * radius, c.x + s.x2 * radius, c.y + s.y2 * radius);
    }
}

// A filled diamond, the shape reserved for the player.
void drawDiamond(SDL_Renderer* renderer, SDL_FPoint c, float r, SDL_FColor colour) {
    const SDL_Vertex corners[4] = {{{c.x, c.y - r}, colour, {}}, {{c.x + r, c.y}, colour, {}},
                                   {{c.x, c.y + r}, colour, {}}, {{c.x - r, c.y}, colour, {}}};
    const int order[6] = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(renderer, nullptr, corners, 4, order, 6);
}

void drawCircle(SDL_Renderer* renderer, SDL_FPoint c, float r) {
    constexpr int kSides = 48;
    SDL_FPoint points[kSides + 1];
    for (int i = 0; i <= kSides; ++i) {
        const float angle = 6.2831853f * static_cast<float>(i) / kSides;
        points[i] = {c.x + r * SDL_cosf(angle), c.y + r * SDL_sinf(angle)};
    }
    mapLines(renderer, points, kSides + 1);
}

// Collects lines of a chosen width and draws them all in one call.
class ThickLines {
public:
    void add(SDL_FPoint a, SDL_FPoint b, float width, SDL_Color colour) {
        const float dx = b.x - a.x, dy = b.y - a.y;
        const float length = SDL_sqrtf(dx * dx + dy * dy);
        if (length <= 0) return;
        // Half the width, at right angles to the line.
        const float nx = -dy / length * width / 2, ny = dx / length * width / 2;
        const SDL_FColor tint{colour.r / 255.0f, colour.g / 255.0f, colour.b / 255.0f, colour.a / 255.0f};
        const int first = static_cast<int>(vertices_.size());
        vertices_.push_back({{a.x + nx, a.y + ny}, tint, {}});
        vertices_.push_back({{b.x + nx, b.y + ny}, tint, {}});
        vertices_.push_back({{b.x - nx, b.y - ny}, tint, {}});
        vertices_.push_back({{a.x - nx, a.y - ny}, tint, {}});
        for (const int corner : {0, 1, 2, 0, 2, 3}) indices_.push_back(first + corner);
    }
    void draw(SDL_Renderer* renderer) {
        if (!indices_.empty()) {
            SDL_RenderGeometry(renderer, nullptr, vertices_.data(), static_cast<int>(vertices_.size()),
                               indices_.data(), static_cast<int>(indices_.size()));
        }
        vertices_.clear();
        indices_.clear();
    }
    std::size_t size() const { return vertices_.size() / 4; }

private:
    std::vector<SDL_Vertex> vertices_;
    std::vector<int> indices_;
};

// The stretches of an entity's way between two ticks, as they are to be shown: `leg(a, b,
// detour)`. The plan to its end if the whole is wanted; otherwise only what has been walked of
// it. Detours, walked while off the plan, come on top of either.
template <typename Leg>
void eachLeg(const sim::Simulation& sim, std::size_t i, std::uint32_t from, std::uint32_t to, bool whole, Leg leg, bool planned = true) {
    const auto route = sim.routeOf(i);
    const auto trail = sim.trailOf(i);
    const std::uint32_t now = sim.tick();
    auto first = static_cast<std::size_t>(
        std::upper_bound(route.begin(), route.end(), from,
                         [](std::uint32_t t, const sim::Waypoint& w) { return t < w.tick; }) -
        route.begin());
    std::size_t next = 0;  // the first trail point that may matter from here on
    for (std::size_t w = std::max<std::size_t>(first, 1); planned && w < route.size() && route[w - 1].tick < to; ++w) {
        const sim::Waypoint &a = route[w - 1], &b = route[w];
        if (whole) {
            if (!(a.position == b.position)) leg(a.position, b.position, false);
            continue;
        }
        if (a.tick >= now) break;
        const std::uint32_t end = std::min(b.tick, now);
        const auto walked = [&](std::uint32_t x, std::uint32_t y) {
            x = std::max(x, from);  // only what came after `from`
            if (x >= y || a.position == b.position) return;
            leg(sim::tween(a, b, x), sim::tween(a, b, y), false);
        };
        // Cut out the times they were elsewhere.
        std::uint32_t at = a.tick;
        while (next < trail.size() && trail[next].tick <= at && (next + 1 >= trail.size() || trail[next + 1].starts)) ++next;
        for (std::size_t k = next; k < trail.size() && trail[k].tick < end; ++k) {
            if (k + 1 >= trail.size() || trail[k + 1].starts) continue;
            const std::uint32_t off = trail[k].tick, back = trail[k + 1].tick;
            if (back <= at) continue;
            walked(at, std::min(off, end));
            at = std::max(at, back);
        }
        walked(at, end);
    }
    for (std::size_t k = 1; k < trail.size(); ++k) {
        const auto &p = trail[k - 1], &q = trail[k];
        if (q.starts || q.tick <= from) continue;
        if (p.tick >= std::min(to, now)) break;
        if (p.at == q.at) continue;
        const sim::Vec3i end = q.tick > now ? sim::tween({p.tick, p.at}, {q.tick, q.at}, now) : q.at;
        const sim::Vec3i begin = from > p.tick ? sim::tween({p.tick, p.at}, {q.tick, q.at}, std::min(from, q.tick)) : p.at;
        if (!(begin == end)) leg(begin, end, true);
    }
}

// A detour is drawn dashed; `gone` carries the pattern on from one stretch to the next.
void addDashed(ThickLines& lines, SDL_FPoint a, SDL_FPoint b, float width, SDL_Color colour, float& gone) {
    const float dash = mapPx(7), period = mapPx(12);
    const float length = std::hypot(b.x - a.x, b.y - a.y);
    if (length <= 0) return;
    const auto at = [&](float d) { return SDL_FPoint{a.x + (b.x - a.x) * d / length, a.y + (b.y - a.y) * d / length}; };
    for (float start = -std::fmod(gone, period); start < length; start += period) {
        const float from = std::max(0.0f, start), to = std::min(length, start + dash);
        if (to > from) lines.add(at(from), at(to), width, colour);
    }
    gone += length;
}

// An entity's route, its detours dashed, and with the whole of it the line to where one off
// the plan is heading.
// The part of a planned path that is still to come, fainter than what has been walked.
void addAhead(ThickLines& lines, const MapView& view, const sim::Simulation& sim, std::size_t index, SDL_Color colour,
              float width) {
    colour.a = static_cast<Uint8>(colour.a * 2 / 5);
    eachLeg(sim, index, sim.tick(), sim.loopTicks(), true, [&](const sim::Vec3i& a, const sim::Vec3i& b, bool detour) {
        if (!detour) lines.add(view.toScreen(a), view.toScreen(b), width, colour);
    });
}

void drawPath(SDL_Renderer* renderer, const MapView& view, const sim::Simulation& sim, std::size_t index,
              SDL_Color planned, float width, bool whole, bool ahead) {
    ThickLines lines;
    float gone = 0;
    if (ahead && !whole) addAhead(lines, view, sim, index, planned, width);
    eachLeg(sim, index, 0, sim.loopTicks(), whole, [&](const sim::Vec3i& a, const sim::Vec3i& b, bool detour) {
        if (detour) addDashed(lines, view.toScreen(a), view.toScreen(b), width, planned, gone);
        else lines.add(view.toScreen(a), view.toScreen(b), width, planned);
    });
    const sim::EntityState state = sim.entities()[index].state;
    if ((whole || ahead) && (state == sim::EntityState::Returning || state == sim::EntityState::SeekingCare ||
                  state == sim::EntityState::GoingHome)) {
        float gap = 0;
        addDashed(lines, view.toScreen(sim.positions()[index]), view.toScreen(sim.motionOf(index).to.position), width,
                  styleOf(state).colour, gap);
    }
    lines.draw(renderer);
}

// A picture the size of the window that lines are added to over several frames. Between
// begin() and end() everything drawn goes into it; end() lays it over what is on screen.
class PathLayer {
public:
    std::uint32_t drawnTo = 0;  // the tick up to which it is drawn
    // Set by begin(): the view has moved on and the old picture is shown moved and sized to it,
    // so nothing is to be drawn into it this frame.
    bool stale = false;

    // True if it is empty and has to be drawn in full: at once for another `key`, but for other
    // `shades` of the same lines only now and then where drawing takes long, as in
    // a cascade they change with every frame.
    // `origin` and `unit` are where two fixed points of the map are on screen, and so the view.
    bool begin(SDL_Renderer* renderer, std::uint64_t key, std::uint64_t shades, std::uint32_t now, SDL_FPoint origin,
               SDL_FPoint unit) {
        int width = 0, height = 0;
        SDL_GetCurrentRenderOutputSize(renderer, &width, &height);
        bool anew = key != key_ || now < drawnTo || (shades != shades_ && SDL_GetTicksNS() - drawnAt_ >= wait());
        const bool moved = origin.x != origin_.x || origin.y != origin_.y || unit.x != unit_.x || unit.y != unit_.y;
        // While zooming or panning a picture that takes long is not drawn for every step.
        stale = moved && !anew && texture_ && width == width_ && height == height_ && renderer == owner_ &&
                cost_ >= kSlow && SDL_GetTicksNS() - drawnAt_ < std::max(kRedraw, 5 * cost_);
        now_ = {origin, unit};
        if (stale) return false;
        anew = anew || moved;
        if (!texture_ || width != width_ || height != height_ || renderer != owner_) {
            if (texture_ && renderer == owner_) SDL_DestroyTexture(texture_);
            texture_ = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, width, height);
            width_ = width, height_ = height, owner_ = renderer;
            SDL_SetTextureBlendMode(texture_, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
            anew = true;
        }
        key_ = key;
        if (anew) shades_ = shades, origin_ = origin, unit_ = unit;
        SDL_GetRenderClipRect(renderer, &clip_);
        before_ = SDL_GetRenderTarget(renderer);
        SDL_SetRenderTarget(renderer, texture_);
        SDL_SetRenderClipRect(renderer, nullptr);
        if (anew) {
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
            SDL_RenderClear(renderer);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        return anew;
    }
    // Nothing for a picture that is quickly drawn; else so long that it is under 1 frame in 100.
    std::uint64_t wait() const { return cost_ < kSlow ? 0 : 300 * cost_; }
    void took(std::uint64_t nanoseconds) { cost_ = nanoseconds, drawnAt_ = SDL_GetTicksNS(); }
    // `strength` fades the picture as a whole: lines drawn into it at full strength then do not
    // add up where they cross.
    void end(SDL_Renderer* renderer, int strength = 255) {
        if (!stale) {
            SDL_SetRenderTarget(renderer, before_);
            SDL_SetRenderClipRect(renderer, SDL_RectEmpty(&clip_) ? nullptr : &clip_);
        }
        const auto faded = static_cast<Uint8>(strength);
        SDL_SetTextureColorMod(texture_, faded, faded, faded);  // premultiplied, so both
        SDL_SetTextureAlphaMod(texture_, faded);
        const float scale = stale ? (now_.unit.x - now_.origin.x) / (unit_.x - origin_.x) : 1.0f;
        const SDL_FRect at{stale ? now_.origin.x - origin_.x * scale : 0, stale ? now_.origin.y - origin_.y * scale : 0,
                           static_cast<float>(width_) * scale, static_cast<float>(height_) * scale};
        SDL_RenderTexture(renderer, texture_, nullptr, &at);
    }

private:
    static constexpr std::uint64_t kSlow = 8'000'000, kRedraw = 150'000'000;  // nanoseconds
    struct View {
        SDL_FPoint origin, unit;
    };
    SDL_FPoint origin_{}, unit_{};  // the view the picture was drawn for
    View now_{};
    SDL_Texture* texture_ = nullptr;
    SDL_Texture* before_ = nullptr;
    SDL_Renderer* owner_ = nullptr;
    SDL_Rect clip_{};
    std::uint64_t key_ = 0, shades_ = 0, cost_ = 0, drawnAt_ = 0;
    int width_ = 0, height_ = 0;
};

// Every blast of the current loop so far, whoever caused it: a bright flash that settles
// into a faint circle. Read from the input logs, so it is right after any seek.
void drawBlasts(SDL_Renderer* renderer, const MapView& view, const sim::Simulation& sim, int floor) {
    constexpr std::uint32_t kFlashTicks = sim::kTicksPerSecond;
    constexpr int kSides = 64;
    // Drawn aside, each circle replacing what is under it, and laid over the map once: so that
    // many blasts are no darker than one.
    static SDL_Texture* wash = nullptr;
    static int washWidth = 0, washHeight = 0;
    static SDL_Renderer* washOwner = nullptr;
    int width = 0, height = 0;
    SDL_GetCurrentRenderOutputSize(renderer, &width, &height);
    if (!wash || width != washWidth || height != washHeight || renderer != washOwner) {
        if (wash && renderer == washOwner) SDL_DestroyTexture(wash);
        wash = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, width, height);
        washWidth = width, washHeight = height, washOwner = renderer;
        if (!wash) return;
        SDL_SetTextureBlendMode(wash, SDL_BLENDMODE_BLEND);
    }
    SDL_Rect clip{};
    SDL_GetRenderClipRect(renderer, &clip);
    SDL_Texture* before = SDL_GetRenderTarget(renderer);
    SDL_SetRenderTarget(renderer, wash);
    SDL_SetRenderClipRect(renderer, nullptr);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    const auto draw = [&](const sim::Track& track) {
        for (const sim::Command& command : track.commands) {
            if (command.type != sim::CommandType::Explode || command.tick > sim.tick() || command.moveX != floor) continue;
            const std::uint32_t age = std::min(sim.tick() - command.tick, kFlashTicks);
            const float fresh = 1.0f - static_cast<float>(age) / kFlashTicks;  // 1 at the blast, 0 once faded
            const SDL_FPoint c = view.toScreen({command.a, command.b, 0});
            const float radius = static_cast<float>(command.c) * view.pixelsPerMillimetre;
            const SDL_FColor fill{1.0f, 0.45f, 0.3f, 0.06f + 0.22f * fresh};
            SDL_Vertex vertices[kSides + 1];
            SDL_FPoint rim[kSides + 1];
            int indices[3 * kSides];
            vertices[kSides] = {c, fill, {}};
            for (int i = 0; i < kSides; ++i) {
                const float angle = 6.2831853f * static_cast<float>(i) / kSides;
                rim[i] = {c.x + radius * SDL_cosf(angle), c.y + radius * SDL_sinf(angle)};
                vertices[i] = {rim[i], fill, {}};
                indices[3 * i] = kSides;
                indices[3 * i + 1] = i;
                indices[3 * i + 2] = (i + 1) % kSides;
            }
            rim[kSides] = rim[0];
            SDL_RenderGeometry(renderer, nullptr, vertices, kSides + 1, indices, 3 * kSides);
            SDL_SetRenderDrawColor(renderer, 255, 110, 80, static_cast<Uint8>(55 + 110 * fresh));
            mapLines(renderer, rim, kSides + 1);
        }
    };
    for (const sim::Track& track : sim.echoTracks()) draw(track);
    draw(sim.liveTrack());
    // And those that go off by themselves. A car that was stopped in time does not.
    sim::Track own;
    for (const sim::Incident& incident : sim.incidents()) {
        if (incident.kind == sim::IncidentKind::CarCrash) {
            if (sim.entities()[incident.subject].state == sim::EntityState::Held) continue;
        } else if (incident.kind != sim::IncidentKind::GasExplosion) {
            continue;
        }
        const sim::Vec3i where = incident.where;
        sim::Command blast = sim::Command::explode(where.x, where.y, incident.radius, sim::floorOf(where));
        blast.tick = incident.tick;
        own.commands.push_back(blast);
    }
    draw(own);
    SDL_SetRenderTarget(renderer, before);
    SDL_SetRenderClipRect(renderer, SDL_RectEmpty(&clip) ? nullptr : &clip);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_RenderTexture(renderer, wash, nullptr, nullptr);
}

using Path = std::vector<sim::Vec3i>;

// Drops the points of a walked path that lie on the straight line between their neighbours,
// so that a long loop costs lines per turn and not per step.
Path corners(const Path& path) {
    Path result;
    for (const sim::Vec3i& next : path) {
        if (!result.empty() && result.back() == next) continue;
        if (result.size() >= 2) {
            const sim::Vec3i &a = result[result.size() - 2], &b = result.back();
            const std::int64_t abx = b.x - a.x, aby = b.y - a.y, bcx = next.x - b.x, bcy = next.y - b.y;
            if (abx * bcy == aby * bcx && abx * bcx + aby * bcy > 0) {
                result.back() = next;
                continue;
            }
        }
        result.push_back(next);
    }
    return result;
}

// Which extra paths the map shows.
constexpr std::size_t kMostAhead = 100;  // picked in the legend and still drawn to the end

struct Paths {
    bool allNpcs = false;
    const std::vector<Path>* echoes = nullptr;  // null when switched off
    float width = 3;      // of planned routes
    float echoWidth = 3;  // of Echo paths
    // The tick each entity was first affected by a player (0 = not), when the others are
    // to be faded; null otherwise.
    const std::vector<std::uint32_t>* affected = nullptr;
    Filter filter;  // what was picked in the legend; when set it decides what is faded
    bool creatures = false, moving = false;  // their planned routes too
    int selectedSite = -1, hoveredSite = -1;
    std::optional<sim::Vec3i> spot;  // a point looked at in the inspector
    const std::vector<std::size_t>* crowd = nullptr;  // everyone a hovered list stands for
    const std::vector<int>* crowdSites = nullptr;
    float focusRadius = 6, focusWidth = 5;  // of the one entity looked at
    const viewer::Comers* comers = nullptr;  // who is on the way to the selected place
    bool showNext = true, showLater = false;
    bool happened = false;  // ring whatever has happened so far
    const std::vector<std::string>* icons = nullptr;  // per type; null draws dots
    const std::vector<std::string>* siteIcons = nullptr;  // of buildings, at any zoom
    float growth = 1;  // of dots and symbols, by the zoom
    std::optional<std::size_t> object;                // the thing inspected
    bool relatedBuildings = false, relatedLines = false;  // of the selected entity
    bool whole = false;  // paths to their end, not only as far as walked
    bool highlightWhole = false;  // those of what stands out to their end, the rest of the way fainter
    float trail = 0;  // width of the way your present self has walked this loop; 0: not drawn
    int echo = -1;        // the Echo being followed: its path stands out
    bool echoOnly = false;  // Echo paths are switched off, so only that one is drawn
};

// Who gets to the selected place next, and who only after somewhere else.
const SDL_Color kNextColour{70, 240, 215, 255};
const SDL_Color kLaterColour{255, 130, 205, 150};

// The rooms of every building that has them, faintly; those of the selected one clearly and,
// where there is space, with their names.
void drawInteriors(SDL_Renderer* renderer, const MapView& view, const sim::Simulation& sim, int selectedSite) {
    static constexpr const char* kShort[sim::kRoomKinds] = {"Recep", "ER",    "Ward", "ICU",     "Living", "Kitch",
                                                            "Bed",   "Bath",  "Desks", "Manag",  "Meet"};
    const auto interiors = sim.interiors();
    for (std::size_t place = 0; view.floor == 0 && place < interiors.size(); ++place) {
        const sim::Interior& in = interiors[place];
        if (in.chambers.empty()) continue;
        const bool picked = selectedSite >= 0 && viewer::siteOfPlace(sim, static_cast<int>(place)) == selectedSite;
        const SDL_Color colour{230, 232, 240, static_cast<Uint8>(picked ? 200 : 55)};
        SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, colour.a);
        for (const sim::Chamber& room : in.chambers) {
            const std::int32_t hx = room.halfX + 200, hy = room.halfY + 200;
            const SDL_FPoint low = view.toScreen({room.centre.x - hx, room.centre.y - hy, 0});
            const SDL_FRect walls{low.x, low.y, 2 * hx * view.pixelsPerMillimetre, 2 * hy * view.pixelsPerMillimetre};
            mapRect(renderer, &walls);
            // The doorway: a short bright stroke in the wall to the corridor.
            const SDL_FPoint door = view.toScreen(room.door);
            const SDL_FRect way{door.x - mapPx(2), door.y - mapPx(2), mapPx(4), mapPx(4)};
            SDL_RenderFillRect(renderer, &way);
            const char* name = kShort[static_cast<int>(room.kind)];
            if (picked && walls.w >= mapPx(std::strlen(name) * 8.0f) && walls.h >= mapPx(10)) {
                SDL_SetRenderScale(renderer, gMap, gMap);
                SDL_RenderDebugText(renderer, (walls.x + walls.w / 2) / gMap - std::strlen(name) * 4.0f,
                                    (walls.y + walls.h / 2) / gMap - 4, name);
                SDL_SetRenderScale(renderer, 1, 1);
            }
        }
        const SDL_FPoint from = view.toScreen(in.entrance), to = view.toScreen(in.end);
        SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, static_cast<Uint8>(colour.a / 2));
        mapLine(renderer, from.x, from.y, to.x, to.y);
    }
}

// The ground of a predefined map: parks, roads and water first, then what stands on them.
void drawThings(SDL_Renderer* renderer, SDL_Texture* disc, const MapView& view, const sim::Simulation& sim,
                const Filter& filter, const std::vector<std::string>* icons,
                const std::vector<std::string>* siteIcons) {
    const sim::Taxonomy& types = sim.types();
    static ThickLines lines;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    // The ground in layers (landscape, water, surfaces), then what stands on it.
    // What is upstairs or in a cellar shows only on its own floor, and there over everything.
    for (int pass = 0; pass < 8; ++pass) {
        const int layer = pass % 4;
        for (const sim::MapThing& thing : sim.map()->things) {
            const sim::TypeInfo& type = types[thing.type];
            if (layer != type.layer) continue;
            const bool apart = thing.level != 0 && thing.floors == 0 && !type.climb;
            if (apart ? pass < 4 || thing.level != view.floor : pass >= 4) continue;
            const bool ground = type.layer < 3 && type.role == sim::Role::None;
            SDL_Color colour = colourOf(type);
            const bool building = type.role != sim::Role::None;
            colour.a = building ? 90 : type.solid ? 210 : 150;
            if (ground) {  // opaque, and dim, so that what moves about on it stands out
                const float shade = type.layer == 1 ? 0.7f : 0.55f;
                colour = {static_cast<Uint8>(colour.r * shade), static_cast<Uint8>(colour.g * shade),
                          static_cast<Uint8>(colour.b * shade), 255};
            }
            // Seen from an upper floor, the rest of the world is further down.
            const bool stairs = type.climb;
            const bool here = stairs          ? thing.level == view.floor || thing.level + 1 == view.floor
                              : thing.floors  ? view.floor >= 0 && view.floor < thing.floors
                                              : view.floor == thing.level;
            if (stairs) colour.a = 230;
            if (thing.floors) colour.a = 50;
            if (!here) colour.a = static_cast<Uint8>(colour.a / 3);
            if (filter.active()) {
                const bool picked = filter.covers(types, thing.type);
                colour.a = picked ? (thing.floors ? 120 : 255) : static_cast<Uint8>(colour.a / 4);
            }
            if (thing.shape == sim::Shape::Box) {
                const SDL_FPoint low = view.toScreen({thing.at.x - thing.half.x, thing.at.y - thing.half.y, 0});
                const SDL_FPoint high = view.toScreen({thing.at.x + thing.half.x, thing.at.y + thing.half.y, 0});
                const SDL_FRect area{low.x, low.y, high.x - low.x, high.y - low.y};
                SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, colour.a);
                SDL_RenderFillRect(renderer, &area);
                if (thing.floors && here) {  // its walls, with the doorways on the ground floor
                    const float wall = std::max(mapPx(1.5f), sim::kWall * view.pixelsPerMillimetre);
                    const float gap = view.floor == 0 ? sim::kDoorWidth / 2 * view.pixelsPerMillimetre : 0.0f;
                    const float middle = (low.x + high.x) / 2;
                    const SDL_Color solid{colour.r, colour.g, colour.b, 255};
                    lines.add(low, {low.x, high.y}, wall, solid);
                    lines.add({high.x, low.y}, high, wall, solid);
                    for (const float y : {low.y, high.y}) {
                        lines.add({low.x, y}, {middle - gap, y}, wall, solid);
                        lines.add({middle + gap, y}, {high.x, y}, wall, solid);
                    }
                }
            } else if (thing.shape == sim::Shape::Circle) {
                const SDL_FPoint centre = view.toScreen(thing.at);
                const float size = std::max(mapPx(2), static_cast<float>(thing.radius) * view.pixelsPerMillimetre);
                const SDL_FRect area{centre.x - size, centre.y - size, 2 * size, 2 * size};
                SDL_SetTextureColorMod(disc, colour.r, colour.g, colour.b);
                SDL_SetTextureAlphaMod(disc, colour.a);
                SDL_RenderTexture(renderer, disc, nullptr, &area);
            } else {
                const float width =
                    std::max(mapPx(1), 2 * static_cast<float>(thing.radius) * view.pixelsPerMillimetre);
                for (std::size_t p = 1; p < thing.points.size(); ++p) {
                    const SDL_FPoint from = view.toScreen(thing.points[p - 1]), to = view.toScreen(thing.points[p]);
                    lines.add(from, to, width, {colour.r, colour.g, colour.b, colour.a});
                    const float length = std::hypot(to.x - from.x, to.y - from.y);
                    if (type.over && length > 0) {  // a bridge has a rail along each side
                        const float x = (from.y - to.y) / length * width / 2, y = (to.x - from.x) / length * width / 2;
                        for (const float side : {-1.0f, 1.0f}) {
                            lines.add({from.x + side * x, from.y + side * y}, {to.x + side * x, to.y + side * y},
                                      std::max(mapPx(1.5f), width / 10), {210, 190, 150, colour.a});
                        }
                    }
                }
            }
            const std::vector<std::string>* symbols = building ? siteIcons : icons;
            if (symbols && !ground && thing.shape != sim::Shape::Line && !(*symbols)[thing.type].empty() && here) {
                // As large as fits in what it stands on; small things keep a size that reads.
                const std::int32_t across = thing.shape == sim::Shape::Box ? 2 * std::min(thing.half.x, thing.half.y)
                                                                           : 2 * thing.radius;
                const float fits = static_cast<float>(building ? across : std::max(across, 2000)) * view.pixelsPerMillimetre;
                const float size = symbolSize(std::max((building ? 0.8f * fits : fits) * gIconShrink, mapPx(14)));
                // A large one is seen through, so that who is inside stays in sight.
                float alpha = static_cast<float>(std::min(255, colour.a * 3));
                if (building) {
                    alpha = std::clamp(255 * mapPx(20) / size, 60.0f, 150.0f) * std::min(1.0f, colour.a / 50.0f);
                }
                drawSymbol((*symbols)[thing.type], view.toScreen(thing.at), size,
                           {colour.r, colour.g, colour.b, static_cast<Uint8>(alpha)});
            } else if (building) {
                colour.a = static_cast<Uint8>(std::min(255, colour.a * 2));
                const float size = mapPx(type.role == sim::Role::Hospital ? 9.0f : 5.0f);
                colour.a = std::max<Uint8>(colour.a, filter.active() ? 45 : 150);
                drawPattern(renderer, placeMark(type.role), view.toScreen(thing.at), size, colour);
                if (medicalRole(type.role)) drawPattern(renderer, viewer::plusMark(), view.toScreen(thing.at), size, colour);
            }
        }
        lines.draw(renderer);
    }
}

void drawMap(SDL_Renderer* renderer, SDL_Texture* disc, const MapView& view, const sim::Simulation& sim,
             float radius, std::optional<std::size_t> selected, std::optional<std::size_t> hovered,
             const Paths& paths) {
    const SDL_FRect ground{view.left, view.top, view.size, view.size};
    SDL_SetRenderDrawColor(renderer, 34, 38, 46, 255);
    SDL_RenderFillRect(renderer, &ground);
    // Zoomed in, much of the map lies outside the square.
    const SDL_Rect clip{static_cast<int>(view.left), static_cast<int>(view.top), static_cast<int>(view.size),
                        static_cast<int>(view.size)};
    SDL_SetRenderClipRect(renderer, &clip);

    const float r = radius;
    const auto dot = [&](const sim::Vec3i& position, float size, SDL_Color colour) {
        const SDL_FPoint centre = view.toScreen(position);
        const SDL_FRect target{centre.x - size, centre.y - size, 2 * size, 2 * size};
        SDL_SetTextureColorMod(disc, colour.r, colour.g, colour.b);
        SDL_SetTextureAlphaMod(disc, colour.a);
        SDL_RenderTexture(renderer, disc, nullptr, &target);
    };
    // Symbols lie over everything SDL draws, and stay inside the map.
    ImGui::GetBackgroundDrawList()->PushClipRect({view.left, view.top}, {view.left + view.size, view.top + view.size});
    if (sim.map()) drawThings(renderer, disc, view, sim, paths.filter, paths.icons, paths.siteIcons);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    drawInteriors(renderer, view, sim, paths.selectedSite);
    drawBlasts(renderer, view, sim, view.floor);
    const auto elsewhere = [&](const sim::Vec3i& p) { return view.floors > 1 && sim::floorOf(p) != view.floor; };
    // Noted ticks later than now (after a seek back) do not count yet.
    const auto faded = [&](std::size_t i) {
        if (paths.filter.active()) return !matches(sim, i, paths.filter);
        return paths.affected && ((*paths.affected)[i] == 0 || (*paths.affected)[i] > sim.tick());
    };
    // Paths lie under everything else.
    static ThickLines lines;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    if (paths.allNpcs || paths.creatures || paths.moving) {
        // Fainter the more there are, so that they do not fill the map.
        const int alpha = sim.entities().size() > 5000 ? 18 : sim.entities().size() > 200 ? 45 : 110;
        const auto colourOf = [&](std::size_t i) -> std::optional<SDL_Color> {
            const sim::EntityKind kind = sim.entities()[i].kind;
            const bool wanted = kind == sim::EntityKind::Npc            ? paths.allNpcs
                                : kind == sim::EntityKind::Creature     ? paths.creatures
                                : kind == sim::EntityKind::MovingObject ? paths.moving
                                                                        : false;
            if (!wanted) return std::nullopt;
            SDL_Color colour = kind == sim::EntityKind::Npc        ? SDL_Color{120, 200, 255, 255}
                               : kind == sim::EntityKind::Creature ? SDL_Color{130, 230, 130, 255}
                                                                   : SDL_Color{240, 170, 90, 255};
            return colour;
        };
        // For the few lines drawn over the pictures.
        const auto strengthOf = [&](std::size_t i) {
            const bool grouped = paths.filter.active() || paths.affected;
            if (faded(i) || (selected && !grouped)) return alpha / 2;
            return grouped ? std::min(255, alpha * 4) : alpha;
        };
        // With something to look at, every path is one faint picture, and over it those picked
        // or affected are another: crossing lines get no brighter however many there are. With
        // nothing to look at, faint lines add up and show where the traffic is.
        const bool grouped = paths.filter.active() || paths.affected;
        const bool focus = grouped || selected.has_value();
        // A long loop is hundreds of thousands of lines. They are kept as pictures: drawn anew
        // when the view or what is shown changes or time goes back, otherwise only added to.
        static PathLayer layer, strong;
        std::uint64_t key = 1469598103934665603ull;
        const auto note = [&](std::uint64_t value) { key = (key ^ value) * 1099511628211ull; };
        const SDL_FPoint origin = view.toScreen({0, 0, 0}), unit = view.toScreen({100'000, 100'000, 0});
        note(std::bit_cast<std::uint32_t>(paths.width));
        const sim::SimConfig& config = sim.config();
        for (const std::uint64_t value : {std::uint64_t{config.seed}, std::uint64_t{config.map}, std::uint64_t{config.entityCount},
                                          std::uint64_t{config.loopSeconds}, std::uint64_t{config.days},
                                          std::uint64_t{sim.loopsCompleted()}, std::uint64_t{paths.whole},
                                          std::uint64_t{paths.allNpcs}, std::uint64_t{paths.creatures},
                                          std::uint64_t{paths.moving}, std::uint64_t{focus}}) {
            note(value);
        }
        const std::uint32_t now = paths.whole ? 0 : sim.tick();
        // Adds what has been walked since a picture was last drawn, for those `from` gives a
        // tick to start at.
        const auto walked = [&](const auto& from) {
            ThickLines kept;
            for (std::size_t i = 0; i < sim.entities().size(); ++i) {
                auto colour = colourOf(i);
                if (!colour) continue;
                const std::optional<std::uint32_t> since = from(i);
                if (!since) continue;
                if (!focus) colour->a = static_cast<Uint8>(alpha);
                eachLeg(sim, i, *since, sim.loopTicks(), paths.whole, [&](const sim::Vec3i& a, const sim::Vec3i& b, bool detour) {
                    const SDL_FPoint u = view.toScreen(a), v = view.toScreen(b);
                    if (!detour) {
                        kept.add(u, v, paths.width, *colour);
                    } else if (!paths.whole) {
                        // The dashes are placed by where the line lies, so that a stretch added
                        // later carries the pattern on.
                        const float length = std::hypot(v.x - u.x, v.y - u.y);
                        if (length <= 0) return;
                        float gone = std::fmod((u.x * (v.x - u.x) + u.y * (v.y - u.y)) / length, mapPx(12));
                        if (gone < 0) gone += mapPx(12);
                        addDashed(kept, u, v, paths.width, *colour, gone);
                    }
                });
                if (kept.size() > 60'000) kept.draw(renderer);
            }
            kept.draw(renderer);
        };
        {
            const bool anew = layer.begin(renderer, key, 0, now, origin, unit);
            const std::uint64_t started = SDL_GetTicksNS();
            if (!layer.stale && (anew || now > layer.drawnTo)) {
                const std::uint32_t since = anew ? 0 : layer.drawnTo;
                walked([&](std::size_t) { return std::optional<std::uint32_t>{since}; });
                layer.drawnTo = now;
                if (anew) layer.took(SDL_GetTicksNS() - started);
            }
            layer.end(renderer, focus ? std::min(255, alpha * 3 / 4 + 8) : 255);
        }
        if (grouped) {
            // Who is in the upper picture. Someone new is added to it, whole; only when someone
            // has to come out is it drawn again.
            static std::vector<char> inside;
            static std::uint64_t drawnKey = 0, redrawn = 0;
            inside.resize(sim.entities().size());
            bool again = drawnKey != key || now < strong.drawnTo;
            for (std::size_t i = 0; i < inside.size() && !again; ++i) again = inside[i] && faded(i);
            if (again) ++redrawn, drawnKey = key;
            const bool anew = strong.begin(renderer, key ^ (redrawn * 1099511628211ull), 0, now, origin, unit);
            const std::uint64_t started = SDL_GetTicksNS();
            if (anew) std::fill(inside.begin(), inside.end(), char{0});
            const std::uint32_t since = strong.drawnTo;
            if (!strong.stale) walked([&](std::size_t i) -> std::optional<std::uint32_t> {
                if (faded(i)) return std::nullopt;
                if (!inside[i]) {
                    inside[i] = 1;
                    return 0;
                }
                if (now > since) return since;
                return std::nullopt;
            });
            if (!strong.stale) strong.drawnTo = now;
            if (anew) strong.took(SDL_GetTicksNS() - started);
            strong.end(renderer, std::min(255, alpha * 4));
        }
        // A small pick from the legend also shows where it is still going; a large one would
        // be a tangle, and is not cached like the walked paths.
        if (paths.highlightWhole && !paths.whole && paths.filter.active()) {
            std::vector<std::size_t> picked;
            for (std::size_t i = 0; i < sim.entities().size() && picked.size() <= kMostAhead; ++i) {
                if (colourOf(i) && matches(sim, i, paths.filter)) picked.push_back(i);
            }
            if (picked.size() <= kMostAhead) {
                for (const std::size_t i : picked) {
                    SDL_Color colour = *colourOf(i);
                    colour.a = static_cast<Uint8>(strengthOf(i));
                    addAhead(lines, view, sim, i, colour, paths.width);
                }
            }
        }
        // With whole paths the pictures are not added to as time goes, so what has been walked
        // of the detours is drawn over them every time.
        for (std::size_t i = 0; paths.whole && i < sim.entities().size(); ++i) {
            if (sim.trailOf(i).empty()) continue;
            auto colour = colourOf(i);
            if (!colour) continue;
            colour->a = static_cast<Uint8>(strengthOf(i));
            float gone = 0;
            eachLeg(sim, i, 0, sim.loopTicks(), paths.whole, [&](const sim::Vec3i& a, const sim::Vec3i& b, bool) {
                addDashed(lines, view.toScreen(a), view.toScreen(b), paths.width, *colour, gone);
            }, false);
        }
    }
    if (paths.echoes) {
        for (std::size_t echo = 0; echo < paths.echoes->size(); ++echo) {
            const Path& path = (*paths.echoes)[echo];
            // A legend pick fades every path but that of a picked Echo.
            const bool dim = paths.filter.active() && !paths.filter.has({By::Avatar, static_cast<int>(echo)});
            const bool chosen = static_cast<int>(echo) == paths.echo;
            if (paths.echoOnly && !chosen) continue;
            const SDL_Color colour{190, 140, 255,
                                   static_cast<Uint8>(chosen ? 255 : dim ? 45 : selected || paths.echo >= 0 ? 90 : 255)};
            for (std::size_t p = 1; p < path.size(); ++p) {
                lines.add(view.toScreen(path[p - 1]), view.toScreen(path[p]), paths.echoWidth * (chosen ? 2 : 1),
                          colour);
            }
        }
    }
    // Where your present self has been this loop, in your own colour. Doing an Echo again, that
    // is who you are.
    if (paths.trail > 0 && !sim.avatars().empty()) {
        const sim::Resolution* redo = sim.resolving();
        const std::size_t self = redo ? redo->track : sim.avatars().size() - 1;
        const sim::Track& track = redo ? sim.echoTracks()[redo->track] : sim.liveTrack();
        const auto noted = std::min<std::size_t>(track.walked.size(), sim.tick() / sim::kWalkSample);
        Path walked{sim::spawnPoint(sim.config())};
        walked.insert(walked.end(), track.walked.begin(), track.walked.begin() + static_cast<std::ptrdiff_t>(noted));
        walked.push_back(view.avatar(sim, self));
        walked = corners(walked);
        const bool dim = paths.filter.active() && !paths.filter.has({By::Avatar, static_cast<int>(self)});
        for (std::size_t p = 1; p < walked.size(); ++p) {
            const SDL_Color colour{255, 77, 230, static_cast<Uint8>(dim || elsewhere(walked[p]) ? 60 : 230)};
            lines.add(view.toScreen(walked[p - 1]), view.toScreen(walked[p]), paths.trail, colour);
        }
    }
    // The legs that lead to the selected place: from where they are, or where they will set
    // off, to the door.
    if (paths.comers) {
        const auto leg = [&](const viewer::Comer& comer, SDL_Color colour, float width) {
            const std::size_t i = comer.entity;
            if (i >= sim.entities().size()) return;
            if (comer.offPlan) {
                sim::Vec3i from = sim.positions()[i];
                for (const sim::Vec3i& to : sim.wayAhead(i)) {
                    lines.add(view.toScreen(from), view.toScreen(to), width, colour);
                    from = to;
                }
                return;
            }
            const auto route = sim.routeOf(i);
            const std::uint32_t begin = std::max(comer.leave, sim.tick());
            for (std::size_t w = 1; w < route.size() && route[w - 1].tick < comer.arrive; ++w) {
                if (route[w].tick <= begin || route[w - 1].position == route[w].position) continue;
                lines.add(view.toScreen(route[w - 1].position), view.toScreen(route[w].position), width, colour);
            }
        };
        if (paths.showLater) {
            for (const viewer::Comer& comer : paths.comers->later) leg(comer, kLaterColour, std::max(mapPx(1), paths.width - mapPx(1)));
        }
        if (paths.showNext) {
            for (const viewer::Comer& comer : paths.comers->next) leg(comer, kNextColour, paths.width);
        }
    }
    lines.draw(renderer);
    // Buildings: a symbol for what they are for, in their type's colour.
    for (const sim::Place& place : sim.places()) {
        if (sim.map()) break;  // drawn with the map
        const sim::TypeInfo& type = sim.types()[place.type];
        const float size = mapPx(type.role == sim::Role::Hospital ? 11.0f : 7.0f);
        SDL_Color colour = colourOf(type);
        if (paths.filter.active() && !paths.filter.covers(sim.types(), place.type)) {
            colour.a = 45;
        }
        if (paths.siteIcons && !(*paths.siteIcons)[place.type].empty()) {
            drawSymbol((*paths.siteIcons)[place.type], view.toScreen(place.position),
                       symbolSize(std::max(mapPx(18), 4000 * view.pixelsPerMillimetre * gIconShrink)), colour);
            continue;
        }
        drawPattern(renderer, placeMark(type.role), view.toScreen(place.position), size, colour);
        if (medicalRole(type.role)) {
            drawPattern(renderer, viewer::plusMark(), view.toScreen(place.position), size, colour);
        }
    }
    static const viewer::Pattern plus = viewer::plusMark(), cross = viewer::crossMark();
    // One entity and everything about it, at a size and strength of its own.
    const auto drawEntity = [&](std::size_t i, float r, Uint8 strength) {
        const float ring = std::max(r + mapPx(3), mapPx(5));
        const sim::Entity& entity = sim.entities()[i];
        const sim::Vec3i position = view.entity(sim, i);
        const bool dead = entity.condition == sim::Condition::Dead;
        SDL_Color colour = dead ? kDeadColour : colourOf(sim.types()[entity.type]);
        colour.a = elsewhere(position) ? std::min<Uint8>(strength, 28) : strength;
        // The marks around a faded entity fade with it.
        const auto shade = [&colour](SDL_Color mark) {
            mark.a = colour.a;
            return mark;
        };
        const std::string* symbol = paths.icons ? &(*paths.icons)[entity.type] : nullptr;
        if (symbol && !symbol->empty()) drawSymbol(*symbol, view.toScreen(position), symbolSize(mapPx(8) * paths.growth + 3 * r), colour);
        else dot(position, r, colour);
        if (dead) {
            drawPattern(renderer, cross, view.toScreen(position), ring, shade(kDeadMark));
            return;  // a dead body needs no further status
        }
        if (entity.condition == sim::Condition::Injured) {
            drawPattern(renderer, plus, view.toScreen(position), ring, shade(kInjuredMark));
        }
        if (entity.state != sim::EntityState::Neutral) {
            const StatusStyle& style = styleOf(entity.state);
            drawPattern(renderer, style.pattern, view.toScreen(position), ring, shade(style.colour));
        }
        if (const std::uint8_t mood = sim.moodOf(i)) {
            SDL_FPoint at = view.toScreen(position);
            at.x += ring;
            at.y -= ring;
            for (const MoodStyle& style : kMoodStyles) {
                if ((mood & style.mood) == 0) continue;
                const float side = std::max(mapPx(2), r);
                const SDL_FRect mark{at.x, at.y - side, side, side};
                SDL_SetRenderDrawColor(renderer, style.colour.r, style.colour.g, style.colour.b, colour.a);
                SDL_RenderFillRect(renderer, &mark);
                at.x += side + mapPx(1);
            }
        }
    };
    // Three levels: the one looked at stands out, what else was picked in the legend is a
    // step back from it, and everything else is faded.
    constexpr Uint8 kFull = 255, kPicked = 150, kRest = 45;
    const std::optional<std::size_t> focus =
        selected && *selected < sim.entities().size() ? selected : std::nullopt;
    // With a place selected and people shown on their way to it, everyone else steps back.
    std::vector<std::uint8_t> coming;
    if (paths.comers) {
        const auto note = [&](const std::vector<viewer::Comer>& list) {
            for (const viewer::Comer& comer : list) {
                if (coming.empty()) coming.assign(sim.entities().size(), 0);
                if (comer.entity < coming.size()) coming[comer.entity] = 1;
            }
        };
        if (paths.showNext) note(paths.comers->next);
        if (paths.showLater) note(paths.comers->later);
    }
    for (std::size_t i = 0; i < sim.entities().size(); ++i) {
        if (focus == i) continue;
        Uint8 strength = faded(i) ? kRest : kFull;
        // A symbol is thinner than a dot, so it is dimmed less.
        if (focus && strength == kFull) strength = paths.filter.active() ? kPicked : paths.icons ? kPicked : kRest + 20;
        if (!focus && !coming.empty() && !coming[i] && strength == kFull) strength = kRest + 30;
        if (hovered == i) strength = kFull;
        drawEntity(i, r, strength);
    }

    if (paths.comers) {
        const auto ring = [&](const std::vector<viewer::Comer>& list, SDL_Color colour) {
            SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, 255);
            for (const viewer::Comer& comer : list) {
                if (comer.entity < sim.entities().size()) {
                    drawCircle(renderer, view.toScreen(view.entity(sim, comer.entity)), r + mapPx(4));
                }
            }
        };
        if (paths.showLater) ring(paths.comers->later, kLaterColour);
        if (paths.showNext) ring(paths.comers->next, kNextColour);
    }

    // The building or thing looked at: an outline, yellow when selected.
    const auto outline = [&](int site, SDL_Color colour) {
        if (site < 0 || site >= viewer::siteCount(sim)) return;
        // Not around the landscape: that is the whole map, or most of it.
        if (sim.map() && sim.types()[viewer::siteType(sim, site)].layer == 0) return;
        SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, colour.a);
        const sim::MapThing* thing = sim.map() ? &sim.map()->things[static_cast<std::size_t>(site)] : nullptr;
        if (thing && thing->shape == sim::Shape::Box) {
            const SDL_FPoint low = view.toScreen({thing->at.x - thing->half.x, thing->at.y - thing->half.y, 0});
            const SDL_FPoint high = view.toScreen({thing->at.x + thing->half.x, thing->at.y + thing->half.y, 0});
            for (const float grow : {1.0f, 2.0f, 3.0f}) {
                const float out = mapPx(grow);
                const SDL_FRect area{low.x - out, low.y - out, high.x - low.x + 2 * out, high.y - low.y + 2 * out};
                mapRect(renderer, &area);
            }
        } else if (thing && thing->shape == sim::Shape::Line) {
            // Seen through: a road is wide, and what is on it has to stay visible.
            ThickLines edge;
            colour.a = 70;
            for (std::size_t p = 1; p < thing->points.size(); ++p) {
                edge.add(view.toScreen(thing->points[p - 1]), view.toScreen(thing->points[p]),
                         std::max(mapPx(3), 2 * static_cast<float>(thing->radius) * view.pixelsPerMillimetre + mapPx(2)), colour);
            }
            edge.draw(renderer);
        } else {
            const float size = thing ? static_cast<float>(thing->radius) * view.pixelsPerMillimetre : mapPx(12);
            for (const float grow : {2.0f, 3.0f, 4.0f}) {
                drawCircle(renderer, view.toScreen(viewer::siteCentre(sim, site)), size + mapPx(grow));
            }
        }
    };
    // Everything that has happened so far: where the events struck, and all who are changed.
    if (paths.happened) {
        const SDL_Color orange{255, 170, 40, 255};
        SDL_SetRenderDrawColor(renderer, orange.r, orange.g, orange.b, 255);
        for (const sim::Incident& incident : sim.incidents()) {
            if (!hasHappened(sim, incident)) continue;
            for (const float size : {9.0f, 14.0f}) drawCircle(renderer, view.toScreen(incident.where), mapPx(size));
            if (incident.place >= 0) outline(viewer::siteOfPlace(sim, incident.place), orange);
        }
        SDL_SetRenderDrawColor(renderer, orange.r, orange.g, orange.b, 255);
        for (std::size_t i = 0; paths.affected && i < sim.entities().size(); ++i) {
            const std::uint32_t since = (*paths.affected)[i];
            if (since != 0 && since <= sim.tick()) drawCircle(renderer, view.toScreen(view.entity(sim, i)), r + mapPx(4));
        }
    }
    if (paths.crowdSites) {
        for (const int site : *paths.crowdSites) outline(site, {255, 255, 255, 255});
    }
    if (paths.crowd) {
        // At full strength and larger, ringed twice: to be found at a glance, also among faded ones.
        for (const std::size_t i : *paths.crowd) {
            if (i >= sim.entities().size()) continue;
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            drawEntity(i, r * 1.5f, kFull);
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            for (const float grow : {5.0f, 6.0f, 7.0f}) drawCircle(renderer, view.toScreen(view.entity(sim, i)), r + mapPx(grow));
        }
    }
    if (paths.hoveredSite != paths.selectedSite) outline(paths.hoveredSite, {255, 255, 255, 255});
    outline(paths.selectedSite, {255, 230, 90, 255});
    if (selected && (paths.relatedBuildings || paths.relatedLines)) {
        const SDL_FPoint from = view.toScreen(view.entity(sim, *selected));
        // Home, work and school, and the other places of the day's plan, been to or still to come.
        struct Link {
            int site;
            std::string words;
            bool own;  // theirs, against one they only visit
        };
        std::vector<Link> links;
        for (const auto& [site, what] : relatedSites(sim, *selected)) links.push_back({site, what, true});
        if (sim.entities()[*selected].kind == sim::EntityKind::Npc) {
            const std::uint32_t day = sim.loopTicks() / sim.config().days;
            const std::uint32_t today = sim.tick() / day;
            for (const viewer::Stop& stop : viewer::itinerary(sim, *selected)) {
                if (stop.site < 0 || stop.from / day != today) continue;
                if (std::any_of(links.begin(), links.end(), [&](const Link& l) { return l.site == stop.site; })) continue;
                const char* when = viewer::calledOff(sim, *selected, stop) ? "called off"
                                   : stop.to <= sim.tick()                       ? "was here"
                                   : stop.from <= sim.tick()                     ? "going now"
                                                                                 : "goes later";
                links.push_back({stop.site, when, false});
            }
        }
        std::vector<int> labelled;
        for (const Link& link : links) {
            const SDL_Color colour = link.own ? kRelatedColour : kPlanColour;
            if (paths.relatedBuildings && link.site != paths.selectedSite) outline(link.site, colour);
            if (!paths.relatedLines) continue;
            const SDL_FPoint to = view.toScreen(viewer::siteCentre(sim, link.site));
            // Dotted, thick, each dot on a dark rim so that it reads on any ground.
            const float grown = std::clamp(std::sqrt(paths.growth), 1.0f, 2.0f);
            const float size1 = mapPx(3.5f) * grown, step = 3 * size1;
            const float dx = to.x - from.x, dy = to.y - from.y, length = std::hypot(dx, dy);
            for (float along = step; along < length; along += step) {
                const SDL_FPoint at{from.x + dx * along / length, from.y + dy * along / length};
                for (const auto& [round, tint] : {std::pair{size1 + mapPx(1.5f), SDL_Color{15, 20, 18, 255}},
                                                   std::pair{size1, colour}}) {
                    const SDL_FRect area{at.x - round, at.y - round, 2 * round, 2 * round};
                    SDL_SetTextureColorMod(disc, tint.r, tint.g, tint.b);
                    SDL_SetTextureAlphaMod(disc, tint.a);
                    SDL_RenderTexture(renderer, disc, nullptr, &area);
                }
            }
            // At the building, one under the other if it is more than one thing to them.
            // Large from far off, where everything else is small; larger again close up.
            const float font = ui(20) * std::clamp(std::sqrt(paths.growth), 1.0f, 2.0f);
            const float below = font * static_cast<float>(std::count(labelled.begin(), labelled.end(), link.site));
            labelled.push_back(link.site);
            const char* words = link.words.c_str();
            const ImVec2 size = gFonts.text ? gFonts.text->CalcTextSizeA(font, FLT_MAX, 0, words) : ImGui::CalcTextSize(words);
            const ImVec2 at{to.x - size.x / 2, to.y + mapPx(8) + below};
            ImDrawList* over = ImGui::GetBackgroundDrawList();
            over->AddRectFilled({at.x - mapPx(4), at.y}, {at.x + size.x + mapPx(4), at.y + size.y}, IM_COL32(15, 20, 18, 230), mapPx(3));
            over->AddText(gFonts.text, font, at, IM_COL32(colour.r, colour.g, colour.b, 255), words);
        }
    }
    if (paths.object && *paths.object < sim.entities().size()) {
        SDL_SetRenderDrawColor(renderer, 255, 230, 90, 255);
        for (const float grow : {6.0f, 8.0f}) drawCircle(renderer, view.toScreen(view.entity(sim, *paths.object)), r + mapPx(grow));
    }
    if (paths.spot) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        for (const float size : {6.0f, 11.0f}) drawCircle(renderer, view.toScreen(*paths.spot), mapPx(size));
    }

    if (hovered && hovered != selected) {
        drawPath(renderer, view, sim, *hovered, {255, 255, 255, 255}, paths.width + mapPx(1), paths.whole,
                 paths.highlightWhole);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        drawCircle(renderer, view.toScreen(view.entity(sim, *hovered)), r + mapPx(10));
    }
    if (selected) {
        drawPath(renderer, view, sim, *selected, {230, 205, 60, 255}, paths.focusWidth, paths.whole,
                 paths.highlightWhole);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        drawEntity(*selected, paths.focusRadius, kFull);  // on top of its path and neighbours
        SDL_SetRenderDrawColor(renderer, 255, 230, 90, 255);
        drawCircle(renderer, view.toScreen(view.entity(sim, *selected)), paths.focusRadius + mapPx(8));
    }

    // What has been dropped in the way.
    for (const sim::Obstacle& rock : sim.obstacles()) {
        const SDL_FPoint at = view.toScreen(rock.at);
        const float size = std::max(mapPx(4), static_cast<float>(rock.radius) * view.pixelsPerMillimetre);
        const int alpha = elsewhere(rock.at) ? 90 : 255;
        ImDrawList* over = ImGui::GetBackgroundDrawList();
        over->AddNgonFilled({at.x, at.y}, size, IM_COL32(125, 118, 108, alpha), 7);
        over->AddNgon({at.x, at.y}, size, IM_COL32(205, 196, 180, alpha), 7, mapPx(1.5f));
    }

    // Echoes, then the live player on top.
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const auto avatars = sim.avatars();
    for (std::size_t i = 0; i < avatars.size(); ++i) {
        const bool live = i + 1 == avatars.size();
        SDL_FColor colour = live ? SDL_FColor{1.0f, 0.3f, 0.9f, 1.0f} : SDL_FColor{0.75f, 0.55f, 1.0f, 0.65f};
        if (paths.filter.active() && !paths.filter.has({By::Avatar, static_cast<int>(i)})) {
            colour.a = 0.18f;
        }
        if (elsewhere(avatars[i].position)) colour.a *= 0.3f;
        const float reach = r + mapPx(live ? 6.0f : 4.0f);
        const SDL_FPoint at = view.toScreen(view.avatar(sim, i));
        if (avatars[i].body != sim::kNoBody) {  // in someone: a ring round them
            ImGui::GetBackgroundDrawList()->AddCircle(
                {at.x, at.y}, reach * 1.6f, ImGui::ColorConvertFloat4ToU32({colour.r, colour.g, colour.b, colour.a}), 0,
                mapPx(2.5f));
        } else if (paths.icons) {  // over the symbols, so that you are never hidden by one
            ImGui::GetBackgroundDrawList()->AddQuadFilled(
                {at.x, at.y - reach}, {at.x + reach, at.y}, {at.x, at.y + reach}, {at.x - reach, at.y},
                ImGui::ColorConvertFloat4ToU32({colour.r, colour.g, colour.b, colour.a}));
        } else {
            drawDiamond(renderer, at, reach, colour);
        }
        if (static_cast<int>(i) == paths.echo) {
            ImGui::GetBackgroundDrawList()->AddCircle({at.x, at.y}, reach * 2.2f, IM_COL32(255, 255, 255, 235), 0,
                                                      mapPx(2.5f));
        }
    }
    ImGui::GetBackgroundDrawList()->PopClipRect();
    SDL_SetRenderClipRect(renderer, nullptr);
}

}  // namespace
