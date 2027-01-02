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

# Optimization
What to reach for when there is a hitch. Version numbers say where something was tried in the prototype.

## The rule of thumb
- A crowd does not need millisecond precision. Someone reacting a few ticks late is not noticed; a blast itself takes longer to play than that. So when much falls on one tick, **spread it over several**.
- The limit is a **fixed count** (so many a tick, in a fixed order), never "as many as fit in the time". A time limit would make two runs, or two computers, differ, and loops must replay exactly.
- What the simulation does must **not depend on where the present player is**. The player stands somewhere else every loop, so a distant person could act differently without being touched, which would look like a time rift.
- Measure first, on the case that hitches, and again after.
- When the picture hitches, the simulation slows with it and does not race to catch up: the prototype plays at most 5 ticks a frame (times the playback speed). Keep that in the engine.

## What has helped
- Not everyone phones, hangs up or gets up on the same tick: their own number spreads them over a second (0.21; Town square's worst tick 42 ms to 3 ms).
- At most 12 ways searched a tick on a map; the rest get up a tick or more later (0.35; worst blast tick on a random layout with 2,000: 41 ms to 14 ms, the last one up about 3 s later).
- Destinations that many walk to have one flow field each, made once and shared (0.11).
- Rooms are only joined to the way when someone heads into them.
- Only what is disturbed is kept in snapshots and saves; the rest follows from the plan. Rewinding loads the nearest snapshot and replays.
- Saving runs on its own thread (0.8.1).
- Paths already walked are drawn once into a layer and reused; only what is new is added (0.29).
- Flat, small data: 16 bytes an entity, integer maths.

## Ideas, not tried
- Order a spread-out queue by distance to the **event** (with a fixed tie-break), so that those nearest react first.
- Update only the **picture** of distant things less often, going by the camera. The simulation behind it stays as it is.
- One way found per herd or group, shared.

