# Implementation: stages 1 to 4
Status: stages 1 to 3 built and tested on 2027-01-01, stage 4 built (0.10: types and statuses; 0.11: maps and path finding; 0.12: random maps and floors; 0.13: inspection; 0.14: daily schedule; 0.15: selection; 0.16: events of the day; 0.17: heading there; 0.18: events; 0.19: jobs; 0.20: interiors; 0.21: slow tick; 0.22: two selections and symbols; 0.23: Windows scaling; 0.24: first levels; 0.25: zoom sizes, hover names, camera on you; 0.26: layered ground and filled levels; 0.27: paths as far as walked, dots far off; 0.28: up to three days a loop; 0.29: detours, places of the day; 0.30: tutorial and cabin levels; 0.31: days that change; 0.32: the cabin as a large house; 0.33: benchmarks split and drawn; 0.34: narrowing apart in the legend; 0.35: path searches spread over ticks), not yet all tried by hand. Build commands are in `stack/LIBRARIES.md`.

## Decisions
- C++ simulation library, separate from a small SDL + Dear ImGui viewer. Language rules in `stack/CPP.md`.
- Movement is in real seconds, at 30 ticks per second. Any in-game clock is cosmetic.
- Integer (fixed-point) positions, fixed tick, our own seeded random generator.
- Routes are timed waypoints, mostly tweens between them, so interference can replace the rest of a route.
- A debug panel tweaks settings. Settings are saved locally, with a reset-to-defaults button, and reset after a crash.
- Random routes are generated from a saved seed. Z is stored but stays 0.
- Recording (from stage two): an input log is the source of truth; snapshots of the full world state are taken periodically, kept in memory, for jumping to a timestamp and quick rewinds. The snapshot interval is set by measuring.
- Rerouting (later): a changed path takes effect on a tick fixed at the moment of interference, even if calculating it is spread out, so loops stay identical.
- The simulation does not use the GPU. Compute shaders are possible later for visuals and untouched background crowds.

## Prepare for
NPC properties (relationships, home, work, safe spaces and more) will grow into complex graphs, used to replan a day after trauma (stage twelve). Intended shape: keep them in their own tables that refer to entities and places by id, not as fields of `Entity`, so the per-tick data stays small. Not built yet.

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
- `sim/core`: simulation library (`types.h`, `random.h`, `taxonomy.*`, `map.h`, `mapgen.cpp`, `nav.*`, `routes.*`, `player.*`, and `simulation.h` with `simulation.cpp` (the world and its loop), `behaviour.cpp` (reactions) and `records.cpp` (what is only kept for showing)). No UI, graphics or file access.
- `sim/data`: `types.json` and `maps/*.json`, built into the core.
- `sim/viewer`: SDL + ImGui application, built as one file in parts by subject, each including the one before: `style.h`, `options.h`, `filter.h`, `draw_map.h`, `left_column.h`, `inspect_panel.h`, `side_panel.h`, `time_bar.h`, then `main.cpp` (loading and the main loop). Beside them settings and crash marker (`settings.*`), click picking (`pick.h`), and what benchmarks need (`measure.*`, `demo.h`).
- `sim/tests`: `sim_tests` (determinism, interference, rewind, settings, picking) and `sim_bench` (core timings), both without a window.
- `sim_timeline` (`tests/timeline.cpp`, also in ctest): rules the timeline must keep, over scripted and seeded random sequences of rewinds, rifts, resolving and blasts. Rules broken and not yet fixed are listed in it as known (none now); `--strict` fails on them too, `--world <tutorial3|open> --seed <n>` repeats one.
- `sim/config/defaults.json`: default settings, copied next to the viewer when it is built.

## Time
- Loop length: 60 s by default, 1 to 3600 s. 30 ticks per second (1800 ticks).
- The loop restarts automatically. Closing it early comes later.
- The viewer can pause, restart, seek and run at 0.5x (slow motion, moving things drawn between ticks) and 1x to 32x. A click on the time bar keeps it playing; a movement key starts it. An overloaded run slows down instead of freezing.

## Data
| Type | Fields | Bytes |
|---|---|---|
| `Vec3i` | int32 x, y, z in millimetres (z is 0 for now) | 12 |
| `Waypoint` | uint32 tick, `Vec3i` position | 16 |
| `EntityKind` (uint8 enum) | `Npc`, `Creature`, `StaticObject`, `MovingObject`: how it is simulated | 1 |
| `Activity` (uint8 enum) | `AtHome`, `Working`, `Studying`, `Shopping`, `FreeTime`, one per waypoint | 1 |
| `Mood` (bits) | `Shaken`, `Distressed`, `Grieving`, one byte per entity | 1 |
| `EntityState` (uint8 enum) | `Neutral`, `Held`, `Knocked`, `Returning`, `Displaced`, `SeekingCare`, `Resting`, `CallingAmbulance`, `CallingFriend`, `GoingHome` | 1 |
| `Condition` (uint8 enum) | `Healthy`, `Injured`, `Dead` | 1 |
| `TypeInfo` | one type of the taxonomy, see Types | |
| `Place` | type, position | 16 |
| `Entity` | uint32 id, first waypoint, waypoint count; state, kind, condition, type | 16 |
| `Motion` | from and to `Waypoint`, replaces the plan while not neutral | 32 |
| `CommandType` (uint8 enum) | `Move`, `Hold`, `Release`, `Explode` | 1 |
| `Command` | uint32 tick, type, move x and y, three int32 arguments | 20 |
| `Avatar` | position, move x and y, uint16 speed, uint64 path hash | 24 |
| `SimConfig` | entity count, loop seconds, seed, map size | 24 |

- Friends: two uint32 ids per entity (8 bytes), in their own table. A disturbed entity costs about 40 bytes per snapshot.
- All waypoints are in one shared array; each entity owns a slice. Per entity there is also a segment cursor (4 bytes), position (12) and `Motion` (32).
- Names and breeds are derived from the id and type and not stored.
- A route starts at tick 0, ends on the last tick where it started, and has strictly increasing ticks. Between waypoints the position is an integer linear tween; standing still is two equal waypoints.

## Types
Everything in the world has a type, in a tree in `sim/data/types.json`: Entity, then NPCs, creatures, objects, buildings, and terrain and infrastructure, each split further (an NPC by occupation, a creature by group and species).

