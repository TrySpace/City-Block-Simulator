# Open questions
Each has a recommendation. Move the answer into the document it belongs to and remove the question here.

## Later
1. **How are conflicts with a bubble resolved?** Decide after playtesting. Bubbles are impenetrable by default; the re-do idea in `docs/Game-Mechanics/time-loop.md` is one candidate.
2. **What can you snatch first?** To be discussed with the tutorial's snatching lesson. `../MECHANICS.md` says large animals first; stage five of the plan says large creatures and humanoids from the start.
   Recommendation: both from the start.
3. **Health of NPCs and creatures.** The player has none; NPCs and creatures you snatch might. `docs/Game-Mechanics/city-block-sim.md` says "Aliveness/Operability (%)", `../NPCs.md` says "Healthy, Injured".
   Recommendation: one byte holding 0 to 100, with the named states derived from it.
4. **Grid or millimetres?** `docs/Game-Mechanics/city-block-sim.md` uses a simplified 2D grid with a z axis; the prototype uses integer millimetre positions.
   Recommendation: keep millimetres; add a coarse grid on top when paths and zones need it (stage four).
