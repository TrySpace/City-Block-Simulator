// The looping simulation: the planned world, the interferences, and every version of the
// player, advanced one fixed tick at a time.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "sim/nav.h"
#include "sim/player.h"
#include "sim/rifts.h"
#include "sim/solids.h"
#include "sim/routes.h"
#include "sim/taxonomy.h"
#include "sim/types.h"

namespace sim {

// The version of the rules. A saved session replays its inputs, so raise this whenever the
// same inputs can give a different result (the reference checksum test shows when).
inline constexpr std::uint32_t kRulesVersion = 15;

inline constexpr std::uint32_t kSnapshotInterval = 5 * kTicksPerSecond;
inline constexpr std::uint32_t kKnockTicks = kTicksPerSecond / 2;  // flight after an explosion
inline constexpr std::uint32_t kStunTicks = 2 * kTicksPerSecond;   // lying still after landing
inline constexpr std::uint32_t kCallTicks = 5 * kTicksPerSecond;   // on the phone
inline constexpr std::int32_t kWitnessReach = 15'000;  // how far outside a blast a death is seen, mm
inline constexpr std::uint32_t kNoFriend = 0xFFFFFFFF;


// Something that happens in a day without any player.
enum class IncidentKind : std::uint8_t { CarCrash, GasExplosion, FoodPoisoning, Collapse, BadNews };
inline constexpr std::uint32_t kNobody = 0xFFFFFFFF;
struct Incident {
    std::uint32_t tick;
    IncidentKind kind;
    Vec3i where;           // where the plan has it; a crash or a collapse follows who it is about
    std::int32_t radius;   // of a blast, or of the room
    int place;             // index into places(), -1 if none
    std::uint32_t subject;  // the car, or the one it is about; kNobody if none
    std::vector<std::uint32_t> involved;  // whom the plan has in it
};

// How far a level you play has got in this loop.
// What you recorded could not happen any more, and the replay of it stopped there.
struct Conflict {
    std::uint32_t tick = 0;  // 0: none
    bool walk = false;       // you could not walk the way you did, rather than not do what you did
};

struct PlayState {
    std::uint32_t open = 0;               // one bit per door of Play::gates
    std::uint32_t carrier = kNobody;      // the avatar that has what is carried
    bool delivered = false;               // it is where it belongs
    bool completed = false;               // you got out
};

class Simulation {
public:
    // Generates all places and routes and puts every entity at tick 0. The config is clamped
    // first. Without types of its own it uses the built-in ones.
    explicit Simulation(const SimConfig& config, std::shared_ptr<const Taxonomy> types = Taxonomy::builtin());

    // Records a command of the live player. It takes effect on the next step(). If the
    // loop was rewound, the live player's previously recorded later commands are dropped.
    void queue(const Command& command);
    // Forgets what was queued and not yet taken in, as when a prompt is answered instead.
    void dropInput() { pending_.clear(); }

    // Advances one tick: commands, entities, players. On reaching the end of the loop the
    // live input log becomes an Echo and the simulation is back at tick 0.
    void step();

    // The level you play, or null: walls stop you, and it can be finished.
    const Play* play() const;
    const PlayState& playState() const { return playState_; }
    bool pressed(int thing) const;
    // Whether the level's block lies on a thing, and whether a rift has been resolved.
    bool placed(int thing) const;
    bool mended() const;  // someone stands on it
    bool isOpen(int thing) const;   // a door
    bool met(const Goal&) const;    // a hint's goal

