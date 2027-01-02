// Consistency of the timeline as data: sequences of playing, rewinding, rifts, resolving and
// conflicts, checked against rules that must hold whatever was done. No window.
//
//   sim_timeline                 scripted and random sequences; fails only on a rule not
//                                listed as a known failure
//   sim_timeline --strict        fails on any broken rule
//   sim_timeline --runs 2000     more random sequences per world
//   sim_timeline --seed 17 --world tutorial3     one sequence again
//
// A broken rule is printed with its seed and the shortest sequence found that still breaks it.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "autoplay.h"
#include "sim/random.h"
#include "sim/rifts.h"
#include "sim/simulation.h"
#include "sim/taxonomy.h"

namespace {

using sim::Command;
using sim::RiftWatch;
using sim::Simulation;
using sim::Vec3i;

// Rules broken by the rules of play as they are now. Add a line only for a bug not yet fixed.
const std::set<std::string> kKnown = {};

const std::map<std::string, const char*> kRules = {
    {"past-untouched", "what came before a change is as it was"},
    {"replay-same", "playing a stretch again without new input comes out the same"},
    {"rewind", "you can go back to any earlier tick and forward again to the same state"},
    {"no-mismatch", "no replay mismatches"},
    {"echo-kept", "an Echo's recorded way stays whole while it is being resolved"},
    {"echo-count", "no Echo disappears"},
    {"resolve-keeps-actions", "a resolved Echo still has its way and all its actions"},
    {"resolve-keeps-rest", "before you took over and after you rejoined, a resolved Echo is as it was"},
    {"give-up-restores", "giving up leaves the Echo exactly as it was"},
    {"record-not-ahead", "right after resolving, your own record ends at now"},
    {"no-false-conflict", "a blast that touches nobody gives no conflict"},
    {"rift-reported", "a rift that has happened and is not resolved is reported"},
    {"no-carry-over", "a loop is not left with a rift open or coming"},
    {"walk-rift-noticed", "a rift is noticed also when only your walking (a plate, a door) caused it"},
    {"uncaused-rift-noticed", "a rift is noticed also when nothing you did in this loop brought it about"},
    {"rift-notice-rewind", "a rift notice goes when you rewind to before it opened"},
};

enum class Op : std::uint8_t {
    Walk,      // a: direction 0..8, b: ticks
    GoTo,      // a, b: spot in decimetres
    PickUp,
    PutDown,
    Drop,      // a rock, a, b: decimetres from you
    Blast,     // far from everyone, then watched for a while
    Rewind,    // a: ticks back
    Forward,   // a: ticks on
    TakeBack,
    EndLoop,
    Resolve,
    GiveUp,
    Mend,      // as the Echo: back on plate A and wait to be let go (tutorial 3)
    Script,    // a: the level's own solution up to step a
};

struct Action {
    Op op;
    int a = 0, b = 0;
};

std::string text(const Action& x) {
    char out[64];
    switch (x.op) {
        case Op::Walk: std::snprintf(out, sizeof out, "walk dir(%d,%d) %d ticks", x.a % 3 - 1, x.a / 3 - 1, x.b); break;
        case Op::GoTo: std::snprintf(out, sizeof out, "go to %.1f,%.1f m", x.a / 10.0, x.b / 10.0); break;
        case Op::PickUp: return "pick up";
        case Op::PutDown: return "put down";
        case Op::Drop: std::snprintf(out, sizeof out, "drop rock %.1f,%.1f m from you", x.a / 10.0, x.b / 10.0); break;
        case Op::Blast: return "harmless blast far away";
        case Op::Rewind: std::snprintf(out, sizeof out, "rewind %d ticks", x.a); break;
        case Op::Forward: std::snprintf(out, sizeof out, "play/seek on %d ticks", x.a); break;
        case Op::TakeBack: return "take back (rift cause)";
        case Op::EndLoop: return "end the loop";
        case Op::Resolve: return "resolve the rift";
        case Op::GiveUp: return "give up";
        case Op::Mend: return "as the Echo, go back to A and wait";
        case Op::Script: std::snprintf(out, sizeof out, "level solution up to step %d", x.a); break;
    }
    return out;
}

struct World {
    std::string name;
    sim::SimConfig config;
    std::shared_ptr<const sim::Taxonomy> types;
};

bool sameTrack(const sim::Track& a, const sim::Track& b) {
    return a.commands.size() == b.commands.size() && a.walked == b.walked &&
           std::equal(a.commands.begin(), a.commands.end(), b.commands.begin(), [](const Command& x, const Command& y) {
               return x.tick == y.tick && x.type == y.type && x.a == y.a && x.b == y.b;
           });
}

// How often the sequences got to the interesting places, over all of them.
struct Reached {
    int open = 0, resolving = 0, returned = 0, gaveUp = 0;
} reached;
bool counting = true;  // not while shrinking

// Drives a simulation the way the viewer does, and checks the rules as it goes.
class Run {
public:
    explicit Run(const World& world)
        : s_(world.config, world.types), hist_(s_.loopTicks() + 1) {}

