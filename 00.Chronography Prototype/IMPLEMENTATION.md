# Implementation: stages 1 and 2
Status: both built and tested on 2027-01-01. Build commands are in `stack/LIBRARIES.md`.

## Decisions
- C++ simulation library, separate from a small SDL + Dear ImGui viewer. Language rules in `stack/CPP.md`.
- Movement is in real seconds, at 30 ticks per second. Any in-game clock is cosmetic.
- Integer (fixed-point) positions, fixed tick, our own seeded random generator.
- Routes are timed waypoints, mostly tweens between them, so interference can replace the rest of a route.
- A debug panel tweaks settings. Settings are saved locally, with a reset-to-defaults button, and reset after a crash.
- Random routes are generated from a saved seed. Z is stored but stays 0.
- Recording (from stage two): an input log is the source of truth; snapshots of the full world state are saved periodically for jumping to a timestamp and quick rewinds. The snapshot interval is set by measuring.
- Rerouting (later): a changed path takes effect on a tick fixed at the moment of interference, even if calculating it is spread out, so loops stay identical.
- The simulation does not use the GPU. Compute shaders are possible later for visuals and untouched background crowds.

## Prepare for
NPC properties (relationships, home, work, safe spaces and more) will grow into complex graphs, used to replan a day after trauma (stage eight). Intended shape: keep them in their own tables that refer to entities and places by id, not as fields of `Entity`, so the per-tick data stays small. Not built yet.

## Stage 1 done when
| Criterion | State |
|---|---|
| 1,000 entities run smoothly on an older PC | Open: not tried on an older PC |
| 10,000 entities measured | Done |
| Every loop produces an identical state checksum | Done |

## Deviations from the plan
- Step length shrinks for loops under about 20 s so that entities still move.
- The viewer has command-line options for unattended checks.
- Stage 2: objects thrown by an explosion stay where they land; NPCs and creatures walk back.

## Layout
- `sim/core`: simulation library (`types.h`, `random.h`, `routes.*`, `player.*`, `simulation.*`). No UI, graphics or file access.
- `sim/viewer`: SDL + ImGui application (`main.cpp`), settings and crash marker (`settings.*`), click picking (`pick.h`).
- `sim/tests`: `sim_tests` (determinism, interference, rewind, settings, picking) and `sim_bench` (core timings), both without a window.
- `sim/config/defaults.json`: default settings, copied next to the viewer when it is built.

## Time
- Loop length: 60 s by default, 1 to 3600 s. 30 ticks per second (1800 ticks).
- The loop restarts automatically. Closing it early comes later.
- The viewer can pause, restart, rewind 5 s and run at 1x to 32x. An overloaded run slows down instead of freezing.

## Data
| Type | Fields | Bytes |
|---|---|---|
| `Vec3i` | int32 x, y, z in millimetres (z is 0 for now) | 12 |
| `Waypoint` | uint32 tick, `Vec3i` position | 16 |
| `EntityKind` (uint8 enum) | `Npc`, `Creature`, `StaticObject`, `RollingObject` | 1 |
| `EntityState` (uint8 enum) | `Neutral`, `Held`, `Knocked`, `Returning`, `Displaced` | 1 |
| `Entity` | uint32 id, first waypoint, waypoint count; state, kind (+2 padding) | 16 |
| `Motion` | from and to `Waypoint`, replaces the plan while not neutral | 32 |
| `CommandType` (uint8 enum) | `Move`, `Hold`, `Release`, `Explode` | 1 |
| `Command` | uint32 tick, type, move x and y, three int32 arguments | 20 |
| `Avatar` | position, move x and y, uint64 path hash | 24 |
| `SimConfig` | entity count, loop seconds, seed, map size | 24 |

- All waypoints are in one shared array; each entity owns a slice. Per entity there is also a segment cursor (4 bytes), position (12) and `Motion` (32).
- Names are derived from the id and kind and not stored.
- A route starts at tick 0, ends on the last tick where it started, and has strictly increasing ticks. Between waypoints the position is an integer linear tween; standing still is two equal waypoints.