    // What has been dropped in this loop and lies there now.
    std::span<const Obstacle> obstacles() const { return obstacles_; }
    // Echo actions that came out differently, as far as played.
    std::span<const Rift> rifts() const { return rifts_; }
    // Those that would, up to the last thing any Echo does, if the live player did nothing more.
    std::vector<Rift> foresee() const;
    // A rift resolved in this loop: what brought it about, and the Echo as it was before.
    struct Resolved {
        std::size_t track;
        std::uint32_t cause;
        Track before;
    };
    std::span<const Resolved> resolved() const { return resolved_; }
    // Those read from a save; call after load().
    void adoptResolved(std::vector<Resolved> resolved) {
        std::erase_if(resolved, [&](const Resolved& r) { return r.track >= echoes_.size(); });
        resolved_ = std::move(resolved);
    }
    // Goes up when a resolved Echo is put back as it was, so that what is drawn of it is redone.
    std::uint32_t echoesPutBack() const { return putBack_; }
    // The tick of the live player's doing or step that brought a rift about: stopping just before
    // it avoids the rift. 0 if nothing of theirs in this loop did.
    std::uint32_t causeOf(const Rift& rift) const;
    // Whether standing still for the rest of the loop would still bring about a rift.
    bool endingWouldRift() const;
    // Drops what the live player did from `from` on and goes back to just before it.
    void takeBack(std::uint32_t from);

    // Takes over the Echo of a rift a little before the trouble. Queued commands are its own
    // from then on. False if it cannot be done.
    bool startResolving(const Rift& rift, std::uint32_t cause, std::uint32_t opened);
    const Resolution* resolving() const { return resolution_ ? &*resolution_ : nullptr; }
    // A blast put into a stretch you have already played leaves your recording running.
    // If that no longer works out, this says where it stopped.
    Conflict conflict() const { return conflict_; }
    void keepConflict() { conflict_ = {}; }  // carry on from where it stopped
    void undoMeddling();                     // as it was before the blast
    // Call after every step while resolving. Once the Echo has done what it had to and is back
    // on its way, puts the redone Echo in place, goes to tick 0 and returns the tick to play to.
    std::optional<std::uint32_t> tryReturn();
    // Leaves the Echo as it was and takes back what caused the rift.
    void giveUp();

    // Replaces every version of the player with recorded ones and goes to tick 0 of the
    // loop after `loopsCompleted`. Stepping then replays them. A track with no path hash
    // gets one from its inputs.
    void load(std::vector<Track> echoes, Track live, std::uint32_t loopsCompleted);

    struct Disturbed {
        std::uint32_t id;
        EntityState state;
        Condition condition;
        std::uint8_t mood;
        Motion motion;
        std::shared_ptr<const std::vector<Waypoint>> way;  // the whole of a way round things
    };
    // The state after a tick. Entities that follow their plan are not stored: their state
    // follows from the route and the tick, so only disturbed entities take space.
    struct Snapshot {
        std::uint32_t tick;
        std::uint64_t trace;
        std::vector<Disturbed> disturbed;
        std::vector<Avatar> avatars;
        std::vector<Obstacle> obstacles;
        PlayState play;
    };

    // Goes to another tick of the current loop: from the nearest snapshot, then by replaying
    // the input log. Queued commands are discarded. Ticks at or past the loop end are ignored.
    void seekTo(std::uint32_t tick);
    // What showing the loop backwards keeps between its many small steps: close stops in the
    // stretch being shown, and those of the one before it, worked out a little at a time on a
    // copy of the world. Make it new whenever anything else is done.
    struct Rewind {
        std::vector<std::shared_ptr<const Snapshot>> stops, earlier;
        std::shared_ptr<Simulation> builder;  // the copy that fills `earlier`
        std::uint32_t until = 0;              // and how far it has to get
    };
    void rewindTo(std::uint32_t tick, Rewind& rewind);
    // Does up to `ticks` of the work for the stretch to be shown next.
    void prepareRewind(Rewind& rewind, std::uint32_t ticks) const;
    // The first half of seekTo, for a caller that steps the rest itself: lands at or before
    // `tick`, jumping forward or back over snapshots. Afterwards tick() <= `tick`.
    void jumpTowards(std::uint32_t tick);
    // Snapshots read from a saved session, made by the same inputs as are loaded now. Call
    // after load(). Returns false, keeping none, if they do not fit this world.
    bool adoptSnapshots(std::vector<Snapshot> snapshots);
    // Commands are queued that the next step will record, changing what comes after.
    bool hasQueuedCommands() const { return !pending_.empty(); }