- A type takes every value from its parent unless it gives its own: kind, colour, what it can do (`living`, `phones`, `grieves`, `medical`), speeds, movement, the role of a building, the day of an occupation, breeds. A new species or building is one line in the file.
- This is the inheritance of a game engine's class tree, done in data and not in C++ classes. The tree is flattened once when loaded; an entity stores only its type number, so entities stay 16 bytes of flat data, which keeps snapshots, saves and determinism simple. C++ classes with virtual functions would put a pointer in every entity and spread the rules over many files, with no gain while types differ only in values.
- The file is built into the core. The viewer uses the `types.json` beside the program if it is there and valid, so it can be edited without rebuilding; a broken file is reported in the Debug panel and the built-in one is used.
- A save records which types and maps it was made with and is refused under others, as the world would differ.
- At most 255 types. Rules are still code; the file only sets their values.

## Entities
- Seeded SplitMix64, one stream per entity, so changing the entity count keeps existing routes.
- The type is drawn by `weight` down the tree: 60% NPCs, 20% creatures, 20% objects (static props, items, and moving objects).
- In the stress routine NPCs live their loop in 60 s chapters, each from home and back, with one activity per chapter drawn from their occupation's day: at home (half of the time pottering about), working or studying (always the same building), shopping (any shop), free time (a park or cafe, or roaming). A place too far to reach and return from in a chapter is only headed towards. The daily schedule (see the viewer section) is the normal one.
- Creatures hop up to 10 m with pauses. Moving objects: a rolling tube goes 3 to 12 m to and fro in any direction, a car drives a rectangle of 10 to 40 m sides, an elevator goes up 2 to 6 floors of 3 m and back.
- Open ground has no homes as buildings: an entity's home is where its route starts.

## Maps and path finding
- "Random layout" (map 1000) is thrown together from the seed at whatever size is set (`mapgen.cpp`): roads, houses, shops, fences, water, hills, trees, with no sense to it. For testing, not for play.
- Floors (map "Floors", 80 m): a building with `floors` can be walked into, through doorways in its north and south walls; `stairs` and `liftshaft` lines (`level` is the floor they start on) join one floor to the next. The grid has a layer per floor (at most 6, 3 m apart), and a flight counts as about 30 m of walking. An explosion stays on the floor it was set off on (`Command::moveX` holds it). The viewer shows one floor at a time (slider, Page Up and Page Down) and the others faintly. Lifts are instant stairs for now: no car to wait for.
- Objects whose type is `fixed` (benches, vending machines) are not moved by a blast.
- A predefined map (`sim/data/maps/*.json`, metres) is a list of things: boxes, circles and lines of a type, with `residents` for homes. Maps are built in; changing one needs a rebuild. "Open ground" (map 0) has random places and nothing in the way.
- Maps: Town square (120 m, made for 300; a skyscraper of 300 shares against 4 per house), Obstacle course (200 m, 1,000; houses, hills, fences, trees), Bottlenecks (100 m, 200; a river with two crossings, a walled school with one gate, a zigzag before the offices).
- Types that are `solid` block walking, `paved` ones are preferred (price 10 against 14 per cell) and cars keep to them (60 off road). Players are ethereal and pass through.
- Grid: cells of 0.5 m, larger above 150 m (edge / 300). Solid things grow by 0.3 m, and a thin wall always closes the cells it runs between.
- Long walks go to anchors (every building door and park, plus 16 spots): each anchor gets a flow field, one byte a cell, made when first needed, so any number of walkers to it cost one search. Other walks: straight if clear and under 12 m, else A*. Both are straightened where the view is clear. A walled-off destination is walked to straight.
- Corners are rounded with a curve of five points, on open ground too; potterers pick the hop that turns least.
- A disturbed entity on a map follows a way of several points (kept in snapshots and saves). Getting up after a blast is spread over a second so that not everyone searches on the same tick.

## Levels

A level is a map file in `sim/data/levels/` that also writes out who is there and what happens: `people`, `creatures`, `objects` and `events`. The viewer reads the folder at every start, in file name order, and lists the levels under Map after the built-in maps (`builds/v<version>/levels/` is the copy for a computer without the source folder).

- A person has a `name`, `type`, `home`, and may have `work` or `school`, a `position`, up to two `friends`, and a `day`: where they set off to and when. Without a `day` one is drawn from the occupation. Buildings are named by their `id`.
- Creatures and objects start `at` a spot.
- Events: `crash` (who: a car), `gas` and `poisoning` (where), `collapse` and `badNews` (who). The Events switch turns them off.
- Times are shares of the loop (0 to 1), so a level works at any loop length, but a trip takes at most a fixed share of the loop, and a short loop makes people hurry.
- What is not written (walking speeds, how animals wander) follows from the file's `seed`. The viewer's seed and entity count do not apply.
- A level can have floors above and below the ground: a thing, creature or object with `level` is on that floor (-1 a cellar, at most 2 down). Upstairs and in a cellar there is floor only where rooms are written; `stairs` join one floor to the next, and people walk to rooms on any floor. The floor slider shows one floor at a time. The cabin has a cellar, a ground floor and an upstairs.
- A level with a mistake is left out, with the reason in the Session note.
- A session saved in a level is refused once the level has changed, because the world it makes differs.
- The tests check that every level loads, that every event has someone in it, and that an untouched loop is the same tick for tick after seeking back and over further loops.