## Entities
- Seeded SplitMix64, one stream per entity, so changing the entity count keeps existing routes.
- 60% NPCs: walk 0.8 to 2.0 m/s in steps up to 25 m, pause up to 5 s; 15% of them stay put.
- 20% creatures: 0.5 to 3.0 m/s in hops up to 10 m, pause up to 2 s.
- 15% static objects; 5% rolling tubes that roll 3 to 12 m back and forth at 1 to 3 m/s.

## Interference
- Hold stops an entity. Release sends it in a straight line to the earliest point where it can meet its plan (running 3 m/s, creatures 4 m/s). If it cannot get home in time it stays `Returning` until the loop restarts.
- Explosion: everything in the radius is thrown up to 5 m outwards (0.5 s). NPCs and creatures lie stunned for 2 s and then return; objects stay (`Displaced`). Radius: 2 m plus 10 m per second of holding.
- The last interaction wins: commands on one tick apply oldest version first.

## Players and recording
- The player moves at 2.5 m/s (WASD) from the middle of the map and is not affected by anything.
- Everything a player does is a `Command` with its tick. Each loop with input becomes a `Track`, replayed by a past self in all later loops. Finished tracks are never edited.
- Snapshots every 5 s hold the disturbed entities and the avatars; undisturbed entities follow from their route and the tick, so the full world state is restored from little data.
- Rewind restores the nearest snapshot and replays. The live log is kept, and plays out again, until you give new input; that drops the live commands from that tick on.

## Time rifts (not built)
What the design in `../MECHANICS.md` needs, and what is there:
- Take over a past self from a tick: its track is copied up to that tick and continued with new input. The original stays, because tracks are never edited. **To build.**
- Check sync with the recorded future: `avatarPositionAt` gives the position of any track at any tick. **There.**
- Hand back to the present self: swap the revised track in, replay the loop from tick 0 (old snapshots are invalid) to just before the spit-out tick, and continue the live log. **To build.**
- Detect that an action changes something for a past self (bubbles). **To build.**

## Checksums
- State checksum: FNV-style hash of tick, entities and players.
- Loop checksum: entities hashed on every tick of a loop. A loop without new interference must match the previous one, and every past self must walk its recorded path; the viewer counts mismatches.
- `sim_tests` holds a reference checksum. Update it only when routes, rules or hashing change on purpose.

## Viewer
- Colours: NPC blue, creature green, object grey, tube brown, held white, knocked red, returning orange. Live player a pink diamond, past selves purple.
- Left click selects and holds or releases; hold the right button for an explosion; list rows only select. Space pauses.
- Debug panel: pause, restart (clears past selves), rewind, speed, statistics, settings. "Apply" restarts if entities, loop, seed or map changed.
- Limits: 1 to 200,000 entities, map 10 to 10,000 m.
- Command line: `--settings-dir <dir>`, `--frames <n>`, `--screenshot <file.bmp>`, `--select <index>`, `--demo 1`.

## Settings
- Saved as `settings.json` in `%APPDATA%\Chronography\Prototype` and restored on start.
- "Reset to defaults" button.
- Crash recovery: `running.marker` exists while the app runs. If it is still there at start (crash, kill, hang), defaults are loaded and the panel says so. Running two viewers at once also triggers this.

## Measurements
Ryzen 5 1600, RTX 3070, 32 GB, Release build, 60 s loop, 200 m map. A tick has 33 ms available.

| Entities | Quiet tick | Explosion 40 m, worst tick | Whole map, worst tick | Snapshots per loop, whole map | Rewind, worst | World data |
|---|---|---|---|---|---|---|
| 1,000 | 0.015 ms | 0.3 ms | 1.1 ms | 0.12 MB | 2 ms | 0.2 MB |
| 10,000 | 0.16 ms | 1.4 ms | 10 ms | 1.2 MB | 35 ms | 2 MB |
| 100,000 | 2.1 ms | 18 ms | 102 ms | 12 MB | 320 ms | 20 MB |

- The worst tick is the one where stunned entities all plan their way back. At 100,000 this is a visible hitch: a task for stage 3 (spread it over fixed ticks).
- Viewer frame with VSync off and the demo script: about 3 ms at 10,000 entities.
- Not yet measured on an older PC.

## Not checked yet
- Real mouse clicks, right-button charging, WASD and the panel buttons have not been exercised by hand. The core behaviour behind them is tested, and a scripted run shows it in the viewer.
