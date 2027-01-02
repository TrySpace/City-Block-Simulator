#include "session.h"

#include <algorithm>
#include <fstream>
#include <string_view>
#include <system_error>

namespace viewer {
namespace {

using Bytes = std::vector<std::uint8_t>;

constexpr std::uint32_t kMagic = 0x53524843;  // "CHRS"
constexpr std::uint32_t kFormat = 18;

// Integers are written little-endian, byte by byte, so the file does not depend on the machine.
template <typename T>
void put(Bytes& out, T value) {
    auto bits = static_cast<std::uint64_t>(value);
    for (std::size_t i = 0; i < sizeof(T); ++i, bits >>= 8) out.push_back(static_cast<std::uint8_t>(bits));
}

// Reads what put() wrote. Running past the end sets `failed` and returns zeroes.
struct Reader {
    const Bytes& in;
    std::size_t at = 0;
    bool failed = false;

    template <typename T>
    T get() {
        if (at + sizeof(T) > in.size()) {
            failed = true;
            return T{};
        }
        std::uint64_t bits = 0;
        for (std::size_t i = 0; i < sizeof(T); ++i) bits |= static_cast<std::uint64_t>(in[at++]) << (8 * i);
        return static_cast<T>(bits);
    }
    // A count of items that the rest of the file must still be able to hold.
    std::size_t count(std::size_t bytesEach) {
        const std::size_t n = get<std::uint32_t>();
        if (n > (in.size() - at) / bytesEach) failed = true;
        return failed ? 0 : n;
    }
};

void putTrack(Bytes& out, const sim::Track& track) {
    put(out, track.loop);
    put(out, track.pathHash);
    put(out, track.length);
    put(out, static_cast<std::uint32_t>(track.commands.size()));
    for (const sim::Command& c : track.commands) {
        put(out, c.tick);
        put(out, static_cast<std::uint8_t>(c.type));
        put(out, c.moveX);
        put(out, c.moveY);
        put(out, c.a);
        put(out, c.b);
        put(out, c.c);
    }
    put(out, static_cast<std::uint32_t>(track.results.size()));
    for (const sim::ActionResult& r : track.results) {
        put(out, r.command);
        put(out, static_cast<std::uint8_t>(r.done));
        put(out, r.condition);
        put(out, r.at.x);
        put(out, r.at.y);
        put(out, r.at.z);
        put(out, r.struck);
    }
    put(out, static_cast<std::uint32_t>(track.walked.size()));
    for (const sim::Vec3i& p : track.walked) {
        put(out, p.x);
        put(out, p.y);
        put(out, p.z);
    }
}

sim::Track getTrack(Reader& in) {
    sim::Track track;
    track.loop = in.get<std::uint32_t>();
    track.pathHash = in.get<std::uint64_t>();
    track.length = in.get<std::uint32_t>();
    const std::size_t commands = in.count(19);
    track.commands.resize(commands);
    for (sim::Command& c : track.commands) {
        c.tick = in.get<std::uint32_t>();
        const auto type = in.get<std::uint8_t>();
        if (type > static_cast<std::uint8_t>(sim::CommandType::PutDown)) in.failed = true;
        c.type = static_cast<sim::CommandType>(type);
        // For an explosion this is its floor.
        const bool floored = c.type == sim::CommandType::Explode || c.type == sim::CommandType::Drop ||
                             c.type == sim::CommandType::Lift;
        const int most = floored ? sim::kMaxFloors - 1 : 1;
        const int least = floored ? -int{sim::kMaxBelow} : -1;
        c.moveX = static_cast<std::int8_t>(std::clamp<int>(in.get<std::int8_t>(), least, most));
        c.moveY = static_cast<std::int8_t>(std::clamp<int>(in.get<std::int8_t>(), -1, 1));
        c.a = in.get<std::int32_t>();
        c.b = in.get<std::int32_t>();
        c.c = in.get<std::int32_t>();
    }
    const std::size_t results = in.count(26);
    track.results.resize(results);
    for (sim::ActionResult& r : track.results) {
        r.command = in.get<std::uint32_t>();
        r.done = in.get<std::uint8_t>() != 0;
        r.condition = in.get<std::uint8_t>();
        r.at.x = in.get<std::int32_t>();
        r.at.y = in.get<std::int32_t>();
        r.at.z = in.get<std::int32_t>();
        r.struck = in.get<std::uint64_t>();
        if (r.command >= track.commands.size()) in.failed = true;
    }
    track.walked.resize(in.count(12));
    for (sim::Vec3i& p : track.walked) {
        p.x = in.get<std::int32_t>();
        p.y = in.get<std::int32_t>();
        p.z = in.get<std::int32_t>();
    }
    return track;
}

std::optional<Bytes> readFile(const std::filesystem::path& file) {
    std::ifstream stream(file, std::ios::binary | std::ios::ate);
    if (!stream) return std::nullopt;
    Bytes bytes(static_cast<std::size_t>(stream.tellg()));
    stream.seekg(0);
    if (!stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))) {
        return std::nullopt;
    }
    return bytes;
}

}  // namespace