## Interference
- Hold stops an entity. Release sends it in a straight line to the earliest point where it can meet its plan (at the type's `catchUp` speed). If it cannot get home in time it stays `Returning` until the loop restarts.
- Explosion: everything in the radius is thrown up to 5 m outwards (0.5 s). NPCs and creatures lie stunned for 2 s and then return; objects stay (`Displaced`). Radius: 2 m plus 30 m per second of holding.
- The last interaction wins: commands on one tick apply oldest version first.

## Injury and death (first, simple example)
- Feelings last until the loop restarts: survivors in the blast are shaken; the living just outside a blast that killed are distressed (NPCs and creatures); friends of the dead grieve. Creatures have no phone and no friends, so they only feel it.
- Explosion radius: NPCs and creatures in the inner third die, in the middle third are injured, in the outer third are only knocked down. Objects have no health.
- Injured: after the stun an NPC goes to the hospital, the nearest clinic or home (fixed per NPC by the seed); creatures go home. They limp at half speed and then rest there until the loop restarts.
- Dead: lie where they landed and cannot be held.
- Witnesses: healthy NPCs up to 15 m outside a blast that killed someone stand for 5 s calling an ambulance (every third) or a friend, then return to their plan.
- Friends: NPCs form circles of three by the seed. Friends of the dead who were not hit go home at once and stay.
- Places: the buildings and parks that have a `count` in `types.json`, placed by the seed.
- Not yet: ambulances or visits arriving, healing, healthy NPCs leaving the area, replanned days (stage twelve).

## How events chain
The reactions are written once for anything that can take part; what a type can do (`living`, `phones`, `grieves`, `medical`, speeds) decides who does what. The shared steps are: free to react (`canAct`), halt in a state for a while (`halt`), knock down (`knock`), recover (`recover`), go home (`goHome`), and each one's own delay (`ownDelay`), so that a crowd does not finish on one tick.

There is no decision graph in the data yet; these rules are code in `sim/core/src/behaviour.cpp` (`apply`, `explode`, `reactToDeaths`, `updateEntity`, `seekCare`, `startReturn`).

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

Since 0.59 (format 18) a session holds the whole timeline: every track with its results and the ways walked (with floors), rifts resolved in this loop (so that rewinding past their cause still puts the Echo back), the snapshots and the step of a level's messages. Levels save and load, also with nobody in them; the tests save each finished and part-rewound tutorial and hold every tick of the loaded copy to the original.
`viewer/session.{h,cpp}` (the core has no file access). One file, `session.chrono`, beside the settings; Save and Load are in the Debug panel.

| Part | Content | Use |
|---|---|---|
| Header | format, rules version, app version, config, loops completed, tick | needed to load |
| Inputs | every Echo's and the live player's commands, each on its exact tick (19 bytes each) | needed to load |
| Baseline | the planned world: routes, friends, places | checked: a build that generates a different world refuses the file |
| Snapshots | the current loop's, every 5 s | to skip to any point at once |
| Affected | per entity, when a player first affected it | for the highlight |
| Check value | checksum of the state at the saved tick | checked: the replay must give the same |

- There is no regular rhythm of inputs. One is stored when it changes, on its tick; holding a key or standing still adds nothing. Any moment follows from the baseline and the inputs.
- Snapshots are a shortcut, not the truth. They stay after seeking back, and are dropped from the point where new input changes the future. A new loop with a new Echo starts without any.
- A save replays the same only under the same rules, so it carries `sim::kRulesVersion` and is refused under another. Raise it whenever the same inputs can give a different result (the reference checksum shows when). Old saves are not converted.
- Saving runs on its own thread. The main thread only copies the inputs and shares the snapshots (under 0.1 ms).

Measured for one 30-minute loop (a move command every 2 s, one blast a minute; `sim_bench --disk <folder>`), in bytes, with zipped size in brackets:

| | 40 entities, 100 m | 50, 50 m | 1,000, 200 m | 10,000, 200 m |
|---|---|---|---|---|
| Inputs | 18 kB (4) | 18 kB (4) | 18 kB (4) | 18 kB (4) |
| Baseline | 133 kB (62) | 197 kB (91) | 3.0 MB (1.4) | 28 MB (13) |
| Snapshots | 151 kB (12) | 172 kB (13) | 2.6 MB (0.07) | 28 MB (15) |
| Session file as saved | 302 kB (79) | 387 kB (109) | 5.6 MB (1.5) | 57 MB (29) |
| Saving, main thread | 0.02 ms | 0.02 ms | 0.02 ms | 0.07 ms |
| Saving, other thread | 5 ms | 7 ms | 0.1 s | 1.0 s |
| Loading | 0.01 s | 0.01 s | 0.16 s | 1.6 s |
| Skipping within the loop, worst | 0.1 ms | 0.2 ms | 6 ms | 43 ms |

- The 40-entity case stands in for the cabin (3 NPCs, 20 animals, objects) using the usual mix of kinds.
- Taking a snapshot costs under 1 ms even with 10,000 entities all disturbed (worst tick with one 0.7 ms; other ticks reach 2 ms).
- Each further loop adds only its inputs. The baseline could be left out of saves once it ships with the game.

## Changing the world while it runs
- Entity count and loop length change without a restart (`viewer/reshape.h`): a new world is built, the Echoes and this loop's inputs are replayed into it up to the same tick. Seed and map size restart.
- The result is what would have happened in that world all along. So it is deterministic and rewind works, but the present can change: a longer blast list of hurt people with more entities, fewer friends to call with fewer, and so on.
- More entities leave existing routes and friend circles (three consecutive NPC ids) as they are. In the stress routine a longer loop adds 60 s chapters and leaves the earlier ones, and a shorter loop regenerates the last chapter; in the daily routine another loop length rescales every day. Inputs after the end of a shorter loop are dropped from the coming Echoes.
- An Echo recorded in a shorter loop stands still once its recording ends. Rolling tubes move differently in a loop of another length.
- The loop checksum starts over after a change. With very large worlds late in a long loop the replay takes seconds.

## Players and recording
- The player moves at 4 m/s by default (slider, 1 to 15 m/s; Shift doubles it), WASD from the middle of the map, and is not affected by anything. The speed is part of each `Move` command, so Echoes keep theirs.
- Everything a player does is a `Command` with its tick. Each loop with input becomes a `Track`, replayed as an Echo in all later loops. Finished tracks are never edited.
- Snapshots every 5 s (kept until new input changes what follows them) hold the disturbed entities and the avatars; undisturbed entities follow from their route and the tick, so the full world state is restored from little data.
- Seeking restores the nearest snapshot and replays. The live log is kept, and plays out again, until you give new input; that drops the live commands from that tick on.

## Time rifts
The rules are in `../MECHANICS.md`. Built: spotting a rift, taking back what caused it, and resolving it (`core/src/rifts.cpp`, `viewer/rift_notice.h`).

- Every action of yours on the world (hold, release, blast) notes what it came to when first played: whether it did anything, where the one concerned was and how they were, or who a blast caught and how badly. In later loops the Echo's action is held to that.
- It is a rift when the Echo can no longer do it, or it comes out differently. A spot within 2 m counts as the same ("Same spot", a rule of play that can be set while running).
- After each thing you do, a copy of the world plays ahead to the last action of any Echo (`Simulation::foresee`). A hold or release, which you can still undo, warns how long there is; anything else opens the rift at once. An open rift stops the clock.
- "Take it back" drops what you did from that moment on and returns to just before it (`Simulation::takeBack`). Going back to before a rift opened turns it into a warning again. The "Time rifts" box turns all this off; test scenarios do not use it.
- A check costs about 45 ms for each minute of loop still ahead, at 1,000 entities (`sim_bench --suite`, "rift check"): under the 1 s aimed for up to about 20 minutes. Starting from what was recorded, not playing all of it again, is the likely way to shorten it.
- Not covered: something an Echo relied on without touching it, and an Echo's action merely losing its purpose.

Resolving (`Simulation::startResolving`, `tryReturn`, `giveUp`):
- "Resolve it" makes you the Echo from 3 s before the trouble: what you do goes into its track, and your present self waits where it did the thing. Your doing still happens, as recorded.
- Every action the Echo had after that point has to be done again with the same result, the one the rift is about before you can leave, the others by the time they were first done.
- Then meet its old way again (within the "Same spot" distance). You are put exactly back on it, the redone start is joined to the old rest of the track, and the loop is replayed with it to the moment you were spat out.
- The old track is kept until then: giving up, or reaching the end of the loop, restores it and takes back what you did.
- A redone action is still held to what the first one came to, so results do not drift by 2 m each time.
- A further rift opens in the same way once the first is resolved, the earliest first.
- Only the broken part is replaced: from where you rejoin its way, the Echo does what it did, when it did.
- Rewinding to before what caused a resolved rift and doing otherwise, or taking it back, also undoes the resolving: the Echo is again as it was (within the same loop; not kept in a save).
- A loop is not left with a rift open or coming: ending it is refused (take it back or resolve it first), and an open rift holds the clock, so none carries into the next loop. Running out of time while resolving gives up.
- A rift from only where you walk or stand (a plate opens a door for an Echo) stops the clock when the Echo goes another way, and can only be taken back: to just before the step (`Simulation::causeOf`, by playing copies that stand still). Ending a loop that would bring one about plays on to it instead. One that nothing of yours in this loop brought about is not looked for.
- What can be resolved is limited by what can be done: someone a blast killed cannot be held again, so that rift can only be given up.
- While you are the Echo, your present self is drawn in a bubble of its own.

Rocks (`core/src/obstacles.cpp`):
- R drops one at the pointer (2 m radius), or picks up the one there. Both are recorded like any doing, and dropping can be undone by picking up, so it warns before it opens a rift. A loop starts without rocks until they are dropped again.
- You and your Echoes are stopped by a rock; whoever it lands on can step out.
- Nobody else walks into one either. Someone whose way leads into a rock within 3 s looks for another, and is back on their day where the plan is clear again. With no way at all (a doorway or the place they are going is under it) they stand where they are and look again every 3 s. The day's list shows "finds the way blocked".
- Way-finding treats the cells under rocks (and 0.6 m round them) as solid. Which cells still reach each other is worked out once when the rocks change, so that a shut way is known without searching the whole map. Re-routing counts against the searches allowed a tick, and looks at most 90 s ahead for where to rejoin.
- Each track notes where it got to every 5 ticks. An Echo more than 2 m from that is a rift ("cannot walk the way it did"). Resolving it is walking round and meeting the old way again further on, or picking the rock up as the Echo.
- With rocks about, a rift check has to play to the end of the loop, not only to the last action.

## Possession
First version (`core/src/possession.cpp`), following stage seven of `PLAN 0.md`.

- Click someone within reach of you (3 m; "Body reach", a rule of play), or press E for the nearest, to possess them; E again leaves. Possessing and leaving are recorded like any doing, so Echoes do them again, they can open a rift, and they are resolved the same way.
- Which types can be taken over is `possessable` in `types.json`: people, and dogs, deer and bears. Small creatures come later.
- A body walks at its own type's pace, Shift for its quickest, and not into water or through the walls of buildings you walk into. Houses that are solid to the way-finding can be walked in and out of anywhere.
- Left, it stands confused for 3 s, then goes back to its day, running to catch up.
- A blast that knocks it down throws you out. The camera comes close and follows you on possessing.
- Not yet: your ethereal self still passes through walls; no stairs while in a body; objects and haunting; areas where you are not allowed to be, and people noticing; energy cost and unlocking.

## The present self, and what can be set
- "Your trail" (Visuals, on by default) draws where your present self has been this loop, in your own colour and as wide as the focused path. Doing an Echo again, it is that Echo's.
- "Body reach" and "Same spot" are part of the world's settings (`SimConfig`), so a saved session keeps them (session format 15). They change nothing in the planned world and apply to a running one.
- The entity list has tabs for all, NPCs, creatures and the selection.

## Checksums
- State checksum: FNV-style hash of tick, entities and players.
- Loop checksum: entities hashed on every tick of a loop. A loop without new interference must match the previous one, and every Echo must walk its recorded path; the viewer counts mismatches.
- `sim_tests` holds a reference checksum. Update it only when routes, rules or hashing change on purpose.

## Versions
- One 0.x per build handed over, for the viewer; 0.x.y for a fix to that build. The number is `VERSION` in `sim/CMakeLists.txt` and shows in the window title. The `Version` line in the plan files is the plan's own.
- A Release build writes `builds/v<version>/sim_viewer_v<version>.exe`, so earlier versions stay runnable. `builds/` is local and not in git.
- 0.1 stage 1; 0.2 first stage 2 (title still says stage 1); 0.3 injury, status patterns, legend; 0.4 hover paths, Shift speed, sortable list and tabs; 0.5 Enter applies, zoom; 0.6 time bar, scenarios, path toggles, travelling NPCs; 0.7 sessions on disk, path width, highlight, random blasts; 0.8 player controls on the time bar, live entity count and loop length, blast circles, smaller saves; 0.8.1 snapshots kept and saved, saving in the background; 0.9 stage three: stress benchmark, faster path drawing, separate Echo path width; 0.10 stage four, first part: types in a file, statuses in groups, activities, legend filter; 0.11 predefined maps, path finding, smoother routes; 0.12 random layout, floors with stairs, fixed objects; 0.13 inspection (select anything, profiles, days), regrouped panel, path toggles, ready values; 0.14 daily schedule, indoors, one-column panel; 0.15 selection tags, several picks, focus, All and Selection tabs; 0.16 events of the day; 0.17 who is heading to a building, new selection rules; 0.18 finding events, highlight all that has happened; 0.19 positions, pay and company names; 0.20 building interiors; 0.21 witnesses hang up a little apart, so their ways are not all found on one tick (Town square worst tick 42 to 3 ms), overlapping buildings moved, rules version 8; 0.22 followed entity and inspected object apart, new left column, symbols, related buildings; 0.23 the interface and what is drawn on the map follow the monitor's scale; 0.24 three levels written out in files; 0.25 dots and symbols grow with zoom, building symbols always, hovering paths and names beside the mouse, right-button panning as a setting, camera on your player; 0.26 layered ground, bridges, footpaths, the three levels filled, level stress tests; 0.27 paths as far as walked, dots when zoomed all the way out, dotted lines to buildings, a start per level; 0.28 one to three in-game days a loop, a slider for how fast symbols grow with zoom, hovering a group on its way marks all of it; 0.29 detours dashed, dotted lines to every place in the day, paths from the start of the loop, a lighter blast glow that does not add up; 0.30 three tutorial levels and the cabin, a level's own day length and clock, evening starts; 0.31 rest ends on a later day, and the shown plan says what is added, changed and cancelled (rules version 9); 0.32 the cabin as a larger house of many rooms, walls of logs (still one floor); 0.33 pathfinding, blasts and the morning after benchmarked on their own, with a report page over all runs; 0.34 statuses and activity under the kinds in their own part, counted within what is picked, and rows with 0 hidden (a setting); 0.35 at most 12 ways searched a tick on a map, the rest wait (rules version 10; see Optimization in `../ARCHITECTURE.md`), and bookmarks on the benchmark graphs; 0.36 reactions shared and written once, path searches a tick a world setting (12; session format 9), the highlighted show their whole path, and the report page led by its graphs; 0.37 benchmarks of a big blast at normal speed and of headless against a window (time, CPU, memory), map-only labelled benchmark windows, and an X to close the followed and inspected panels; 0.38 faded paths drawn as one picture so that a selection stays clear, detours kept in it (no more hitches after a big blast), and legend rows that open when picked; 0.39 the viewer split into parts by subject, drawing the same pixels.
- The crash marker is per version from 0.7. Running two viewers of the same version at once (or two before 0.7) makes the second think the first crashed: it loads the defaults and overwrites the saved settings.

## Viewer

- Screen scaling: everything sized in pixels follows the Windows scale of the monitor the window is on, asked every frame, so a move to another monitor or a change in Windows shows at once. Two factors: `gUi` (monitor scale x the "UI size" setting) for panels, text and the time bar, never so large that the side columns leave no room for the map; `gMap` (monitor scale only) for dots, symbols, path widths, outlines, marks and map labels. The map itself is drawn in the monitor's own pixels and the zoom is the same. Text is drawn anew at its size (ImGui's scalable font away from 100%), not stretched. `--display-scale` stands in for the monitor in screenshots.
- Mouse wheel zooms around the pointer (1x to 40x); dragging with the middle button moves the map. "Move with the right button" under Controls swaps that with the explosion button.
- C, or the button over the map, keeps the camera on your player, zooming in when switched on. Dragging the map lets go.
- Dots and symbols are the size set while far off; from where a default dot would be 0.8 m across they grow with the map (`growthOf`). Building symbols are drawn at every zoom, as large as fits the building (at least 14 px, at most 256), the large ones seen through.
- The ground of a map is in layers (`layer` in types.json): 0 landscape, 1 water, 2 surfaces (yards, footpaths, curbs, roads), 3 what stands on them. In a level a landscape box comes first and covers the whole map, so no spot is unclassified.
- `footway` types are preferred by walkers and avoided by cars; `over` types (bridges) carry walkers across what is solid under them. Curbs and greenery surfaces do not change walking. Your own player is not stopped by anything.
- Stress: `sim_bench --stress-levels sim/data/levels 1000 2000` runs each level as written, then its ground with crowds, and checks that skipping and playing give the same world. Part of `sim/stress.ps1`.
- Paths are drawn as far as they have been walked; "Whole paths" under Visuals draws them to their end. "Whole path of what is highlighted" (on) does so, fainter ahead, for the followed one, the one pointed at and a legend pick of up to 100. The ways of those coming to a selected building are always drawn ahead. Of someone off their plan, the detour itself is not recorded: the path stops where they left it (the whole path shows the line to where they are heading).
- Zoomed all the way out everyone and every object is a dot; only buildings (and parks) have symbols.
- The lines to someone's buildings are dotted, and their labels grow with the panels' text and the zoom.
- A level can say where players begin (`start`); otherwise the middle of the map.
- A loop is `days` (1 to 3) in-game days, each `loopSeconds` long; changing either restarts the world. Each day starts and ends at home and is drawn anew; the first is the same as a one-day loop. Levels write `day`, `day2`, `day3` per person and `"day": 2` on events; a day not written is like the first.
- A level may give `daySeconds`, `clock` ("17:00") and `hours`: picking it sets the day length, and the time bar shows clock time. From 15:00 on the day begins and ends in the living room instead of the bedroom. The three tutorial levels can be played (below); vents and the other chamber pieces not named there only stand and look the part.
- With 2 or 3 days, rest ends: the hurt and ill are off the next day too and return the one after, healed; those with bad news return the next morning; the dead do not. With one day nothing changes.
- The followed one's plan lists what set in (`changesOf`, for showing only, not state) and marks the items it cancels or changes, with the reason.
- Picking another map starts it playing. "Set as default" (Session) keeps the settings in `my-defaults.json` beside `settings.json`, and the Reset buttons return to them; "Restore original defaults" renames that file to `my-defaults.previous.json`.
- Detours: while someone is off their plan their way is recorded (`trailOf`, for showing only, not state) and drawn dashed; the planned line has a gap for that time. Detours skipped over by loading a saved session are not in it.
- The followed one: dotted lines to home, work or school (green) and to every other place in today's plan (orange: was here, going now, goes later).
- "Symbol shrink" under Visuals: dots and symbols grow slower than the map when zooming in.
- Under the mouse, from the top: your players, entities, drawn paths (highlighting whose it is), buildings and things. The name is written beside the mouse.
- The right panel is one column of sections: "Performance and determinism", "Visuals" (apply at once), "World and map" (map, seed, people: daily schedule or stress test, and entity count, loop length and size with ready values), "Interaction templates" (player speed, scenarios, random blasts), "Session", "Controls", and under them "Inspect". Which are open is saved in the settings. Looking at something new opens Inspect and scrolls to it.
- Daily schedule (`core/src/routes.cpp`, `Day`): one day per loop, every time a share of it. Home until 6-16% of the loop; work or school until 56-65%, for half of them with a break at a cafe; perhaps an errand or outing; home. Those without work or school go out up to twice. Walking is hurried when the loop is too short to stroll (at most 18 m/s). People go into buildings by the door and move about inside. The stress routine is the earlier one: a chapter a minute, off and back again; the stress benchmark uses it.
- A longer loop no longer extends a shorter one in the daily routine (everything is scaled); people keep their homes.
- Events of the day (`core/src/incidents.cpp`, `SimConfig::events`, on in the viewer, off in tests and benchmarks; daily routine only): a car crash, a gas explosion in a busy shop or cafe, a bad lunch at a cafe that makes people sick, someone collapsing (two people nearby call an ambulance), someone getting bad news and going home. Times are shares of the loop; who and where come from the seed and the planned day, so every loop has the same. They act on where everyone really is: holding the car or the person before the time prevents it. Orange marks on the time bar, an "Events of the day" list (hover marks place and people, click goes to just before), and orange rows in the day of those involved. Scenarios run without them. They fade nothing by themselves.
- A selected building lists who is coming (`viewer/inspect.h`): "next" (it is the next place they get to) and "later this loop" (they go somewhere else first). Each has a checkbox that paints those people and the leg that brings them (cyan next, pink later; next is on by default). The injured walking to care and those going home count by where they are walking; the held, knocked and resting do not.
- Jobs (`core/src/jobs.cpp`): everyone whose occupation works has a position (CEO, manager, specialist, staff, assistant) and the pay that goes with it (high, high, middle, low, low). Each workplace is a company with one CEO, about one manager in seven, one assistant in eight and three specialists in ten. Names are made up from the seed, civic buildings keep their own, and a `"name"` on a building in a map file wins. Those working from home are specialists on their own. Derived from the world and the seed, so not part of the state or of saves.
- Interiors (`core/src/interiors.cpp`): every solid building that is a home, workplace, hospital or clinic and is big enough has a corridor running in from its door with rooms either side (4 to 8). Routes go out of a room by its door, along the corridor and in by the other; the corridor layout is a tree, so the way is worked out directly and not by grid search. Homes: everyone starts and ends the day in a bedroom (the better paid further from the door), has breakfast in the kitchen and spends the evening in the living room. Offices: CEO and managers in the managers' office, assistants at reception, the rest in the open office. Hospitals: injured and sick (collapsed) go to intensive care, other injured to emergency, sick to a ward, others to reception. Shops, cafes, schools and the Floors map have no rooms yet. Floor numbers in towers are shown by pay but not walked. Rules version 7.
- Two selections: what moves is followed (`selected`, profile fixed at the bottom of the left column, the last few kept to go back to); buildings, terrain and things that stay put are inspected (right panel). Bare ground closes only the inspected; Esc closes that first, then stops following. "Camera: follow" keeps the view on the followed one until the map is dragged. Settings (Visuals): mark their home, workplace and school (on), labelled lines to them (off).
- Symbols: from 11 pixels a metre the map draws a symbol per type instead of a dot, sized by the dot sliders, in the type's colour. `data/icons.json` (copied beside the program, editable) names a Unicode symbol per type id, inherited; they are drawn with Windows' own Segoe UI Symbol and Emoji fonts, so nothing is bundled or downloaded, and dots remain where those fonts are missing. Icons are in their own file so that changing one does not change the types hash that saves are checked against.
- Finding events: hovering a timeline mark (past or future) shows it on the map; clicking the bar only moves through time. A row of "Events of the day" picks the event and tells what, when, where and who (`Simulation::affectedBy`: whom it really changed, noted as it is played, empty if prevented), with a button to go to just before. The panel never scrolls by itself; lists over ten rows scroll in their own box. Above the panel sections, "Highlight changes" has "Mine" (fades what the player has not affected) and "All so far", which rings every past event and everyone changed so far this loop.
- Building a world runs on its own thread while the window shows a loading screen and keeps answering (`buildWorld`). It took up to 6 s for a daily schedule (2,000 on a random layout) and up to 39 s in the stress benchmark's 30-minute loops, long enough for Windows to mark the window as not responding.
- The entity list has a Z column (metres up; only maps with floors have any), and the seed has a "Random" button.
- Visuals, World and map, and Interaction templates each have their own "Reset to defaults"; "Reset all settings" is under Session. Crash recovery still loads all defaults.
- Hovering the head of a list (lives, works or studies here, here now, friends, a group) marks everyone in it.
- Player controls under the map: restart the world, back to the start of the loop, -1 s, play or pause, +1 s, playback speed. Below them the time bar: drag to any tick of the current loop, red marks where a player changed the world. A jump restores the nearest snapshot and replays at most 5 s; past what has been played, it simulates. Earlier loops cannot be scrubbed.
- Planned paths can be drawn for NPCs, creatures and moving objects (from the start of the loop), each in its colour, and for Echoes. "Path width" and "Echo path width" set their thickness (1 to 8 pixels).
- "Highlight changes: Mine" (on by default): once a player has affected anything, everything else is faded.
- Stepping or dragging through time pauses.
- "Release build" or "Debug build" and the version show in the window title and at the top of the right panel.
- Test scenarios (`viewer/scenarios.h`) restart the world with a loop of 60 s and two ready-made Echoes, then give a fixed list of commands: a blast in the middle, seeking care, a friend's bad news, an Echo's blast, and a chain of seven blasts. Restart returns to your settings. `sim_tests` runs each one.
- Blasts of the current loop are drawn as filled circles that flash and then stay faint until the loop ends.
- Random blasts: one small, one large, or eight half a second apart, at random places. They are recorded as ordinary commands.
- Dot colour comes from the type (NPCs blue, creatures green, objects grey, cars red and so on). Behaviour is a line pattern around it (`symbols.h`); injured has a red plus, dead a red cross; feelings are small squares above right (shaken yellow, distressed orange, grieving purple). Live player a pink diamond, Echoes purple.
- The legend under the entity list is a tree: You (with each Echo, numbered), the types from `types.json` with their counts, then physical status, emotional status, current behaviour and activity. Clicking a row selects it. Rules: one type (breed, or version of you) at a time, one physical state, one behaviour, one activity; feelings add up. A row that cannot go with a tag takes its place ("swap", shown on hover); rows that add show "+". Statuses the living type picked can never have are left out (activity for creatures); with a building or object picked they stay and replace it. The picks show as tags, each removable; "Reset selection" above them drops tags and focus.
- Left click selects an entity, building or piece of terrain; clicking the same spot again selects what lies under it. The selected entity is the focused one: drawn on top at its own size and path width, with the other picked ones a step fainter and everything else faded. Holding is a button in the profile. Hold the right button for an explosion. Space pauses.
- Profile (`viewer/inspect.h`): the groups it belongs to and its statuses, both buttons that pick them in the legend; where it lives, works and studies; friends; and its day as a list of destinations with times. Hovering a row marks the target on the map, clicking selects it. Waypoints and ticks are folded away. A building lists who lives, works or studies there and who is there now.
- A workplace or school too far to reach and get back from within the loop is only headed towards; the day says "turns back". With the daily routine this is rare and only in short loops.
- Hovering an entity, on the map or in the list, shows its planned route and where it is heading. The selected entity keeps showing its own.
- Entity list: sortable by name, X, Y or status (reordered four times a second). Two tabs, "All" and "Selection" (what is picked in the legend; a new pick switches to it). Clicking a row focuses that entity, clicking it again lets go.
- "Returning" is drawn as a circle with an arrow head.
- Limits: 1 to 200,000 entities, map 10 to 10,000 m.
- Command line: `--settings-dir <dir>`, `--frames <n>`, `--screenshot <file.bmp>`, `--select <index>`, `--site <index>`, `--group <type id>`, `--debug-tab 1`, `--hover <index>`, `--hover-stop <row>`, `--floor <n>`, `--demo 1`, `--zoom <factor>`, `--fixed-step 1` (one frame is one tick, for timings).

