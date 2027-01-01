#include "session.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <system_error>

namespace viewer {
namespace {

using Bytes = std::vector<std::uint8_t>;

constexpr std::uint32_t kMagic = 0x53524843;  // "CHRS"
constexpr std::uint32_t kFormat = 1;
constexpr std::int16_t kWide = std::numeric_limits<std::int16_t>::min();  // "full values follow"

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
}

sim::Track getTrack(Reader& in) {
    sim::Track track;
    track.loop = in.get<std::uint32_t>();
    track.pathHash = in.get<std::uint64_t>();
    const std::size_t commands = in.count(19);
    track.commands.resize(commands);
    for (sim::Command& c : track.commands) {
        c.tick = in.get<std::uint32_t>();
        const auto type = in.get<std::uint8_t>();
        if (type > static_cast<std::uint8_t>(sim::CommandType::Explode)) in.failed = true;
        c.type = static_cast<sim::CommandType>(type);
        c.moveX = static_cast<std::int8_t>(std::clamp<int>(in.get<std::int8_t>(), -1, 1));
        c.moveY = static_cast<std::int8_t>(std::clamp<int>(in.get<std::int8_t>(), -1, 1));
        c.a = in.get<std::int32_t>();
        c.b = in.get<std::int32_t>();
        c.c = in.get<std::int32_t>();
    }
    return track;
}

void putPlayers(Bytes& out, const Frame& frame) {
    put(out, static_cast<std::uint32_t>(frame.players.size()));
    for (const sim::Vec3i& p : frame.players) {
        put(out, p.x);
        put(out, p.y);
    }
}

void putFull(Bytes& out, const EntityFrame& e) {
    put(out, e.x);
    put(out, e.y);
    put(out, e.state);
    put(out, e.condition);
}

std::vector<Frame> getFramesDelta(Reader& in, std::size_t entities) {
    std::vector<Frame> frames(in.count(4));
    for (std::size_t f = 0; f < frames.size() && !in.failed; ++f) {
        Frame& frame = frames[f];
        frame.players.resize(in.count(8));
        for (sim::Vec3i& p : frame.players) {
            p.x = in.get<std::int32_t>();
            p.y = in.get<std::int32_t>();
        }
        if (f == 0) {
            frame.entities.resize(entities);
            for (EntityFrame& e : frame.entities) {
                e.x = in.get<std::int32_t>();
                e.y = in.get<std::int32_t>();
                e.state = in.get<std::uint8_t>();
                e.condition = in.get<std::uint8_t>();
            }
            continue;
        }
        frame.entities = frames[f - 1].entities;
        Bytes changed((entities + 7) / 8);
        for (std::uint8_t& bits : changed) bits = in.get<std::uint8_t>();
        for (std::size_t i = 0; i < entities && !in.failed; ++i) {
            if ((changed[i / 8] & (1u << (i % 8))) == 0) continue;
            EntityFrame& e = frame.entities[i];
            const auto dx = in.get<std::int16_t>();
            if (dx == kWide) {
                e.x = in.get<std::int32_t>();
                e.y = in.get<std::int32_t>();
            } else {
                e.x += dx;
                e.y += in.get<std::int16_t>();
            }
            const auto status = in.get<std::uint8_t>();
            e.state = status & 0x0F;
            e.condition = status >> 4;
        }
    }
    return frames;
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

bool StateRecorder::fits(const sim::SimConfig& config) {
    return static_cast<std::size_t>(config.entityCount) * config.loopSeconds * sizeof(EntityFrame) <= kMaxBytes;
}

void StateRecorder::record(const sim::Simulation& sim) {
    if (sim.tick() % sim::kTicksPerSecond != 0 || !fits(sim.config())) return;
    const std::size_t second = sim.tick() / sim::kTicksPerSecond;
    // A rewind or a new loop makes the later frames stale.
    if (second < frames_.size()) frames_.resize(second);
    if (second != frames_.size()) return;  // recording started in the middle of a loop

    Frame frame;
    frame.entities.resize(sim.entities().size());
    for (std::size_t i = 0; i < frame.entities.size(); ++i) {
        const sim::Entity& e = sim.entities()[i];
        const sim::Vec3i& p = sim.positions()[i];
        frame.entities[i] = {p.x, p.y, static_cast<std::uint8_t>(e.state), static_cast<std::uint8_t>(e.condition)};
    }
    for (const sim::Avatar& avatar : sim.avatars()) frame.players.push_back(avatar.position);
    frames_.push_back(std::move(frame));
}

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
        put(out, static_cast<std::uint8_t>(sim.entities()[i].kind));
        put(out, static_cast<std::uint32_t>(route.size()));
        for (const sim::Waypoint& w : route) {
            put(out, w.tick);
            put(out, w.position.x);
            put(out, w.position.y);
        }
        for (const std::uint32_t friendId : sim.friendsOf(i)) put(out, friendId);
    }
    for (const sim::Place& place : sim.places()) {
        put(out, static_cast<std::uint8_t>(place.kind));
        put(out, place.position.x);
        put(out, place.position.y);
    }
    return out;
}