Bytes encodeInputs(const std::vector<sim::Track>& echoes, const sim::Track& live) {
    Bytes out;
    put(out, static_cast<std::uint32_t>(echoes.size()));
    for (const sim::Track& track : echoes) putTrack(out, track);
    putTrack(out, live);
    return out;
}

Bytes encodeBaseline(const sim::Simulation& sim) {
    Bytes out;
    for (std::size_t i = 0; i < sim.entities().size(); ++i) {
        const auto route = sim.routeOf(i);
        put(out, sim.entities()[i].type);
        put(out, static_cast<std::uint32_t>(route.size()));
        for (const sim::Waypoint& w : route) {
            put(out, w.tick);
            put(out, w.position.x);
            put(out, w.position.y);
        }
        for (const std::uint32_t friendId : sim.friendsOf(i)) put(out, friendId);
    }
    for (const sim::Place& place : sim.places()) {
        put(out, place.type);
        put(out, place.position.x);
        put(out, place.position.y);
    }
    return out;
}

Bytes encodeSnapshots(const std::vector<std::shared_ptr<const sim::Simulation::Snapshot>>& all) {
    Bytes out;
    put(out, static_cast<std::uint32_t>(all.size()));
    for (const auto& snapshot : all) {
        put(out, snapshot->tick);
        put(out, snapshot->trace);
        put(out, snapshot->play.open);
        put(out, snapshot->play.carrier);
        put(out, static_cast<std::uint8_t>(snapshot->play.delivered + 2 * snapshot->play.completed));
        put(out, static_cast<std::uint32_t>(snapshot->disturbed.size()));
        for (const auto& d : snapshot->disturbed) {
            put(out, d.id);
            put(out, static_cast<std::uint8_t>(d.state));
            put(out, static_cast<std::uint8_t>(d.condition));
            put(out, d.mood);
            for (const sim::Waypoint* w : {&d.motion.from, &d.motion.to}) {
                put(out, w->tick);
                put(out, w->position.x);
                put(out, w->position.y);
                put(out, w->position.z);  // an elevator may be hit or held up high
            }
            put(out, static_cast<std::uint32_t>(d.way ? d.way->size() : 0));
            if (d.way) {
                for (const sim::Waypoint& w : *d.way) {
                    put(out, w.tick);
                    put(out, w.position.x);
                    put(out, w.position.y);
                    put(out, w.position.z);
                }
            }
        }
        put(out, static_cast<std::uint32_t>(snapshot->obstacles.size()));
        for (const sim::Obstacle& o : snapshot->obstacles) {
            put(out, o.at.x);
            put(out, o.at.y);
            put(out, o.at.z);
            put(out, o.radius);
        }
        put(out, static_cast<std::uint32_t>(snapshot->avatars.size()));
        for (const sim::Avatar& avatar : snapshot->avatars) {
            put(out, avatar.position.x);
            put(out, avatar.position.y);
            put(out, avatar.position.z);
            put(out, avatar.moveX);
            put(out, avatar.moveY);
            put(out, avatar.speed);
            put(out, avatar.body);
            put(out, static_cast<std::uint8_t>(avatar.sprint));
            put(out, avatar.pathHash);
        }
    }
    return out;
}

