# Terminology
The words used in this project. Add a term here when it becomes established.

## Time
- **Loop (time loop):** a set stretch of time that starts over when it ends.
- **Echo (plural Echoes):** a past version of you, replayed from what you did in an earlier loop.
- **Time bubble:** the protective bubble around an Echo. You can enter its space as long as you change nothing. See [MECHANICS.md](MECHANICS.md#time-bubbles).
- **Time rift:** what you cause by changing something for an Echo. You get spit out of the bubble by being rewound, and can resolve it by re-playing that Echo. See [MECHANICS.md](MECHANICS.md#time-rifts).
- **Chronography:** modifying the predetermined timeline. See [LORE.md](LORE.md).

## The player
- **Ethereal form:** you when not in a body; invisible to the physical world.
- **Possession:** taking over an NPC, creature or object to act in the physical world (earlier: body-snatching). See [MECHANICS.md](MECHANICS.md#possession).
- **Haunting:** what you do from inside an object: a noise or a nudge that frightens NPCs or draws them to look.

## World
- **Entity:** anything simulated: NPC, creature or object.
- **Type:** what something is, in a tree where each type inherits from its parent (NPC, employed; creature, mammal, dog).
- **Building / place:** a fixed spot with a role: home, work, study, shop, leisure, hospital or clinic.
- **Moving object:** an object that moves by itself in a fixed pattern: rolling tube, car, elevator.
- **Map:** a predefined layout of buildings, roads and obstacles. Without one the world is open ground.
- **Floor:** one level of a building that can be walked into; 0 is the ground.
- **Fixed object:** one a blast cannot move.
- **Random layout:** a map thrown together from the seed, for testing.
- **Site:** a building or piece of terrain that can be selected.
- **Itinerary:** an entity's day as the destinations it goes between, without the corners on the way.
- **Daily routine / stress routine:** one scaled day per loop, or off and back every minute to load the simulation.
- **Event of the day:** something that happens in a loop without the player (a crash, an explosion, someone falling ill), the same every loop unless prevented.
- **Company**: what a workplace is called and who is in it.
- **Position**: CEO, manager, specialist, staff or assistant; it sets the pay level (low, middle, high).
- **Anchor:** a destination many walk to (a door, a park), for which the way is worked out once (a flow field).
- **NPC:** a humanoid that follows a schedule.
- **Schedule / route:** what an entity is predetermined to do during a loop.
- **Interference:** anything that makes an entity depart from its schedule.

## Status
- **Physical status:** healthy, injured or dead, and whether held, knocked down or displaced.
- **Emotional status:** how someone feels: shaken, distressed, grieving. Several can be true at once.
- **Current behaviour:** what someone is doing now instead of, or as, their schedule: following plan, returning, seeking care, resting, calling, going home.
- **Returning:** going back to the schedule, which needs a new route.
- **Activity:** what the schedule has someone about: at home, working, studying, shopping, free time.

## Simulation
- **Tick:** one simulation step; 30 per second.
- **Track:** the recorded input log of one loop of play; an Echo replays it.
- **Snapshot:** the saved world state at a moment, used to jump or rewind quickly.
