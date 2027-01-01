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
| `EntityState` (uint8 enum) | `Neutral`, `Held`, `Knocked`, `Returning`, `Displaced`, `SeekingCare`, `Resting`, `CallingAmbulance`, `CallingFriend`, `GoingHome` | 1 |
| `Condition` (uint8 enum) | `Healthy`, `Injured`, `Dead` | 1 |
| `PlaceKind` (uint8 enum) | `Hospital`, `Clinic` | 1 |
| `Place` | kind, position | 16 |
| `Entity` | uint32 id, first waypoint, waypoint count; state, kind, condition (+1 padding) | 16 |
| `Motion` | from and to `Waypoint`, replaces the plan while not neutral | 32 |
| `CommandType` (uint8 enum) | `Move`, `Hold`, `Release`, `Explode` | 1 |
| `Command` | uint32 tick, type, move x and y, three int32 arguments | 20 |
| `Avatar` | position, move x and y, uint16 speed, uint64 path hash | 24 |
| `SimConfig` | entity count, loop seconds, seed, map size | 24 |

- Friends: two uint32 ids per entity (8 bytes), in their own table. A disturbed entity costs 40 bytes per snapshot.
- All waypoints are in one shared array; each entity owns a slice. Per entity there is also a segment cursor (4 bytes), position (12) and `Motion` (32).
- Names are derived from the id and kind and not stored.
- A route starts at tick 0, ends on the last tick where it started, and has strictly increasing ticks. Between waypoints the position is an integer linear tween; standing still is two equal waypoints.

## Entities
- Seeded SplitMix64, one stream per entity, so changing the entity count keeps existing routes.
- 60% NPCs. Eight in ten travel: 1.2 to 2.4 m/s between places anywhere on the map, pause up to 2 s, home by the end of the loop. One in ten potters near home (0.8 to 2.0 m/s, steps up to 25 m, pause up to 5 s), one in ten stays put.
- 20% creatures: 0.5 to 3.0 m/s in hops up to 10 m, pause up to 2 s.
- 15% static objects; 5% rolling tubes that roll 3 to 12 m back and forth at 1 to 3 m/s.

## Interference
- Hold stops an entity. Release sends it in a straight line to the earliest point where it can meet its plan (running 3 m/s, creatures 4 m/s). If it cannot get home in time it stays `Returning` until the loop restarts.
- Explosion: everything in the radius is thrown up to 5 m outwards (0.5 s). NPCs and creatures lie stunned for 2 s and then return; objects stay (`Displaced`). Radius: 2 m plus 10 m per second of holding.
- The last interaction wins: commands on one tick apply oldest version first.

## Injury and death (first, simple example)
- Explosion radius: NPCs and creatures in the inner third die, in the middle third are injured, in the outer third are only knocked down. Objects have no health.
- Injured: after the stun an NPC goes to the hospital, the nearest clinic or home (fixed per NPC by the seed); creatures go home. They limp at half speed and then rest there until the loop restarts.
- Dead: lie where they landed and cannot be held.
- Witnesses: healthy NPCs up to 15 m outside a blast that killed someone stand for 5 s calling an ambulance (every third) or a friend, then return to their plan.
- Friends: NPCs form circles of three by the seed. Friends of the dead who were not hit go home at once and stay.
- Places: one hospital and two clinics, placed by the seed.
- Not yet: ambulances or visits arriving, healing, healthy NPCs leaving the area, replanned days (stage eight).

## How events chain
There is no decision graph in the data yet; these rules are code in `sim/core/src/simulation.cpp` (`apply`, `explode`, `reactToDeaths`, `updateEntity`, `seekCare`, `startReturn`).

```mermaid
flowchart TD
    plan[Following the plan]
    plan -- hold --> held[Held]
    held -- release, healthy --> back[Returning]
    held -- release, injured --> care[Seeking care]
    plan -- in a blast --> knocked[Knocked]
    knocked -- inner third --> dead[Dead, stays where it landed]
    knocked -- outer third, after 2 s stun --> back
    knocked -- middle third, after 2 s stun --> care
    dead -- healthy NPC just outside the blast --> calls[Calling, 5 s] --> back
    dead -- friend of the dead, anywhere --> news[Going home] --> rest[Resting until the loop restarts]
    care --> rest
    back -- caught up with the plan --> plan
```
Objects are only thrown and end up `Displaced`.

