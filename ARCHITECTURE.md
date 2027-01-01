# Core Components
Game Manager - Manages main simulation loop, schedules deterministic steps
Replay Manager - Stores initial game state, records & replays inputs for each playthrough
Input Recorder - Captures player input (frame by frame)
Ghost Controller - Plays back past inputs as autonomous ghost players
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