## Settings
- Saved as `settings.json` in `%APPDATA%\Chronography\Prototype` as soon as changed (0.56.1), and restored on start.
- "Reset to defaults" button.
- Crash recovery: `running.marker` exists while the app runs. If it is still there at start (crash, kill, hang), defaults are loaded and the panel says so; only the path checkboxes are kept (0.56.1). Running two viewers at once also triggers this.

## Measurements
Stage three report. Ryzen 5 1600, RTX 3070, 32 GB, Release build, 200 m map. A tick has 33 ms; a frame has 16.7 ms at 60 a second. The target is 1,000 entities.

Core, 60 s loop (`sim_bench --profile <count>`):

| | 1,000 | 10,000 | 100,000 |
|---|---|---|---|
| Building the world | 3 ms | 27 ms | 0.27 s |
| World in memory | 0.6 MB | 2.4 MB | 24 MB |
| Worst tick, one blast | 0.3 ms | 3 ms | 33 ms |
| Worst tick, 21 Echoes blasting at once | 2 ms | 20 ms | 205 ms |
| Last tick of a loop (restart) | 0.1 ms | 0.4 ms | 6 ms |
| Changing the entity count mid-loop | 22 ms | 0.23 s | 3.3 s |

Viewer, 30-minute loop, all paths drawn, VSync off (`stress.ps1`): 1,000 entities 2 ms a frame (99 in 100 under 4 ms); 10,000 entities 13 ms (99 in 100 under 21 ms).