    std::map<std::string, std::string> broken;  // rule, and what was seen first

    void act(const Action& x) {
        switch (x.op) {
            case Op::Walk: walk(x.a % 3 - 1, x.a / 3 - 1, x.b); break;
            case Op::GoTo: goTo({x.a * 100, x.b * 100, 0}); break;
            case Op::PickUp: input(Command::pickUp()); break;
            case Op::PutDown: input(Command::putDown()); break;
            case Op::Drop: {
                const Vec3i at = you();
                input(Command::drop(at.x + x.a * 100, at.y + x.b * 100, sim::kRockRadius));
                break;
            }
            case Op::Blast: blast(); break;
            case Op::Rewind: seek(s_.tick() > static_cast<std::uint32_t>(x.a) ? s_.tick() - x.a : 0); break;
            case Op::Forward: seek(std::min(s_.tick() + x.a, s_.loopTicks() - 1)); break;
            case Op::TakeBack: takeBack(); break;
            case Op::EndLoop: endLoop(); break;
            case Op::Resolve: resolve(); break;
            case Op::GiveUp: giveUp(); break;
            case Op::Mend: mend(); break;
            case Op::Script: script(static_cast<std::size_t>(x.a)); break;
        }
        check();
    }

private:
    Simulation s_;
    RiftWatch watch_;
    std::vector<std::optional<std::uint64_t>> hist_;  // state per tick of this loop, as played
    std::uint32_t conflict_ = 0;                      // as last seen
    std::uint32_t redoneFrom_ = 0xFFFFFFFE;           // the earliest tick an Echo was taken over at

    void fail(const char* rule, const std::string& seen) { broken.emplace(rule, seen); }
    static std::string at(std::uint32_t tick) { return "tick " + std::to_string(tick); }

    Vec3i you() const {
        const sim::Resolution* redo = s_.resolving();
        return s_.avatars()[redo ? redo->track : s_.avatars().size() - 1].position;
    }
    bool stuck() const { return !s_.resolving() && watch_.state().stage == RiftWatch::Stage::Open; }

    // Everything from `from` on is allowed to differ now.
    void forget(std::uint32_t from) {
        for (std::size_t t = from; t < hist_.size(); ++t) hist_[t].reset();
    }
    void newLoop() {
        forget(0);
        watch_.reset();
    }

    // Goes back on a copy to a few earlier ticks and compares with what was played there.
    void checkPast(const char* rule, std::uint32_t before) {
        std::vector<std::uint32_t> known;
        for (std::uint32_t t = 1; t < std::min<std::size_t>(before, hist_.size()); ++t) {
            if (hist_[t]) known.push_back(t);
        }
        if (known.empty()) return;
        for (const std::size_t n : {std::size_t{0}, known.size() / 2, known.size() - 1}) {
            Simulation copy = s_;
            copy.seekTo(known[n]);
            if (copy.tick() != known[n]) fail("rewind", "could not reach " + at(known[n]) + " from " + at(s_.tick()));
            else if (copy.stateChecksum() != *hist_[known[n]]) fail(rule, at(known[n]) + " differs, now at " + at(s_.tick()));
        }
    }

