# Open questions
Each has a recommendation. Move the answer into the document it belongs to and remove the question here.

## Later
1. **What can you possess first?** To be discussed with the tutorial's possession lesson. `../MECHANICS.md` says large animals first; stage seven of the plan says large creatures and humanoids from the start.
   Recommendation: both from the start.
2. **Health of NPCs and creatures: percentage or named states?** The prototype uses healthy, injured and dead for now. `docs/Game-Mechanics/city-block-sim.md` says "Aliveness/Operability (%)", `../NPCs.md` says "Healthy, Injured".
   Recommendation: one byte holding 0 to 100, with the named states derived from it.
3. **Grid or millimetres?** `docs/Game-Mechanics/city-block-sim.md` uses a simplified 2D grid with a z axis; the prototype uses integer millimetre positions.
   Recommendation: keep millimetres; add a coarse grid on top when paths and zones need it (stage four).