Since 0.11 the obstacle course is measured too. 1,000: 1 s to build, worst tick 10 ms. 3,000: 2 s, 26 ms. It buckles from about 5,000 (38 ms a tick; at 10,000 77 ms and 23 ms a frame), from many ways being searched soon after a blast, so the script tries it at 1,000 and 3,000. Open ground still holds at 10,000. Numbers per build are in `BENCHMARKS.md`.

In 0.12 path finding got somewhat slower (floors): the obstacle course at 3,000 reached 32 ms a tick, and a random layout at 3,000 buckles (41 ms). The script now tries both at 1,000 and 2,000 (22 and 27 ms at 2,000).

- **Bottleneck found and fixed:** drawing whole routes of a long loop. With a 30-minute loop "All NPC paths" took 11 ms a frame at 1,000 and 104 ms at 10,000. It then drew the minute being played; since 0.29 it draws from the start of the loop again, into a picture (`PathLayer`) that is only added to while the view stands still. With every path drawn this holds at 2,000 entities; at 5,000 and 10,000 about 1 frame in 100 takes 40 to 65 ms. Echo paths are reduced to their corners.
- The core needs no work at 1,000 or 10,000. At 100,000 it goes over a tick's time when blasts stack up, so the stress benchmark stops at 10,000.
- Memory does not grow: 200 rounds of building, playing, seeking, saving and loading (`sim_bench --soak`) ended 0.4 MB apart after the first 20.
- Determinism: skipping around six loops gives the same state at the end of each as playing them straight (`sim_tests`), and the stress runs have no mismatches.
- Left out because nothing calls for them: byte packing, particle offload, compute shaders, streaming.
- Not measured on an older PC.