    const SimConfig& config() const { return config_; }
    // How close counts as the same spot, and how far you can reach a body; from now on.
    void setRules(std::int32_t sameSpot, std::int32_t possessReach) {
        config_.sameSpot = std::clamp(sameSpot, kMinSameSpot, kMaxSameSpot);
        config_.possessReach = std::clamp(possessReach, kMinPossessReach, kMaxPossessReach);
    }
    std::uint32_t tick() const { return tick_; }
    std::uint32_t loopTicks() const { return loopTicks_; }
    std::uint32_t loopsCompleted() const { return loopsCompleted_; }

    std::span<const Entity> entities() const { return entities_; }
    // Current positions, same order as entities().
    std::span<const Vec3i> positions() const { return positions_; }
    std::span<const Waypoint> routeOf(std::size_t index) const;
    // How far above its floor it is, mm: a bird on its perch. Follows from where it is and what it
    // is doing, so it is no state of its own; the positions stay those of the floor.
    std::int32_t liftOf(std::size_t index) const;
    // Where it starts and ends every loop: home, for those who have one.
    Vec3i homeOf(std::size_t index) const { return routeOf(index).front().position; }
    const Motion& motionOf(std::size_t index) const { return motions_[index]; }
    // For one that is off its plan and walking: the points still ahead of it, the goal last.
    std::vector<Vec3i> wayAhead(std::size_t index) const;
    // A corner of the way someone took while off their plan.
    struct TrailPoint {
        std::uint32_t tick = 0;
        Vec3i at;
        bool starts = false;  // where they left the plan: no line from the point before
        bool ends = false;    // where they were back on it
    };
    // The detours of this loop so far, in tick order. A record for showing: nothing in the
    // world reads it. After a rewind it still holds what comes later, until new input changes it.
    std::span<const TrailPoint> trailOf(std::size_t index) const {
        return index < trails_.size() ? std::span<const TrailPoint>(trails_[index]) : std::span<const TrailPoint>();
    }
    // Why someone's day is not going as planned.
    enum class Upset : std::uint8_t { Held, Knocked, Calling, Hurt, Ill, BadNews, Died, Blocked };
    // One such stretch. For those that mean rest, `until` is when they will be back at it,
    // known from the start; for the others it grows while it lasts.
    struct PlanChange {
        std::uint32_t from = 0, until = 0;
        Upset why = Upset::Held;
        bool over = false;  // back on the plan
    };
    // The changes to the days of this loop so far, of the living. For showing only, like trails.
    std::span<const PlanChange> changesOf(std::size_t index) const {
        return index < changes_.size() ? std::span<const PlanChange>(changes_[index]) : std::span<const PlanChange>();
    }
    // What the plan is about from each waypoint of routeOf() to the next.
    std::span<const Activity> planOf(std::size_t index) const {
        return std::span<const Activity>(activities_).subspan(entities_[index].firstWaypoint,
                                                              entities_[index].waypointCount);
    }
    // The place it always goes to for a role (work, study), as an index into places(); -1 if none.
    int regularPlaceOf(std::size_t index, Role role) const;

    // The predefined map this world is, or null for open ground.
    const MapData* map() const {
        if (config_.map == kRandomMap) return generated_.get();
        return config_.map == 0 ? nullptr : &types_->maps()[config_.map - 1];
    }
    // Buildings and other fixed spots.
    std::span<const Place> places() const { return places_; }
    // What is going to happen this loop if nobody interferes, in order of time.
    std::span<const Incident> incidents() const { return incidents_; }
    // Whom an incident really changed, once it has been played; empty if it was prevented.
    // Null if this run has not played it (jumped over it from a loaded snapshot).
    const std::vector<std::uint32_t>* affectedBy(std::size_t incident) const {
        return incident < outcomes_.size() && outcomes_[incident] ? &*outcomes_[incident] : nullptr;
    }
    // The inside of each place (empty with the stress routine).
    std::span<const Room> rooms() const { return rooms_; }
    // The rooms and corridor of each place, beside rooms(); no chambers where there are none.
    std::span<const Interior> interiors() const { return interiors_; }
    const Taxonomy& types() const { return *types_; }
    const std::shared_ptr<const Taxonomy>& sharedTypes() const { return types_; }
    // Display name, derived from the type and id, so no name storage is needed.
    std::string nameOf(std::size_t index) const;
    // The job of an NPC whose occupation works; null for everyone else.
    const Job* jobOf(std::size_t index) const { return jobs_[index] ? &*jobs_[index] : nullptr; }
    std::string companyName(int company) const;
    // How the entity feels: Mood bits.
    std::uint8_t moodOf(std::size_t index) const { return moods_[index]; }
    // What its plan has it about right now, whether or not it is following the plan.
    Activity activityOf(std::size_t index) const;
    // The up to two friends of an NPC (kNoFriend where there is none).
    const std::array<std::uint32_t, 2>& friendsOf(std::size_t index) const { return friends_[index]; }