namespace {

std::vector<sim::Simulation::Snapshot> getSnapshots(Reader& in) {
    std::vector<sim::Simulation::Snapshot> all(in.count(20));
    for (auto& snapshot : all) {
        snapshot.tick = in.get<std::uint32_t>();
        snapshot.trace = in.get<std::uint64_t>();
        snapshot.play.open = in.get<std::uint32_t>();
        snapshot.play.carrier = in.get<std::uint32_t>();
        const auto reached = in.get<std::uint8_t>();
        snapshot.play.delivered = reached & 1;
        snapshot.play.completed = reached & 2;
        if (snapshot.play.carrier != sim::kNobody && snapshot.play.carrier > 100'000) in.failed = true;
        snapshot.disturbed.resize(in.count(43));
        for (auto& d : snapshot.disturbed) {
            d.id = in.get<std::uint32_t>();
            const auto state = in.get<std::uint8_t>();
            const auto condition = in.get<std::uint8_t>();
            if (state > static_cast<std::uint8_t>(sim::EntityState::Confused) ||
                condition > static_cast<std::uint8_t>(sim::Condition::Dead)) {
                in.failed = true;
            }
            d.state = static_cast<sim::EntityState>(state);
            d.condition = static_cast<sim::Condition>(condition);
            d.mood = in.get<std::uint8_t>();
            for (sim::Waypoint* w : {&d.motion.from, &d.motion.to}) {
                w->tick = in.get<std::uint32_t>();
                w->position.x = in.get<std::int32_t>();
                w->position.y = in.get<std::int32_t>();
                w->position.z = in.get<std::int32_t>();
            }
            if (const std::size_t points = in.count(16); points > 0) {
                auto way = std::make_shared<std::vector<sim::Waypoint>>(points);
                for (sim::Waypoint& w : *way) {
                    w.tick = in.get<std::uint32_t>();
                    w.position.x = in.get<std::int32_t>();
                    w.position.y = in.get<std::int32_t>();
                    w.position.z = in.get<std::int32_t>();
                }
                if (points < 2) in.failed = true;
                d.way = std::move(way);
            }
        }
        snapshot.obstacles.resize(in.count(16));
        for (sim::Obstacle& o : snapshot.obstacles) {
            o.at.x = in.get<std::int32_t>();
            o.at.y = in.get<std::int32_t>();
            o.at.z = in.get<std::int32_t>();
            o.radius = in.get<std::int32_t>();
        }
        snapshot.avatars.resize(in.count(20));
        for (sim::Avatar& avatar : snapshot.avatars) {
            avatar.position.x = in.get<std::int32_t>();
            avatar.position.y = in.get<std::int32_t>();
            avatar.position.z = in.get<std::int32_t>();
            avatar.moveX = in.get<std::int8_t>();
            avatar.moveY = in.get<std::int8_t>();
            avatar.speed = in.get<std::uint16_t>();
            avatar.body = in.get<std::uint32_t>();
            avatar.sprint = in.get<std::uint8_t>() != 0;
            avatar.pathHash = in.get<std::uint64_t>();
        }
        if (in.failed) break;
    }
    return all;
}

}  // namespace

SaveData capture(const sim::Simulation& sim, const std::vector<std::uint32_t>& affected, std::uint32_t hint) {
    const auto echoes = sim.echoTracks();
    const auto snapshots = sim.snapshots();
    return {sim.sharedTypes(),
            sim.config(),
            sim.loopsCompleted(),
            sim.tick(),
            {echoes.begin(), echoes.end()},
            sim.liveTrack(),
            {sim.resolved().begin(), sim.resolved().end()},
            hint,
            {snapshots.begin(), snapshots.end()},
            affected,
            sim.stateChecksum()};
}

std::optional<std::size_t> writeSession(const std::filesystem::path& file, const SaveData& data) {
    Bytes out;
    put(out, kMagic);
    put(out, kFormat);
    put(out, sim::kRulesVersion);
    const std::string_view version = CHRONO_VERSION;
    put(out, static_cast<std::uint32_t>(version.size()));
    out.insert(out.end(), version.begin(), version.end());
    put(out, data.types->hash());
    put(out, data.config.entityCount);
    put(out, data.config.loopSeconds);
    put(out, data.config.seed);
    put(out, data.config.mapSizeMetres);
    put(out, data.config.map);
    put(out, data.config.routine);
    put(out, data.config.events);
    put(out, data.config.days);
    put(out, data.config.searchesPerTick);
    put(out, data.config.sameSpot);
    put(out, data.config.possessReach);
    put(out, data.loopsCompleted);
    put(out, data.tick);
    const Bytes inputs = encodeInputs(data.echoes, data.live);
    const Bytes baseline = encodeBaseline(sim::Simulation(data.config, data.types));
    out.insert(out.end(), inputs.begin(), inputs.end());
    put(out, static_cast<std::uint32_t>(data.resolved.size()));
    for (const auto& r : data.resolved) {
        put(out, static_cast<std::uint32_t>(r.track));
        put(out, r.cause);
        putTrack(out, r.before);
    }
    put(out, data.hint);
    put(out, static_cast<std::uint32_t>(baseline.size()));
    out.insert(out.end(), baseline.begin(), baseline.end());
    const Bytes snapshots = encodeSnapshots(data.snapshots);
    out.insert(out.end(), snapshots.begin(), snapshots.end());
    put(out, static_cast<std::uint32_t>(data.affected.size()));
    for (const std::uint32_t tick : data.affected) put(out, tick);
    put(out, data.checksum);

    // Write beside the target, then swap in, so a crash cannot leave half a file.
    std::filesystem::path temporary = file;
    temporary += ".tmp";
    {
        std::ofstream stream(temporary, std::ios::binary);
        if (!stream.write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()))) {
            return std::nullopt;
        }
    }
    std::error_code error;
    std::filesystem::rename(temporary, file, error);
    if (error) return std::nullopt;
    return out.size();
}

