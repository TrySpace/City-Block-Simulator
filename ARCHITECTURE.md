# Core Components
Game Manager - Manages main simulation loop, schedules deterministic steps
Replay Manager - Stores initial game state, records & replays inputs for each playthrough
Input Recorder - Captures player input (frame by frame)
Echo Controller - Plays back past inputs as autonomous Echoes
Game State Manager - Applies deterministic updates and enforces immutable past states (bubbles)

# State Recording System
Two kinds of record:
- **Input log:** every player input with the tick it happened on. It is the source of truth: replaying it on the same starting world gives the same result.
- **Snapshots:** the full world state, saved periodically. They are for jumping to a timestamp and for quick rewinds; load the nearest earlier one and replay the inputs from there. They can always be rebuilt from the input log.

Player state recording is precise, while the general NPC schedule is predetermined and can be interpolated when precise location is needed, or when NPC schedule is interfered with, a more precise record is kept of specific responses and new pathing or scheduling.
- Player state: transform (position, rotation), current animation, velocity, held items.
- Objects: physics state (rigidbody position/velocity), toggled states (doors, switches, etc.).
- NPCs: global schedule clock, current position, state machine state (walking to target, idling, sleeping).
- Interactions: specific one-off events, e.g., "player pulled lever at t=125.4s.", or "NPC tripped over rake at t=123s"

# NPC response to interference
Each interference is recorded and overwrites the predetermined schedule. How severe responses are, with examples, is in [CONSEQUENCES.md](CONSEQUENCES.md).

# The simulation and the engine
Decided 2027-01-02, for the step to Unreal.
- **The simulation decides everything that can change how a loop turns out:** positions, routes, who can walk where, what blocks, what a blast or a thrown thing does to anyone. It does so from its own data, in whole millimetres and fixed ticks.
- **The engine draws it** and plays what is only for show: animation, particles, debris, cloth, ragdolls that nobody's loop depends on. Nothing it computes goes back into the simulation.
- So the engine's own navigation, character movement and physics do not move anything the simulation owns. Two answers to "where is it" would drift apart, and a loop would not replay.
- One source for the shapes: the engine's level is built from the level data the simulation reads (walls, doors, floors, heights), not modelled a second time by hand.
- The price: how moving feels (slopes, stairs, jumping, bumping into things) has to be made in the simulation, not taken from the engine.

# Optimization
What to reach for when there is a hitch. Version numbers say where something was tried in the prototype.

## The rule of thumb
- A crowd does not need millisecond precision. A reaction a few ticks late is not noticed, and what sets it off usually takes longer to play than that. So when much falls on one tick, **spread it over several**.
- The limit is a **fixed count** (so many a tick, in a fixed order), never "as many as fit in the time". A time limit would make two runs, or two computers, differ, and loops must replay exactly.
- What the simulation does must **not depend on where the present player is**. The player stands somewhere else every loop, so a distant person could act differently without being touched, which would look like a time rift.
- Measure first, on the case that hitches, and again after.
- When the picture hitches, the simulation slows with it and does not race to catch up: the prototype plays at most 5 ticks a frame (times the playback speed). Keep that in the engine.

## What has helped
- **Stagger what would fall on one tick.** Anything many do at once (finishing a reaction, a message reaching its receiver, getting up again) is delayed a little by each one's own number (0.21; worst tick on one map 42 ms to 3 ms).
- **Budget costly work per tick.** A fixed number of path searches a tick, a setting of the world; the rest wait (0.35; worst tick after a large blast 41 ms to 14 ms, the last one moving about 3 s later).
- **Compute once what many share.** One flow field per destination that many walk to (0.11).
- **Do work only when someone needs it.** An inside is only joined to a path when someone heads into it.
- **Store only what differs from the plan.** Snapshots and saves hold the disturbed; the rest follows from the plan. Rewinding loads the nearest snapshot and replays.
- **Keep slow work off the main thread**, such as saving (0.8.1).
- **Draw once and reuse** what does not change; add only what is new (0.29).
- **Flat, small data** and integer maths: 16 bytes an entity.

## Ideas, not tried
- Order a spread-out queue by distance to the **event** (with a fixed tie-break), so that those nearest react first.
- Update only the **picture** of distant things less often, going by the camera. The simulation behind it stays as it is.
- One path found for a group moving together, shared.