    void check() {
        const std::uint32_t now = s_.tick();
        if (s_.mismatches() != 0) fail("no-mismatch", at(now));
        checkPast("past-untouched", now + 1);
        if (now > 0) {
            Simulation copy = s_;
            const std::uint64_t here = copy.stateChecksum();
            copy.seekTo(0);
            if (copy.tick() != 0) fail("rewind", "could not reach the start from " + at(now));
            copy.seekTo(now);
            if (copy.tick() != now || copy.stateChecksum() != here) fail("rewind", "back and forth differs at " + at(now));
        }
        if (const sim::Resolution* redo = s_.resolving()) {
            const std::size_t have = s_.echoTracks()[redo->track].walked.size(), had = redo->original.walked.size();
            if (have < had) {
                fail("echo-kept", "Echo " + std::to_string(redo->track + 1) + " has " + std::to_string(have) + " of " +
                                      std::to_string(had) + " samples of its way at " + at(now));
            }
        }
    }

    // After the sim moved: the viewer looks for rifts.
    void look() {
        const bool was = watch_.state().stage == RiftWatch::Stage::Open;
        const RiftWatch::State& state = watch_.update(s_);
        if (counting && !was && state.stage == RiftWatch::Stage::Open) ++reached.open;
        if (s_.resolving()) return;
        const auto& mine = s_.liveTrack().commands;
        const bool acted = std::any_of(mine.begin(), mine.end(), [&](const Command& c) {
            return c.tick <= s_.tick() && c.touchesWorld();
        });
        for (const sim::Rift& rift : s_.rifts()) {
            if (rift.tick <= s_.tick() && !acted && state.stage != RiftWatch::Stage::Open) {
                fail(s_.causeOf(rift) == 0 ? "uncaused-rift-noticed" : "walk-rift-noticed", "rift of Echo " + std::to_string(rift.track + 1) + " at " + at(rift.tick) +
                                          ", loop " + std::to_string(s_.loopsCompleted() + 1));
                continue;
            }
            if (rift.tick <= s_.tick() && state.stage != RiftWatch::Stage::Open) {
                fail("rift-reported", "rift of Echo " + std::to_string(rift.track + 1) + " at " + at(rift.tick) +
                                          " not reported at " + at(s_.tick()) + ", loop " +
                                          std::to_string(s_.loopsCompleted() + 1));
            }
        }
    }

    void step() {
        const std::uint32_t loop = s_.loopsCompleted();
        const bool was = s_.resolving() != nullptr;
        sim::Resolution before;
        if (was) before = *s_.resolving();
        const std::size_t echoes = s_.echoTracks().size();
        const bool rifted = watch_.state().stage != RiftWatch::Stage::Calm;
        s_.step();
        if (s_.loopsCompleted() != loop && rifted && !was) {
            fail("no-carry-over", "loop " + std::to_string(loop + 1) + " left with a rift");
        }
        note(loop, was, before, echoes);
    }

    // What to check and keep after a tick.
    void note(std::uint32_t loop, bool was, const sim::Resolution& before, std::size_t echoes) {
        if (s_.loopsCompleted() != loop) {
            newLoop();
            redoneFrom_ = s_.loopTicks();
        } else if (was && !s_.resolving()) {  // out of time
            gaveUp(before);
        } else if (was) {
            const std::uint32_t rejoined = s_.tick();
            if (const auto back = s_.tryReturn()) returned(before, *back, rejoined);
        }
        if (s_.echoTracks().size() < echoes) fail("echo-count", at(s_.tick()));
        if (s_.conflict().tick != conflict_) forget(s_.tick() + 1);
        conflict_ = s_.conflict().tick;
        const std::uint32_t now = s_.tick();
        if (!s_.resolving() && s_.loopsCompleted() == loop) {
            if (hist_[now] && *hist_[now] != s_.stateChecksum()) fail("replay-same", at(now));
            hist_[now] = s_.stateChecksum();
        }
        look();
    }