## Saved sessions
`viewer/session.{h,cpp}` (the core has no file access). One file, `session.chrono`, beside the settings; Save and Load are in the Debug panel.

| Part | Content | Needed to load |
|---|---|---|
| Header | config, loops completed, tick | yes |
| Inputs | every Echo's and the live player's commands (19 bytes each) | yes |
| Baseline | the planned world: routes, friends, places | checked: a build that generates a different world refuses the file |
| States | the current loop once a second; the first in full, then only what changed | checked: the replay is compared with them |

Loading rebuilds the world from the config and replays the inputs up to the saved tick. Snapshots are not saved; replay rebuilds them. States are recorded only if the loop's would stay under 256 MB.

Measured for one 30-minute loop (a move command every 2 s, one blast a minute; `sim_bench --disk <folder>`), in bytes, with zipped size in brackets:

| | 40 entities, 100 m | 50, 50 m | 1,000, 200 m | 10,000, 200 m |
|---|---|---|---|---|
| Inputs | 18 kB (4) | 18 kB (4) | 18 kB (4) | 18 kB (4) |
| 5 s snapshots | 116 kB (12) | 157 kB (13) | 3.1 MB (0.07) | 29 MB (16) |
| Baseline | 120 kB (58) | 185 kB (89) | 2.2 MB (1.1) | 21 MB (10) |
| States, every second in full | 742 kB (301) | 922 kB (342) | 18 MB (7.6) | 180 MB (112) |
| States, changes only | 262 kB (102) | 307 kB (140) | 5.4 MB (2.2) | 55 MB (37) |
| Session file as saved | 400 kB (165) | 509 kB (233) | 7.7 MB (3.3) | 76 MB (48) |
| Load and replay | 0.04 s | 0.05 s | 1.0 s | 13 s |

- The 40-entity case stands in for the cabin (3 NPCs, 20 animals, objects) using the usual mix of kinds.
- The file keeps the states of the current loop only. Each further loop adds only its inputs.
- Inputs alone are enough to reproduce everything; the states cost most of the space and are for checking and looking back.

## Players and recording
- The player moves at 4 m/s by default (slider, 1 to 15 m/s; Shift doubles it), WASD from the middle of the map, and is not affected by anything. The speed is part of each `Move` command, so Echoes keep theirs.
- Everything a player does is a `Command` with its tick. Each loop with input becomes a `Track`, replayed as an Echo in all later loops. Finished tracks are never edited.
- Snapshots every 5 s hold the disturbed entities and the avatars; undisturbed entities follow from their route and the tick, so the full world state is restored from little data.
- Rewind restores the nearest snapshot and replays. The live log is kept, and plays out again, until you give new input; that drops the live commands from that tick on.

## Time rifts (not built)
What the design in `../MECHANICS.md` needs, and what is there:
- Take over an Echo from a tick: its track is copied up to that tick and continued with new input. The original stays, because tracks are never edited. **To build.**
- Check sync with the recorded future: `avatarPositionAt` gives the position of any track at any tick. **There.**
- Hand back to the present self: swap the revised track in, replay the loop from tick 0 (old snapshots are invalid) to just before the spit-out tick, and continue the live log. **To build.**
- Detect that an action changes something for an Echo (bubbles). **To build.**

## Checksums
- State checksum: FNV-style hash of tick, entities and players.
- Loop checksum: entities hashed on every tick of a loop. A loop without new interference must match the previous one, and every Echo must walk its recorded path; the viewer counts mismatches.
- `sim_tests` holds a reference checksum. Update it only when routes, rules or hashing change on purpose.

## Versions
- One 0.x per build handed over, for the viewer; 0.x.y for a fix to that build. The number is `VERSION` in `sim/CMakeLists.txt` and shows in the window title. The `Version` line in the plan files is the plan's own.
- A Release build writes `builds/v<version>/sim_viewer_v<version>.exe`, so earlier versions stay runnable. `builds/` is local and not in git.
- 0.1 stage 1; 0.2 first stage 2 (title still says stage 1); 0.3 injury, status patterns, legend; 0.4 hover paths, Shift speed, sortable list and tabs; 0.5 Enter applies, zoom; 0.6 time bar, scenarios, path toggles, travelling NPCs; 0.7 sessions on disk, path width, highlight, random blasts.
- The crash marker is per version from 0.7. Running two viewers of the same version at once (or two before 0.7) makes the second think the first crashed: it loads the defaults and overwrites the saved settings.