    // one avatar per Echo (same order as echoTracks()), then the live player last.
    std::span<const Avatar> avatars() const { return avatars_; }
    std::span<const Track> echoTracks() const { return echoes_; }
    const Track& liveTrack() const { return live_; }

    // Hash of the current state (tick, entities, players).
    std::uint64_t stateChecksum() const;
    // Hash over the entities on every tick of the last complete loop.
    std::optional<std::uint64_t> lastLoopChecksum() const { return lastLoop_; }
    // Loops that should have repeated the previous one but did not, plus replayed
    // Echoes that left their recorded path. Anything above 0 is a bug.
    std::uint32_t mismatches() const { return mismatches_; }

    // Of the current loop, in tick order: every 5 s that has been played, also past the
    // current tick after a seek back, until new input changes that future. A snapshot is
    // never changed once made, so another thread may keep reading one.
    std::span<const std::shared_ptr<const Snapshot>> snapshots() const { return snapshots_; }
    std::size_t snapshotCount() const { return snapshots_.size(); }
    std::size_t snapshotBytes() const;

private:
    void resetToStart();             // tick 0, everyone on plan, players at spawn
    void restore(const Snapshot&);
    std::shared_ptr<const Snapshot> capture() const;
    void takeSnapshot();
    void finishLoop();
    void apply(std::size_t track, std::size_t command);
    ActionResult act(std::size_t track, const Command&);  // does it to the world
    ActionResult possess(Avatar& avatar, std::uint32_t id);  // possession.cpp, as are the next two
    bool leaveBody(Avatar& avatar);
    void walkBody(Avatar& avatar);
    void judge(std::size_t track, std::uint32_t command, ActionResult result);  // rifts.cpp
    void forgetFuture(std::uint32_t from);
    // Puts back the Echoes that were done again because of something of yours at `from` or later,
    // which is about to be dropped.
    void unresolve(std::uint32_t from);  // rifts.cpp
    bool shut(const Vec3i& at, std::int32_t margin) const;  // play.cpp, as are the next two
    Vec3i throughWalls(const Vec3i& from, const Vec3i& to) const;
    ActionResult pickUp(std::size_t track);
    ActionResult putDown(std::size_t track);
    void layBlock();                           // it lies solid, as a rock does
    bool isBlock(const Obstacle& o) const;     // the obstacle it then is
    std::int32_t blockRadius() const;          // wider where it has settled over a plate
    // An Echo that the block over its plate keeps out is a rift, however near it got.
    void noteKeptOut(std::size_t track, const Vec3i& tried);
    bool onMendPlate(const Vec3i& at) const;  // true where a level names none
    void updatePlay();
    bool obstructed(const Vec3i& at) const;  // obstacles.cpp, as are the next ones
    void reroute(std::size_t index);         // an entity with something in its way looks for another
    void stopAtRocks(std::size_t index, const Vec3i& was);  // none walks into what is dropped
    bool blockedAhead(std::size_t index) const;
    bool planClear(std::size_t index, std::uint32_t from) const;  // for a little while from there
    void walkOn(std::size_t index);          // to where it was going for help or home
    void pause(std::size_t index);           // no way there: stand a while and look again
    // The rocks someone at `from` has to get round, and whether a way misses them.
    std::vector<Obstacle> rocksFrom(const Vec3i& from) const;
    static bool passes(const std::vector<Obstacle>& rocks, Vec3i from, const std::vector<Vec3i>& way);
    bool reachable(const Vec3i& from, const Vec3i& to) const;  // cheap: any way at all, rocks and all
    std::vector<Vec3i> roundRocks(const Vec3i& from, const Vec3i& to) const;  // on open ground
    void walkAvatar(Avatar& avatar);         // a player is stopped by it
    void noteWalk(std::size_t track);        // and an Echo that is, opens a rift
    // The track that queued commands go into, as a number and itself.
    std::size_t controlled() const { return resolution_ ? resolution_->track : echoes_.size(); }
    Track& controlledTrack() { return resolution_ ? echoes_[resolution_->track] : live_; }
    // Reactions. Every way of leaving the plan goes through these, whatever the kind of entity.
    // Free to react: unhurt, and following the plan or on the way back to it.
    bool canAct(std::size_t index) const;
    // Stays where it is in a state, for so many ticks (0: until something else moves it on).
    void halt(std::size_t index, EntityState state, std::uint32_t ticks);
    // Goes down: thrown to a spot, or falling where it stands.
    void knock(std::size_t index, const Vec3i& to);
    // Gets on with things after being stopped: to care if hurt, else back to the plan.
    void recover(std::size_t index);
    // Goes home at its quickest and stays there.
    void goHome(std::size_t index);
    // A wait of its own, so that many who start together do not all finish on one tick.
    std::uint32_t ownDelay(std::size_t index, std::uint32_t spread = kTicksPerSecond) const {
        return entities_[index].id % spread;
    }
    Vec3i careTarget(std::size_t index) const;  // where this one takes an injury or illness
    void startReturn(std::size_t index);  // plan the way back from where it is now
    std::uint64_t explode(const Command&);  // returns who it caught and how badly, hashed
    void makePlaces();               // the buildings of a random world, from the seed
    void makeRooms();                // the inside of every place
    void makeIncidents();            // what happens by itself, from the seed (incidents.cpp)
    void writtenIncidents();         // or as a level writes it
    void sortIncidents();            // into the order they happen
    void happen(const Incident&);
    bool living(std::size_t index) const { return (*types_)[entities_[index].type].living; }
    void makeFriends();              // friend circles of three NPCs, from the seed
    void makeJobs();                 // positions and pay, from the seed (jobs.cpp)
    // The written entry of an entity of a level, or null.
    const CastMember* castOf(std::size_t index) const {
        const MapData* data = map();
        return data && index < data->cast.size() ? &data->cast[index] : nullptr;
    }
    int placeOfThing(int thing) const;  // the place a thing of the map is, -1 if none
    void seekCare(std::size_t index);  // limps to its care target and rests
    // Walks to a target, round whatever is in the way; on arrival the entity rests.
    void walkTo(std::size_t index, const Vec3i& target, std::int64_t speed, EntityState state);
    void reactToDeaths(const Vec3i& centre, std::int64_t radius, const std::vector<std::size_t>& dead);
    void updateEntity(std::size_t index);
    Vec3i plannedPosition(std::size_t index, std::uint32_t tick) const;
    void layOut();                   // places, doors and destinations of the map
    // Sends an entity along a way at a speed, from now; it is there on `arrive` or later.
    void sendAlong(std::size_t index, std::vector<Vec3i> way, std::int64_t speed, std::uint32_t arrive);
    std::vector<Vec3i> wayBetween(const Vec3i& from, const Vec3i& to) const;
    // Makes the segment of the way that contains the current tick the current motion.
    void followWay(std::size_t index);
    std::uint32_t arrival(std::size_t index) const;