Bytes encodeFramesFull(const std::vector<Frame>& frames) {
    Bytes out;
    put(out, static_cast<std::uint32_t>(frames.size()));
    for (const Frame& frame : frames) {
        putPlayers(out, frame);
        for (const EntityFrame& e : frame.entities) putFull(out, e);
    }
    return out;
}

Bytes encodeFramesDelta(const std::vector<Frame>& frames) {
    Bytes out;
    put(out, static_cast<std::uint32_t>(frames.size()));
    for (std::size_t f = 0; f < frames.size(); ++f) {
        const Frame& frame = frames[f];
        putPlayers(out, frame);
        if (f == 0) {
            for (const EntityFrame& e : frame.entities) putFull(out, e);
            continue;
        }
        const Frame& before = frames[f - 1];
        const std::size_t mask = out.size();
        out.resize(mask + (frame.entities.size() + 7) / 8, 0);
        for (std::size_t i = 0; i < frame.entities.size(); ++i) {
            const EntityFrame& e = frame.entities[i];
            const EntityFrame& old = before.entities[i];
            if (e == old) continue;
            out[mask + i / 8] |= static_cast<std::uint8_t>(1u << (i % 8));
            const std::int64_t dx = static_cast<std::int64_t>(e.x) - old.x, dy = static_cast<std::int64_t>(e.y) - old.y;
            if (std::abs(dx) <= 32767 && std::abs(dy) <= 32767) {
                put(out, static_cast<std::int16_t>(dx));
                put(out, static_cast<std::int16_t>(dy));
            } else {
                put(out, kWide);
                put(out, e.x);
                put(out, e.y);
            }
            put(out, static_cast<std::uint8_t>(e.state | (e.condition << 4)));
        }
    }
    return out;
}

Bytes encodeSnapshots(const sim::Simulation& sim) {
    Bytes out;
    for (const sim::Simulation::Snapshot& snapshot : sim.snapshots()) {
        put(out, snapshot.tick);
        put(out, snapshot.trace);
        put(out, static_cast<std::uint32_t>(snapshot.disturbed.size()));
        for (const auto& d : snapshot.disturbed) {
            put(out, d.id);
            put(out, static_cast<std::uint8_t>(d.state));
            put(out, static_cast<std::uint8_t>(d.condition));
            for (const sim::Waypoint* w : {&d.motion.from, &d.motion.to}) {
                put(out, w->tick);
                put(out, w->position.x);
                put(out, w->position.y);
            }
        }
        for (const sim::Avatar& avatar : snapshot.avatars) {
            put(out, avatar.position.x);
            put(out, avatar.position.y);
            put(out, avatar.moveX);
            put(out, avatar.moveY);
            put(out, avatar.speed);
            put(out, avatar.pathHash);
        }
    }
    return out;
}

std::optional<std::size_t> saveSession(const std::filesystem::path& file, const sim::Simulation& sim,
                                       const StateRecorder& recorder) {
    Bytes out;
    put(out, kMagic);
    put(out, kFormat);
    const sim::SimConfig& config = sim.config();
    put(out, config.entityCount);
    put(out, config.loopSeconds);
    put(out, config.seed);
    put(out, config.mapSizeMetres);
    put(out, sim.loopsCompleted());
    put(out, sim.tick());
    const std::vector<sim::Track> echoes(sim.echoTracks().begin(), sim.echoTracks().end());
    const Bytes inputs = encodeInputs(echoes, sim.liveTrack());
    const Bytes baseline = encodeBaseline(sim);
    const Bytes frames = encodeFramesDelta(recorder.frames());
    out.insert(out.end(), inputs.begin(), inputs.end());
    put(out, static_cast<std::uint32_t>(baseline.size()));
    out.insert(out.end(), baseline.begin(), baseline.end());
    out.insert(out.end(), frames.begin(), frames.end());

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

std::optional<Session> loadSession(const std::filesystem::path& file, std::string& error) {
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
    Session session;
    session.config.entityCount = in.get<std::uint32_t>();
    session.config.loopSeconds = in.get<std::uint32_t>();
    session.config.seed = in.get<std::uint64_t>();
    session.config.mapSizeMetres = in.get<std::int32_t>();
    session.loopsCompleted = in.get<std::uint32_t>();
    session.tick = in.get<std::uint32_t>();
    const std::size_t echoes = in.count(16);
    for (std::size_t i = 0; i < echoes && !in.failed; ++i) session.echoes.push_back(getTrack(in));
    session.live = getTrack(in);
    const std::size_t baselineSize = in.count(1);
    if (in.failed || !(sim::clamped(session.config) == session.config) ||
        session.tick >= session.config.loopSeconds * sim::kTicksPerSecond) {
        error = "the file is damaged";
        return std::nullopt;
    }
    const Bytes saved(bytes->begin() + static_cast<std::ptrdiff_t>(in.at),
                      bytes->begin() + static_cast<std::ptrdiff_t>(in.at + baselineSize));
    in.at += baselineSize;
    if (saved != encodeBaseline(sim::Simulation(session.config))) {
        error = "saved by a version that generates a different world";
        return std::nullopt;
    }
    session.frames = getFramesDelta(in, session.config.entityCount);
    if (in.failed) {
        error = "the file is damaged";
        return std::nullopt;
    }
    return session;
}

}  // namespace viewer