## Viewer
- Mouse wheel zooms around the pointer (1x to 40x); dragging with the middle button moves the map.
- Enter in a Settings field applies, like the Apply button.
- Time bar under the map: drag to any tick of the current loop, -1 s and +1 s buttons, red marks where a player changed the world. Going back restores a snapshot and replays; going forward simulates up to there. Earlier loops cannot be scrubbed.
- "Echo paths" draws where each Echo walks; "All NPC paths" draws every NPC's planned route (7.4 ms a frame at 10,000 entities against 3.9 ms without; 1.0 ms at 1,000). "Path width" sets their thickness (1 to 8 pixels).
- "Highlight affected" (on by default): once a player has affected anything, everything not affected this loop is faded.
- Stepping or dragging through time pauses.
- "Release build" or "Debug build" and the version show in the window title and at the top of the Debug panel.
- Test scenarios (`viewer/scenarios.h`) restart the world with a loop of 60 s and two ready-made Echoes, then give a fixed list of commands: a blast in the middle, seeking care, a friend's bad news, an Echo's blast, and a chain of seven blasts. Restart returns to your settings. `sim_tests` runs each one.
- Random blasts: one small, one large, or eight half a second apart, at random places. They are recorded as ordinary commands.
- Dot colour says what something is (NPC blue, creature green, object grey, tube brown). Status is a line pattern around it (`symbols.h`); injured has a red plus, dead a red cross. The legend under the entity list shows all of them. Live player a pink diamond, Echoes purple.
- Left click selects and holds or releases; hold the right button for an explosion; list rows only select. Space pauses.
- Hovering an entity, on the map or in the list, shows its planned route and where it is heading. The selected entity keeps showing its own.
- Entity list: sortable by name, X, Y or status (reordered four times a second). Tabs show the NPCs with one status (neutral, returning, injured, dead and so on); a tab only exists while some NPC has that status.
- "Returning" is drawn as a circle with an arrow head.
- Debug panel: pause, restart (clears Echoes), rewind, speed, statistics, settings. "Apply" restarts if entities, loop, seed or map changed.
- Limits: 1 to 200,000 entities, map 10 to 10,000 m.
- Command line: `--settings-dir <dir>`, `--frames <n>`, `--screenshot <file.bmp>`, `--select <index>`, `--demo 1`, `--hover <index>`, `--zoom <factor>`.

## Settings
- Saved as `settings.json` in `%APPDATA%\Chronography\Prototype` and restored on start.
- "Reset to defaults" button.
- Crash recovery: `running.marker` exists while the app runs. If it is still there at start (crash, kill, hang), defaults are loaded and the panel says so. Running two viewers at once also triggers this.

## Measurements
Ryzen 5 1600, RTX 3070, 32 GB, Release build, 60 s loop, 200 m map. A tick has 33 ms available.

| Entities | Quiet tick | Explosion 40 m, worst tick | Whole map, worst tick | Snapshots per loop, whole map | Rewind, worst | World data |
|---|---|---|---|---|---|---|
| 1,000 | 0.016 ms | 0.2 ms | 0.3 ms | 0.44 MB | 2 ms | 0.2 MB |
| 10,000 | 0.16 ms | 1.6 ms | 1.6 ms | 4.4 MB | 19 ms | 2 MB |
| 100,000 | 2.6 ms | 17 ms | 16 ms | 44 MB | 170 ms | 20 MB |

- A whole-map explosion is now cheaper per tick (many die and plan no way back), but snapshots are larger because resting and dead entities all count as disturbed.
- Viewer frame with VSync off and the demo script: about 6 ms at 10,000 entities (status patterns included).
- Not yet measured on an older PC.

## Not checked yet
- Real mouse clicks, hovering, tabs, column sorting, right-button charging, WASD with Shift and the panel buttons have not been exercised by hand. The core behaviour behind them is tested, and a scripted run shows it in the viewer.