    SimConfig config_;
    std::shared_ptr<const Taxonomy> types_;
    std::uint32_t loopTicks_ = 0;
    std::uint32_t tick_ = 0;
    std::uint32_t loopsCompleted_ = 0;
    std::uint32_t mismatches_ = 0;

    // All arrays are indexed by entity, except waypoints_ which is shared.
    std::vector<Entity> entities_;
    std::vector<Waypoint> waypoints_;
    std::vector<Activity> activities_;  // one per waypoint
    std::vector<std::uint64_t> habits_;  // per entity, what picks its regular places
    std::vector<std::uint8_t> moods_;
    std::vector<std::uint32_t> cursors_;  // current route segment, only used while Neutral
    std::vector<Vec3i> positions_;
    std::vector<Motion> motions_;         // only meaningful while not Neutral
    std::vector<std::array<std::uint32_t, 2>> friends_;
    std::vector<Place> places_;
    std::vector<int> placeThing_;  // on a map: the thing each place belongs to
    std::vector<std::optional<Job>> jobs_;
    std::shared_ptr<const MapData> generated_;  // of a random map
    std::shared_ptr<Nav> nav_;       // only on a map; a copy of the world shares it
    std::shared_ptr<const Solids> solids_;  // likewise
    std::vector<int> anchors_, homes_, sights_;
    std::vector<std::uint32_t> residents_;
    std::vector<Room> rooms_;            // per place; empty with the stress routine
    std::vector<Interior> interiors_;    // per place, beside rooms_
    std::vector<Incident> incidents_;
    std::vector<std::optional<std::vector<std::uint32_t>>> outcomes_;  // per incident; not state
    Ground ground() const;
    std::vector<std::shared_ptr<const std::vector<Waypoint>>> ways_;  // null for a straight motion
    std::vector<std::vector<TrailPoint>> trails_;  // per entity; not state
    void recordTrail(std::size_t index, const Vec3i& was);
    void forgetRecords(std::uint32_t from);  // trails and plan changes at or after a tick
    // The whole days a reason to rest keeps someone from their plan, 0 if it is not one.
    static std::uint32_t daysOff(Upset why) {
        return why == Upset::Hurt || why == Upset::Ill ? 2 : why == Upset::BadNews ? 1 : 0;
    }
    // Whether anything about it differs from what its route alone would say.
    bool disturbed(std::size_t index) const {
        const Entity& e = entities_[index];
        return e.state != EntityState::Neutral || e.condition != Condition::Healthy || moods_[index] != 0;
    }
    // Who is alive and, by the plan, within reach of a spot at a tick.
    std::vector<std::uint32_t> livingNear(const Vec3i& where, std::int64_t reach, std::uint32_t tick) const;
    mutable std::uint32_t searches_ = 0;  // ways searched on this tick; starts over every step
    bool maySearch() const { return searches_ < config_.searchesPerTick; }
    std::vector<std::vector<PlanChange>> changes_;  // per entity; not state
    void recordChange(std::size_t index);
    // The tick at which someone resting gets on with their life again, on a later day.
    void endRest(std::size_t index);

    std::vector<Track> echoes_;
    Track live_;
    std::vector<Avatar> avatars_;         // echoes_.size() + 1
    std::vector<std::size_t> next_;       // per track, the next command to replay
    std::vector<Command> pending_;        // queued live commands
    std::vector<std::shared_ptr<const Snapshot>> snapshots_;  // of the current loop, in tick order

    std::vector<Obstacle> obstacles_;
    PlayState playState_;
    std::vector<Rift> rifts_;             // of this loop; not state
    std::optional<Resolution> resolution_;
    std::vector<Resolved> resolved_;  // oldest first
    std::uint32_t putBack_ = 0;
    std::uint32_t replayUntil_ = 0;  // up to this tick the present you is held to the recording
    std::uint32_t meddled_ = 0;      // when the blast went in
    std::optional<Track> unmeddled_;  // the recording before that
    Conflict conflict_;
    bool broke_ = false;  // on this tick
    void takeInput();     // what was queued goes into the log
    void stopReplay();
    void forgetMeddling();
    bool forecasting_ = false;            // a copy looking ahead: no loop ends
    std::uint64_t trace_ = 0;             // running hash of the loop in progress
    std::optional<std::uint64_t> lastLoop_;
};

}  // namespace sim