### A 24-hour save
The viewer's longest loop is 1 hour; measured once with the limit raised for the test.

| One 24-hour loop | 50 entities, 50 m | 1,000, 200 m |
|---|---|---|
| Session file | 36 MB | 640 MB |
| of which snapshots | 26 MB | 498 MB |
| Memory while running | 66 MB | 920 MB |
| Saving (other thread) / loading | 0.4 s / 0.5 s | 8 s / 9 s |

Snapshots grow faster than the time played, because hurt and dead entities pile up within a loop. At 10,000 expect several GB (not measured). 24 hours of play as 48 loops of 30 minutes is far smaller: each loop adds only its inputs, about 18 kB for a move every 2 s.

## Not checked yet
- Real mouse clicks, hovering, tabs, column sorting, right-button charging, WASD with Shift and the panel buttons have not been exercised by hand. The core behaviour behind them is tested, and a scripted run shows it in the viewer.

## Benchmarks
- `sim/stress.ps1` runs everything for a build: all of it at once (the run kept since 0.9), then on their own path finding, a blast that changes everyone's day (open ground, then where ways must go round things) and the morning after (`sim_bench --suite`), then the window. It adds the run to `BENCHMARKS.md`.
- `sim/report.ps1` reads every run in `BENCHMARKS.md` into `benchmarks/history.csv` and `history.js` and opens `benchmarks/report.html`: maxes, what moved since the last run, and each case over the versions.