std::optional<Session> loadSession(const std::filesystem::path& file, std::string& error,
                                   const std::shared_ptr<const sim::Taxonomy>& types) {
    const auto bytes = readFile(file);
    if (!bytes) {
        error = "no saved session";
        return std::nullopt;
    }
    Reader in{*bytes};
    const auto magic = in.get<std::uint32_t>();
    const auto format = in.get<std::uint32_t>();
    if (magic != kMagic || format != kFormat) {
        error = "not a session file of this format";
        return std::nullopt;
    }
    const auto rules = in.get<std::uint32_t>();
    Session session;
    const std::size_t length = in.count(1);
    for (std::size_t i = 0; i < length; ++i) session.version.push_back(static_cast<char>(in.get<std::uint8_t>()));
    if (rules != sim::kRulesVersion) {
        error = "saved by " + session.version + ", which has different simulation rules";
        return std::nullopt;
    }
    if (in.get<std::uint64_t>() != types->hash()) {
        error = "saved with different type definitions (types.json)";
        return std::nullopt;
    }
    session.config.entityCount = in.get<std::uint32_t>();
    session.config.loopSeconds = in.get<std::uint32_t>();
    session.config.seed = in.get<std::uint64_t>();
    session.config.mapSizeMetres = in.get<std::int32_t>();
    session.config.map = in.get<std::uint32_t>();
    session.config.routine = in.get<std::uint32_t>();
    session.config.events = in.get<std::uint32_t>();
    session.config.days = in.get<std::uint32_t>();
    session.config.searchesPerTick = in.get<std::uint32_t>();
    session.config.sameSpot = in.get<std::int32_t>();
    session.config.possessReach = in.get<std::int32_t>();
    session.loopsCompleted = in.get<std::uint32_t>();
    session.tick = in.get<std::uint32_t>();
    const std::size_t echoes = in.count(16);
    for (std::size_t i = 0; i < echoes && !in.failed; ++i) session.echoes.push_back(getTrack(in));
    session.live = getTrack(in);
    const std::size_t resolved = in.count(8);
    for (std::size_t i = 0; i < resolved && !in.failed; ++i) {
        const auto track = in.get<std::uint32_t>();
        const auto cause = in.get<std::uint32_t>();
        session.resolved.push_back({track, cause, getTrack(in)});
    }
    session.hint = in.get<std::uint32_t>();
    const std::size_t baselineSize = in.count(1);
    sim::SimConfig within = session.config;  // a level with nobody in it has no entities at all
    within.entityCount = std::max(within.entityCount, sim::kMinEntities);
    if (in.failed || !(sim::clamped(within) == within) ||
        session.tick >= session.config.loopSeconds * session.config.days * sim::kTicksPerSecond) {
        error = "the file is damaged";
        return std::nullopt;
    }
    const Bytes saved(bytes->begin() + static_cast<std::ptrdiff_t>(in.at),
                      bytes->begin() + static_cast<std::ptrdiff_t>(in.at + baselineSize));
    in.at += baselineSize;
    if (saved != encodeBaseline(sim::Simulation(session.config, types))) {
        error = "the world differs: another version, or its level was edited";
        return std::nullopt;
    }
    session.snapshots = getSnapshots(in);
    session.affected.resize(in.count(4));
    for (std::uint32_t& tick : session.affected) tick = in.get<std::uint32_t>();
    session.checksum = in.get<std::uint64_t>();
    if (in.failed) {
        error = "the file is damaged";
        return std::nullopt;
    }
    return session;
}

}  // namespace viewer
