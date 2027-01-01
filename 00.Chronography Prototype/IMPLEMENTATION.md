# Implementation: stage 1
Status: built and tested on 2027-01-01. Build commands are in `stack/LIBRARIES.md`.

## Decisions
- C++ simulation library, separate from a small SDL + Dear ImGui viewer. Language rules in `stack/CPP.md`.
- Movement is in real seconds, at 30 ticks per second. Any in-game clock is cosmetic.
- Integer (fixed-point) positions, fixed tick, our own seeded random generator.
- Routes are timed waypoints, mostly tweens between them, so interference can later replace the rest of a route.
- A debug panel tweaks settings. Settings are saved locally, with a reset-to-defaults button, and reset after a crash.
- Random routes are generated from a saved seed. Z is stored but stays 0.
- Recording (from stage two): an input log is the source of truth; snapshots of the full world state are saved periodically for jumping to a timestamp and quick rewinds. The snapshot interval is set by measuring.
- Rerouting (later): a changed path takes effect on a tick fixed at the moment of interference, even if calculating it is spread out, so loops stay identical.
- The simulation does not use the GPU. Compute shaders are possible later for visuals and untouched background crowds.

## Stage 1 done when
| Criterion | State |
|---|---|
| 1,000 entities run smoothly on an older PC | Open: not tried on an older PC |
| 10,000 entities measured | Done |
| Every loop produces an identical state checksum | Done |

## Deviations from the plan
- Step length shrinks for loops under about 20 s so that entities still move.
- The viewer has command-line options for unattended checks.

## Layout
- `sim/core`: simulation library (`types.h`, `random.h`, `routes.*`, `simulation.*`). No UI, graphics or file access.
- `sim/viewer`: SDL + ImGui application (`main.cpp`), settings and crash marker (`settings.*`), click picking (`pick.h`).
- `sim/tests`: `sim_tests` (determinism, settings, picking) and `sim_bench` (core timings), both without a window.
- `sim/config/defaults.json`: default settings, copied next to the viewer when it is built.

## Time
- Loop length: 60 s by default, 1 to 3600 s. 30 ticks per second (1800 ticks).
- The loop restarts automatically. Closing it early comes later.
- The viewer runs the simulation at real speed and can pause, continue and restart. At most 5 ticks per frame, so an overloaded run slows down instead of freezing.

## Data
| Type | Fields | Bytes |
|---|---|---|
| `Vec3i` | int32 x, y, z in millimetres (z is 0 for now) | 12 |
| `Waypoint` | uint32 tick, `Vec3i` position | 16 |
| `EntityState` (uint8 enum) | `Neutral` | 1 |
| `Entity` | uint32 id, first waypoint, waypoint count; state (+3 padding) | 16 |
| `SimConfig` | entity count, loop seconds, seed, map size | 24 |

- All waypoints are in one shared array; each entity owns a slice. Per entity there is also a segment cursor (4 bytes) and its current position (12 bytes).
- Names are derived from the id and not stored.
- A route starts at tick 0, ends on the last tick where it started, and has strictly increasing ticks. Between waypoints the position is an integer linear tween; standing still is two equal waypoints.

## Route generation
- Seeded SplitMix64, one stream per entity, so changing the entity count keeps existing routes.
- Random home; 15% stay put. Others walk at 0.8 to 2.0 m/s in steps of up to 25 m per axis (shorter for loops under about 20 s), pause up to 5 s now and then, and walk home in time.

## Checksums
- State checksum: FNV-style hash of tick, positions and states.
- Loop checksum: the same values hashed over every tick of a complete loop. The viewer compares each loop with the first. A loop entered with `seek` gets none.
- `sim_tests` holds a reference checksum. Update it only when routes or hashing change on purpose.

## Viewer
- 2D map with entities as dots. Click a dot or a list row to select; details and planned route in the sidebar and on the map. Space pauses.
- Entity list with name and current position in metres.
- Debug panel: entity count, loop length, seed, map size, dot size, VSync. "Apply" restarts the simulation if the first four changed.
- Limits: 1 to 200,000 entities, map 10 to 10,000 m.
- Command line: `--settings-dir <dir>`, `--frames <n>`, `--screenshot <file.bmp>`, `--select <index>`.

## Settings
- Saved as `settings.json` in `%APPDATA%\Chronography\Prototype` and restored on start.
- "Reset to defaults" button.
- Crash recovery: `running.marker` exists while the app runs. If it is still there at start (crash, kill, hang), defaults are loaded and the panel says so. Running two viewers at once also triggers this.

## Measurements
Ryzen 5 1600, RTX 3070, 32 GB, Release build, 60 s loop, 200 m map.

| Entities | Route build | Tick average / max | Data | Viewer frame, VSync off |
|---|---|---|---|---|
| 1,000 | 1 ms | 0.015 / 0.11 ms | 0.13 MB | 0.5 ms |
| 10,000 | 9 ms | 0.15 / 0.33 ms | 1.3 MB | 2.0 ms |
| 100,000 | 89 ms | 1.6 / 3.2 ms | 13 MB | not measured |

A tick has 33 ms available. Not yet measured on an older PC.

## Not checked yet
- Clicking, the panel buttons and the space key have not been exercised by hand (picking and settings logic are tested).