## Heights in the cabin (0.48)
- A cast entry may say `"height": [lowest, highest]` in metres: birds and squirrels. `Simulation::liftOf` picks a perch from the spot it is at, and goes from one to the next as it moves; 0 when thrown, held or dead. Positions stay those of the floor, so floors, paths and blasts are unchanged. The Z column shows floor plus lift.
- The cellar is floor -1 (3 m down): Barnaby, his things, the coil, crystal and notebook. Tutorials are all on one floor, and nothing jumps.

## The icon (0.48)
- `sim/data/icon/make_icon.py` draws it (needs Pillow) into `app.ico`, 16 to 256 px, each size drawn for itself; `app.rc` puts it in the program, and SDL gives it to the window and the taskbar.

## Echo lines (0.49)
- Under the time bar each Echo has a line on the same scale (four on show, the rest scroll): filled up to when its loop was ended (the End loop moment, noted as a command that does nothing else; otherwise the whole loop), with its world-touching actions in red. The same moments are pink marks on the bar.
- Clicking a line, or an Echo's row in the All tab of the entity list, follows that Echo: camera, a ring round it, its path thick. Esc, the button over the map or following anything else lets go.

## Benchmarks (0.50)
- Skipping in the timeline: after half a minute of play, to the start, on, to the middle, a minute ahead and back (`viewer/demo.h`). Headless in `sim_bench --headless`; in a window with the map only by `--skip-sweep 1`, timing each skip with the drawing of where it got to.
- Since 0.52 the full run is every fifth version and `stress.ps1 -Short` the rest; graphs leave gaps, and sections needing everything show the last full run.
- The graphs in `benchmarks/report.html`: pointing shows the version, its numbers and bookmarks; dragging zooms in on versions, a click makes one wide, double click or "all versions" goes back.

## Selecting (0.51)
- The "Entities list" (top left) has two groups: Dynamic (you and your Echoes, and the types that move by themselves) and Fixed (the rest), split by the type's kind. "Narrow it down" shows only with two or more living beings.
- "Selected" (bottom left) shows whatever moves and is selected: someone, a creature, a moving thing, an Echo or the present you; by the map, the list, the legend (a row standing for one) or the Echo lines. Following it with the camera is a button there.
- "Inspect" (bottom right, fixed height) shows buildings and things that stay put.
- The camera never zooms by itself unless "auto zoom" (over the map) is on.
- `--click "x,y;x,y"` clicks at pixels in a command line run, for checking this.