    // Resolving replaces only the part that broke: from where you rejoin its way, the Echo does
    // what it did, when it did.
    void checkRest(const sim::Resolution& before, std::uint32_t rejoined) {
        const sim::Track &was = before.original, &is = s_.echoTracks()[before.track];
        const auto same = [](const Command& x, const Command& y) {
            return x.tick == y.tick && x.type == y.type && x.a == y.a && x.b == y.b;
        };
        for (std::size_t n = 0; n < was.commands.size(); ++n) {
            const Command& c = was.commands[n];
            if (c.tick <= before.from) {
                if (n >= is.commands.size() || !same(c, is.commands[n])) fail("resolve-keeps-rest", "before: " + at(c.tick));
            } else if (c.tick > rejoined && !c.touchesWorld() &&
                       std::none_of(is.commands.begin(), is.commands.end(), [&](const Command& x) { return same(c, x); })) {
                fail("resolve-keeps-rest", "after: " + at(c.tick) + " is gone");
            }
        }
        for (std::size_t i = 0; i < was.walked.size(); ++i) {
            const bool outside = i < before.from / sim::kWalkSample || i >= rejoined / sim::kWalkSample;
            if (outside && (i >= is.walked.size() || is.walked[i] != was.walked[i])) {
                fail("resolve-keeps-rest", "way differs at " + at(static_cast<std::uint32_t>((i + 1) * sim::kWalkSample)));
                break;
            }
        }
    }

    void returned(const sim::Resolution& before, std::uint32_t back, std::uint32_t rejoined) {
        checkRest(before, rejoined);
        redoneFrom_ = std::min(redoneFrom_, before.from);
        if (counting) ++reached.returned;
        forget(before.from + 1);
        watch_.reset();
        while (s_.tick() < back) {
            s_.step();
            hist_[s_.tick()] = s_.stateChecksum();
        }
        const sim::Track& echo = s_.echoTracks()[before.track];
        if (echo.walked.size() < before.original.walked.size()) {
            fail("resolve-keeps-actions", "way shortened to " + std::to_string(echo.walked.size()) + " samples");
        }
        const auto count = [](const sim::Track& t, sim::CommandType type) {
            return std::count_if(t.commands.begin(), t.commands.end(), [&](const Command& c) { return c.type == type; });
        };
        for (const Command& c : before.original.commands) {
            if (c.touchesWorld() && count(echo, c.type) < count(before.original, c.type)) {
                fail("resolve-keeps-actions", "an action at " + at(c.tick) + " is gone");
            }
        }
        const std::size_t record = s_.liveTrack().walked.size() * sim::kWalkSample;
        if (record > s_.tick()) fail("record-not-ahead", "now " + at(s_.tick()) + ", record to " + at(static_cast<std::uint32_t>(record)));
    }

    void gaveUp(const sim::Resolution& before) {
        if (counting) ++reached.gaveUp;
        forget(before.cause);
        watch_.reset();
        if (!sameTrack(s_.echoTracks()[before.track], before.original)) {
            fail("give-up-restores", "Echo " + std::to_string(before.track + 1) + " differs");
        }
    }

    // A new command of yours, recorded on the next step.
    void input(const Command& command) {
        if (stuck()) return;  // the viewer holds the clock
        checkPast("past-untouched", s_.tick() + 1);
        forget(s_.tick() + 1);
        s_.queue(command);
        // Doing otherwise from before a resolved rift's cause puts that Echo back as it was, which
        // may rightly change the past from where it had been taken over.
        std::vector<std::size_t> had;
        for (const sim::Track& t : s_.echoTracks()) had.push_back(t.commands.size());
        const std::vector<sim::Track> was(s_.echoTracks().begin(), s_.echoTracks().end());
        const std::uint32_t loop = s_.loopsCompleted();
        s_.step();
        bool putBack = false;
        for (std::size_t e = 0; s_.loopsCompleted() == loop && e < was.size(); ++e) {
            putBack |= !sameTrack(was[e], s_.echoTracks()[e]) && !s_.resolving();
        }
        if (putBack) forget(redoneFrom_ + 1);
        note(loop, false, {}, was.size());
    }

    void walk(int x, int y, int ticks) {
        if (stuck()) return;
        input(Command::move(x, y));
        const std::uint32_t loop = s_.loopsCompleted();
        for (int n = 1; n < ticks && !stuck() && s_.loopsCompleted() == loop; ++n) step();
        if (!stuck() && s_.loopsCompleted() == loop) input(Command::move(0, 0));
    }

