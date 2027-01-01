# Simulator
Player is ethereal and cannot directly interact with physical objects or NPCs, only through specific acquired skills can they interact.
The player travels back in time at the end of a certain time period, and then is respawned to the start of that time and space. Thus they start a new iteration where their past versions of themselves are doing the things again that they did before they traveled back in time.
This creates an endless loop of opportunities where more and more versions of the player are added to the already determined events by the past playthroughs of the set time-period.
The simulator records a deterministic record of events, maintaining pure causality.
What you can change about past events is set out under Conflicts and Reconciliation.

The simulator consists of:
- A Recording system that records the player's inputs.
- An NPC scheduling system with deterministic outcomes, but the player can change their predestined outcomes and the simulator records these for replay.
- A playback system that records previous player playthroughs of the same time-period.

## Gameplay Emergence
Cooperative self-chaining: set up objects that your future iterations can use.


## State Recording
What gets recorded is listed in [ARCHITECTURE.md](ARCHITECTURE.md#state-recording-system).

## Semi-Deterministic NPC Scheduler
- Supports multiple overlapping playbacks of player influencing the world.
  - Simulation logic is deterministic unless interfered with explicitly by player, or by an indirect action the player initiated.
- Each "ghost" playback acts as an active agent updating the world through recorded inputs/states.
- NPC can react to certain events that the player caused to change their pathing or scheduling altogether, causing in some cases cascading consequences that are played out in real-time.

## Ghost Replays as Autonomous Entities
- Each restart of the time-period instantiates a new ghost player entity that runs their respective recorded data like position and their interactions.
- Recorded ghosts cannot be interacted with directly, and what they acted on is marked as touched.
- Recorded ghosts leave behind a bubble-trail of where they have been, which limits the current player's scope of interference. You can enter a bubble's space as long as you change nothing; changing something causes a time rift, see [MECHANICS.md](MECHANICS.md#time-rifts).

## Conflicts and Reconciliation
The idea: you can always change things, as long as the conflict can be resolved.
- By default past events do not change, and you cannot directly interact with a past self.
- For now a later version of you does not touch something an earlier version already touched or moved, because that conflict would be hard to resolve.
- A past action can be changed when a simple reconciliation corrects that past version; not when the cascading consequences are too big.
- Ways to resolve a conflict manually may be added later.
- If a conflict cannot be resolved, we rewind back to a bit before the conflict was initiated.

Where two versions do act on the same thing, the last interaction wins:
- Booleans like a lightswitch: the state is whatever was set last (no toggle).
- A button like a dispenser: objects are dispensed whenever it is pressed.
- An object that was already collected cannot be collected again.