## Solid things (0.49)
- `core/src/solids.cpp` keeps the exact shapes you and a possessed body cannot go through, on every map: lines (walls, fences, hedges), water away from bridges, trees and other circles, and buildings (those to go into have walls with doorways; the rest are solid whole). Bucketed by place, so a step costs the same on a large map. Rules version 12.
- NPC ways use the coarser grid in `nav.cpp`; a test holds that none goes through a wall, fence, hedge or water. They do go into buildings that have no inside.
- The end of the road and the dummy stations are places, not structures (`"solid": false`).

## Zooming (0.49)
- A path picture that takes over 8 ms to draw is moved and sized to the new view while zooming or panning, and drawn properly every 150 ms or so. 1000 entities with whole paths, zooming: 14 ms a frame before, 1.1 ms after.

## Levels you play (0.47)
- A level file may have `play`: `doors` (opened by `plates` all pressed at once, with `stays`, or by `body`: while someone is in that one and within 3 m), `carry` (an object picked up by walking within 1.2 m and the socket it belongs in), `exit` (finishes the level; dead until what is carried is in its socket), `hints` and `solution`. `button` gives it a button under the map list.
- In such a level walls, water away from a bridge and closed doors stop you (`core/src/play.cpp`): the distance to a line's centre against half its width plus 0.4 m, in integers, taken in pieces so nothing is jumped over. Other maps are as before.
- Doors, what is carried and completion are state (`PlayState`): in snapshots, saves (format 16) and the checksum. Rules version 11.
- Walking is a doing in these levels, so a loop need not repeat the one before it.
- A hint stays until its goal, or a later one's, is reached, however that happens.
- Taking what an Echo was going to pick up later is a rift of its own kind: rewind 3 s or reset the level. It cannot be resolved by being the Echo.
- Keys: Q ends the loop (you stand still to its end), F5 resets the level, Enter goes on from a finished one.
- Autoplay (`viewer/autoplay.h`) plays the `solution` steps (go, loop, take) by ordinary commands; the tests use it too. One toggle in the timeline says whether anything that loads the world again (opening the viewer, picking a level, F5, Restart, Play again, changed world settings) runs on by itself, playing the level's solution at your playback speed; off, it loads paused, except on pressing play on a finished level. A loaded session follows it too, without the solution. Any doing of yours (a movement key, E, R, a click that acts, an interaction button, dragging time) takes over from where it is.
- Interactions (their own section): scenarios, random blasts, and blasts at you or at the busiest spot, rocks, holding and releasing, going into someone. Player speed, body reach, same spot and time rifts are under Controls.

## The block, and a rift in a level (0.53)

- A level's block (`play.carry`) is picked up and put down with R (`PickUp` and `PutDown` commands, so Echoes repeat it). Lying, it is an obstacle like a rock and a weight on a plate. A socket (`carry.to`) is optional.
- Rocks use the same key (0.54): put down where you stand, the one next to you picked up.
- `play.mend`: the exit counts only after a rift has been resolved. `play.sprintFrom`: the first loop you can hurry in.
- Hint goals `placed`, `resolving`, `mended`; a hint's `calm` text shows while no rift is coming.
- Autoplay steps `wait`, `pickUp`, `putDown`, `resolve`, `return`; resolving can let go early, and the Echo's remaining steps are skipped.

## A blast in a played stretch (0.54)

- The bug: a blast queued after rewinding cut off the rest of your recording, so you walked on in the last recorded direction.
- Now a blast goes in between the recorded commands. Up to where the recording reached, the present you is held to it as an Echo is (same results, same walk within `sameSpot`).
- At the first mismatch the replay stops: `Conflict` says when; the viewer offers to undo the blast (`undoMeddling`) or carry on. No rift resolving.
- Taking over yourself (moving, possessing) is a new choice: the recording is cut as before; if that was not a step, a stop is added.

## Following a tutorial (0.55)

- The box at the foot of the map is always there at one size; its buttons do not move.
- Viewer only: under autoplay the clock holds 2 s at each new step, loop and rift change (Space or a click skips), with a ring round what the step is about. A finished level plays again after 3 s while the autoplay toggle is on.
- A pink bubble marks a loop ending and beginning, and an Echo reaching its loop's end.
- `+` and `-` step the speed through 0.5, 1, 2 ... 32.

## Tutorial 3 as one room (0.56)

Level fields, all in `play`:
- `carry.from`: the loop the block can first be picked up in (an Echo by the loop it was recorded in).
- `carry.snaps` / `carry.never`: a plate the block settles in the middle of and covers whole, and one it cannot be put on.
- `mendOn`: a blocked-way rift is resolved by standing on this plate when the recording did, not by nearness to the old path.
- `strict`: hints advance one at a time; the loop can be ended only at the `echoOn` step, on that plate.

An Echo kept out by a settled block is a rift at once. Too late for one, "Try loop again (Q)" takes back this loop's recording and keeps the Echoes (`takeBack(1)`).
Symbol shrink is 32% by default (was 20%), saved under a new key so that old settings take it.

## A finished playthrough (0.59)

Completing a level stops the clock for good: the timeline stays as played until Play again or another level. Only a run that autoplay played starts over by itself; the viewer keeps a copy of the finished world meanwhile (`past`), and touching the timeline goes back to it.

## Backwards and bounce (0.57)

- `rewindTo(tick, stops)` restores and replays like `seekTo`, and keeps a stop every 6 ticks of the stretch it replayed, so the next step back is short. The caller empties `stops` when anything else is done.
- Bounce turns at the last tick (the loop is then not left by itself) or at a finished level, after the end pause. Backwards nothing is judged or asked and the log is untouched; moving, any action or unticking goes on forwards from there. The forward passes replay the recording, without autoplay's step pauses.
- Tests play the three tutorials and a 1,000-entity loop with an Echo and blasts forwards, back tick by tick and forwards, comparing `stateChecksum` at every tick; a failure names the first tick and what differs.
- Benchmark rows `rewind` / `headless` / 1000: `rewind_avg_ms`, `rewind_worst_ms` per backward step over a 60 s loop.

## Backwards without the hitch (0.58)

The stretch before the one being shown is worked out on a copy of the world, two ticks for each tick gone back (`Simulation::Rewind`, `prepareRewind`); while a bounce waits to turn, the first stretch is worked out the same way. Only a long step (a jump past both) replays here and now.