    void goTo(const Vec3i& to) {
        const auto sign = [](std::int32_t v) { return v > 150 ? 1 : v < -150 ? -1 : 0; };
        std::pair<int, int> sent{9, 9};
        const std::uint32_t loop = s_.loopsCompleted();
        const bool redoing = s_.resolving() != nullptr;
        for (int n = 0; n < 500 && !stuck() && s_.loopsCompleted() == loop && (s_.resolving() != nullptr) == redoing; ++n) {
            const Vec3i p = you();
            const std::pair<int, int> move{sign(to.x - p.x), sign(to.y - p.y)};
            if (move != sent) {
                sent = move;
                input(Command::move(move.first, move.second));
            } else {
                step();
            }
            if (move == std::pair{0, 0}) break;
        }
    }

    void blast() {
        if (stuck() || s_.resolving() || !s_.play()) return;
        const Vec3i far{36'000, 36'000, 0};
        for (const sim::Avatar& a : s_.avatars()) {
            if (sim::distance(a.position, far) < 10'000) return;
        }
        const bool clean = s_.conflict().tick == 0;
        input(Command::explode(far.x, far.y, 1'000));
        const std::uint32_t loop = s_.loopsCompleted();
        for (int n = 0; n < 150 && !stuck() && s_.loopsCompleted() == loop; ++n) step();
        if (clean && s_.conflict().tick != 0 && s_.loopsCompleted() == loop) {
            fail("no-false-conflict", "conflict at " + at(s_.conflict().tick));
            s_.keepConflict();
        }
    }

    // The time bar. The viewer does not allow it while resolving.
    void seek(std::uint32_t to) {
        if (s_.resolving() || to == s_.tick()) return;
        s_.jumpTowards(to);
        if (s_.tick() == to) look();
        while (s_.tick() < to) step();
        if (watch_.state().stage == RiftWatch::Stage::Open && s_.tick() < watch_.state().opened) {
            fail("rift-notice-rewind", "still open at " + at(s_.tick()) + ", opened at " + at(watch_.state().opened));
        }
    }

    void takeBack() {
        if (s_.resolving() || watch_.state().stage == RiftWatch::Stage::Calm) return;
        const std::uint32_t from = watch_.state().cause;
        if (from == 0) return;
        forget(from);
        const bool walked = watch_.state().walked;
        s_.takeBack(from);
        watch_.reset();
        look();
        if (walked) input(Command::move(0, 0));
    }

    // Refused, as in the viewer, while a rift is open or coming.
    void endLoop() {
        if (s_.resolving() || watch_.state().stage != RiftWatch::Stage::Calm) return;
        if (s_.endingWouldRift()) {  // play on instead, up to where it happens
            input(Command::move(0, 0));
            for (std::uint32_t n = s_.tick(); n + 1 < s_.loopTicks() && !stuck(); ++n) step();
            return;
        }
        const std::uint32_t loop = s_.loopsCompleted();
        s_.queue(Command::move(0, 0));
        s_.queue(Command::endLoop());
        forget(s_.tick() + 1);
        for (std::uint32_t n = 0; s_.loopsCompleted() == loop && n <= s_.loopTicks(); ++n) step();
    }

    void resolve() {
        if (s_.resolving() || watch_.state().stage != RiftWatch::Stage::Open) return;
        const RiftWatch::State open = watch_.state();
        if (open.walked || !s_.startResolving(open.rift, open.cause, open.opened)) return;
        if (counting) ++reached.resolving;
        watch_.reset();
    }

    void giveUp() {
        if (!s_.resolving()) return;
        const sim::Resolution before = *s_.resolving();
        s_.giveUp();
        gaveUp(before);
    }

    // Does what the tutorial asks of you as the Echo.
    void mend() {
        if (!s_.resolving()) return;
        goTo({34'000, 14'000, 0});
        for (std::uint32_t n = 0; s_.resolving() && n < s_.loopTicks(); ++n) step();
    }

    // The level's own solution, as autoplay does it.
    void script(std::size_t upTo) {
        if (!s_.play() || s_.loopsCompleted() != 0 || s_.tick() != 0) return;  // only from a fresh world
        viewer::Autoplay autoplay;
        autoplay.on = true;
        while (autoplay.step < upTo && !s_.playState().completed) {
            const bool resolving = s_.resolving() != nullptr;
            const auto next = autoplay.drive(s_);
            if (next == viewer::Autoplay::Next::Done) break;
            if (next == viewer::Autoplay::Next::EndLoop) {
                s_.queue(Command::move(0, 0));
                s_.queue(Command::endLoop());
                const std::uint32_t loop = s_.loopsCompleted();
                while (s_.loopsCompleted() == loop) step();
            }
            if (counting && !resolving && s_.resolving()) ++reached.resolving;
            if (s_.hasQueuedCommands()) forget(s_.tick() + 1);
            step();
        }
    }
};

std::map<std::string, std::string> play(const World& world, const std::vector<Action>& actions) {
    Run run(world);
    for (const Action& x : actions) run.act(x);
    return run.broken;
}

// The shortest sequence found, by leaving actions out, that still breaks the rule.
std::vector<Action> shrink(const World& world, std::vector<Action> actions, const std::string& rule) {
    for (std::size_t chunk = actions.size() / 2 + 1; chunk > 0; chunk /= 2) {
        for (std::size_t from = 0; from < actions.size();) {
            std::vector<Action> less = actions;
            less.erase(less.begin() + static_cast<std::ptrdiff_t>(from),
                       less.begin() + static_cast<std::ptrdiff_t>(std::min(from + chunk, less.size())));
            if (play(world, less).count(rule)) actions = std::move(less);
            else from += chunk;
        }
    }
    return actions;
}

std::vector<Action> randomActions(const World& world, std::uint64_t seed) {
    sim::Random rng(seed);
    const auto below = [&](std::uint32_t n) { return static_cast<int>(rng.next() % n); };
    std::vector<Action> actions;
    const bool level = world.config.map != 0;
    // Often start part way into the level's solution, where the interesting states are.
    if (level && below(3) != 0) actions.push_back({Op::Script, 3 + below(8)});
    if (!level) {  // one loop of walking, to have an Echo to disturb
        actions.push_back({Op::Walk, below(9), 60 + below(300)});
        actions.push_back({Op::EndLoop});
    }
    const int length = 4 + below(14);
    for (int i = 0; i < length; ++i) {
        const int pick = below(100);
        if (pick < 14) actions.push_back({Op::Walk, below(9), 10 + below(200)});
        else if (pick < 30 && level) {
            // Plate A, plate B, the block, the middle, the exit.
            constexpr int kSpots[][2] = {{340, 140}, {100, 280}, {140, 270}, {100, 240}, {35, 120}};
            const int n = below(5);
            actions.push_back({Op::GoTo, kSpots[n][0], kSpots[n][1]});
        } else if (pick < 34 && level) actions.push_back({Op::PickUp});
        else if (pick < 40 && level) actions.push_back({Op::PutDown});
        else if (pick < 40) actions.push_back({Op::Drop, below(121) - 60, below(121) - 60});
        else if (pick < 55) actions.push_back({Op::Rewind, 1 + below(500)});
        else if (pick < 65) actions.push_back({Op::Forward, 1 + below(600)});
        else if (pick < 70) actions.push_back({Op::TakeBack});
        else if (pick < 78) actions.push_back({Op::EndLoop});
        else if (pick < 91) {
            actions.push_back({Op::Resolve});
            if (level && below(2) == 0) actions.push_back({Op::Mend});
        }
        else if (pick < 95) actions.push_back({Op::GiveUp});
        else actions.push_back({Op::Blast});
    }
    return actions;
}

// Tutorial 3 by its solution (steps: 0-2 first loop, 3 end it, 4-7 carry the block to B,
// 8 walk off, 9 resolve, 10-11 as the Echo, 12-13 leave), each time with something else done.
std::vector<std::pair<const char*, std::vector<Action>>> scripted() {
    return {
        {"solve, rewind, play on", {{Op::Script, 12}, {Op::Rewind, 400}, {Op::Forward, 400}}},
        {"solve, then end the loop", {{Op::Script, 12}, {Op::EndLoop}, {Op::Forward, 1700}}},
        {"resolve, then give up", {{Op::Script, 10}, {Op::GiveUp}, {Op::Rewind, 50}}},
        {"resolve, out of time", {{Op::Script, 10}, {Op::GoTo, 100, 240}, {Op::Walk, 4, 1800}}},
        {"open rift, rewind", {{Op::Script, 9}, {Op::Forward, 500}, {Op::Rewind, 200}}},
        {"end the loop with a rift coming", {{Op::Script, 9}, {Op::EndLoop}, {Op::Forward, 1700}}},
        {"solve, then a far blast", {{Op::Script, 12}, {Op::Blast}}},
        {"block put, rewind, choose otherwise", {{Op::Script, 8}, {Op::Rewind, 60}, {Op::Walk, 1, 100}}},
    };
}

}  // namespace

int main(int argc, char** argv) {
    bool strict = false;
    int runs = 150;
    std::optional<std::uint64_t> only;
    std::string onlyWorld;
    for (int i = 1; i < argc; ++i) {
        const auto value = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (std::strcmp(argv[i], "--strict") == 0) strict = true;
        else if (std::strcmp(argv[i], "--runs") == 0) runs = std::atoi(value());
        else if (std::strcmp(argv[i], "--seed") == 0) only = std::strtoull(value(), nullptr, 10);
        else if (std::strcmp(argv[i], "--world") == 0) onlyWorld = value();
    }

    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::directory_iterator(LEVELS_DIR)) files.push_back(entry.path());
    std::sort(files.begin(), files.end());
    std::vector<std::string> texts;
    for (const auto& file : files) {
        std::ifstream in(file, std::ios::binary);
        texts.emplace_back(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    std::string error;
    const auto types = sim::Taxonomy::withLevels(*sim::Taxonomy::builtin(), texts, error);
    std::uint32_t map = 1;
    while (types && map <= types->maps().size() && types->maps()[map - 1].button != "Tutorial 3") ++map;
    if (!types || map > types->maps().size()) {
        std::printf("Tutorial 3 not found: %s\n", error.c_str());
        return 2;
    }
    const sim::MapData& level = types->maps()[map - 1];
    sim::SimConfig tutorial;
    tutorial.map = map;
    tutorial.mapSizeMetres = level.sizeMetres;
    tutorial.entityCount = level.entities;
    tutorial.loopSeconds = level.daySeconds;
    tutorial.startX = level.start->x;
    tutorial.startY = level.start->y;
    const std::vector<World> worlds{{"tutorial3", tutorial, types},
                                    {"open", sim::SimConfig{50, 30, 7, 100}, sim::Taxonomy::builtin()}};

    std::map<std::string, std::string> found;  // rule, first report
    const auto report = [&](const World& world, const std::vector<Action>& actions, const std::string& from) {
        for (const auto& [rule, seen] : play(world, actions)) {
            if (found.count(rule)) continue;
            counting = false;
            const auto small = shrink(world, actions, rule);
            std::string out = from + ": " + play(world, small)[rule] + "\n";
            for (const Action& x : small) out += "      - " + text(x) + "\n";
            found.emplace(rule, out);
            counting = true;
        }
    };
    int sequences = 0;
    if (!only) {
        for (const auto& [name, actions] : scripted()) report(worlds[0], actions, std::string("scripted '") + name + "'"), ++sequences;
    }
    for (const World& world : worlds) {
        if (!onlyWorld.empty() && world.name != onlyWorld) continue;
        const std::uint64_t first = only ? *only : 1, last = only ? *only : static_cast<std::uint64_t>(runs);
        for (std::uint64_t seed = first; seed <= last; ++seed, ++sequences) {
            report(world, randomActions(world, seed), "--world " + world.name + " --seed " + std::to_string(seed));
        }
    }

    int unexpected = 0;
    std::printf("%d sequences; rifts opened %d, resolving %d, returned %d, given up %d\n", sequences, reached.open,
                reached.resolving, reached.returned, reached.gaveUp);
    for (const auto& [rule, what] : kRules) {
        const bool bad = found.count(rule) != 0, known = kKnown.count(rule) != 0;
        if (bad && !known) ++unexpected;
        std::printf("%-22s %-14s %s\n", rule.c_str(), bad ? (known ? "BROKEN (known)" : "BROKEN") : (known ? "holds (listed)" : "holds"), what);
        if (bad) std::printf("    %s", found[rule].c_str());
    }
    return (strict ? !found.empty() : unexpected != 0) ? 1 : 0;
}
