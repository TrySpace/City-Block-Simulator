# Open questions
Each has a recommendation. Move the answer into the document it belongs to and remove the question here.

"Game mechanics" below means the files in `docs/Game-Mechanics` at the repository root.

## Before stage 2
1. **When can a past self's bubble be breached?** Not settled: the documents conflict.
   - `../MECHANICS.md`: "These bubbles can only be breached under certain conditions; when the outcome is the same, or when an interference is resolved."
   - `../SIMULATOR.md`: "The player can still penetrate the bubble but changes the extent of interactions to avoid incompatible causality with past versions."
   - Game mechanics `time-loop.md`: "Past versions of you or your actions are contained in an impenetrable bubble to preserve the timeline." and "A mechanic allows you to enter a time-bubble and trigger a re-do event. You make changes, which affect the timeloop, then exit the bubble at the same position to keep the rest of the timeline intact."

   Recommendation (follows the re-do in `time-loop.md`): a bubble is closed by default, a re-do lets you in, and the outcome must match (or be resolved) when you leave.
2. **Record inputs or movement?** Not answered. `../ARCHITECTURE.md` records and replays inputs; stage two of the plan tracks movement. The nearest text, game mechanics `time-loop.md`, is about storing bubble states: "Use \"checkpoint\" systems where only key decision points are preserved".
   Recommendation: record inputs plus periodic position snapshots.
3. **Are all past selves visible?** Game mechanics `time-loop.md`: "Only the latest valid canonical loop is rendered in-game". Stage two of the plan and `../SIMULATOR.md` have more and more past versions moving around.
   Recommendation: show every past self; apply "latest canonical only" to redone versions of the same loop.

## Design
4. **What can you snatch first?** Neither game mechanics file says. `../MECHANICS.md`: large animals, then humans, then smaller. Stage five of the plan: large creatures and humanoids from the start.
   Recommendation: follow the plan (both from the start), since the first levels need NPCs.

5. **Grid or millimetres?** Game mechanics `city-block-sim.md`: "A simplified 2d grid with a z axis for height (thus a 3d matrix) is used to simulate entities." The prototype uses integer millimetre positions.
   Recommendation: keep millimetres; add a coarse grid on top when paths and zones need it (stage four).
6. **Health: percentage or states?** Game mechanics `city-block-sim.md`: "Aliveness/Operability (%)". `../NPCs.md`: "Physical Condition -- Healthy, Injured".
   Recommendation: one byte holding 0 to 100, with the named states derived from it.

## Documents and schedule
7. **Stages.** Neither game mechanics file says. `../ROADMAP.md` has 5 stages in about 4 weeks; `PLAN 0.md` has 8 plus Unreal.
   Recommendation: keep the roadmap as the schedule and say which plan stages fall in each of its 5; decide what is cut.
8. **`../01.Haunted Cabin Simulator/PLAN 1.md`** repeats most of `PLAN 0.md` in an older form (for example it still says to test several engines).
   Recommendation: cut it down to what is specific to the cabin and refer to `PLAN 0.md` for the rest.

## Later (City Block phase)
9. **Recalculation by proximity.** Game mechanics `city-block-sim.md`: "these calculations will be executed in order of proximity as to not overload the main thread." If the result depends on when a calculation happens to run, loops stop being identical.
   Recommendation: spread the work by proximity, but have every new route take effect on a tick fixed at the moment of interference.
