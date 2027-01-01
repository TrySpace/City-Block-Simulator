# Chronography Prototype - Time Loop
Rapid Prototype of concept and testing of game-loop; to determine what is fun to play with the concept. How far and complex can we take the simulation while still being comprehended by the player (will you still remember what you did after 10 loops?)

Version 0.01
Update this document when steps have been executed, and edit when the executed steps have deviated from the written content, or if additional or less steps have been done.

# PLAN
Planning stages to gradually and incrementally hill-climb the simulation framework towards its goal of running as smoothly as digitally possible.
The end goal is to have a very configurable and iterable piece of software that is versatile and easy to improve on and modify once the core is setup.

# Specs
It should be able to run on an older computer, albeit with graphics turned all the way down, the core should run smooth and minimally.
But we will build for a default of Medium to High graphics, and will test and try to optimize Ultra settings at the very last stages if there is time left.
We build several layers:
- The data layer
- Logic layer - responds and makes decisions to changes in data
- UI layer
- Player affect layer
- Graphics layer

# Tracking Data Models
With each stage of development we document and inform about the change in the basic data models.
Things like how small/large some property would be in bytes and how we can optimize it by limiting certain values (like 0/15, 0/255 or clever hex tricks to store certain specific values) mostly for engine level data and things like shaders; for optimizing and minimizing overhead and redundancy; when it runs well at 100, how about 1000? would halving a certain values' bit-size save twice the memory?
For each new classification type we keep track of newly added properties, like enumerations of certain types; so for each commit we do we can clearly see new additions.
Function names should be named well and provide clues to their function. their self documentation should be extensive and give human coders a way to sensibly understand what is going on, no matter how complex a whole holistic set of tightly coupled functions are; since for ultimate optimization some code will likely be very obtuse, but we still need to keep it comprehensible for people that want to comprehend what it does, and how it does it, without reading the code, but by reading the comments.

## Config & Documentation
The configs should function as self-documenting as much as possible.
At the end we want as much config files as possible; json or YAML whichever is more appropriate to have high level overviews of the different aspects of what we're simulating.
We keep these concerns separate, but grouped:
- Basic simulation component definitions
  - Entities; NPCs, objects, environments, behaviors etc.
- The generated spatial world maps
  - The map's entity/asset locations
  - The simulated predetermined paths
- The recorded player paths
  - The player's entity affects/interferences



# Basic Data Simulation layer
By default for the simulation testing, mostly in the beginning, we would randomize start locations and paths and have numberfields to scale up entity numbers. At a certain point we will run into cascading effects; where things cause chain reactions and might create big spikes of recalculating or decision tree walking. We have to optimize to minimize the load of cascading effects by using clever techniques and offload certain things on separate CPU threads. The simulation itself stays on the CPU; GPU compute shaders may be used later for visuals and untouched background crowds.

## Stage One - Basic Simulation Loop
Create the basic simulation logic and data structure for a 1 minute loop (length is configurable; closing a loop early comes later). Just automatic restart of the loop; purely performance testing and debugging stage.
Track several entities across a 2D map in XYZ coordinates. Each entity starts with a basic state of neutral; meaning it is doing the thing it was planned to do; each entity has a deterministic route planned out for the whole loop; whether that is moving around, or just staying in one place. They're just little dots/circles for now.

Display the simulation on a simple 2D screen; user can click on entities to select them and show details in sidebar. (this might later become our minimap, if/when we unlock it, tbd if that will make it to the final product)
We're able to pause/continue it.

Show list of all entities; their name and their current location.
This simulation has no purpose other than testing and verifying the data structure and logic of a looping system.
The data layer runs separate from the interaction layers.

## Stage Two - Add Specifics & Player
We make some different temporary entity types to test with; NPC, creature, object. Each type with their own color.
Each NPC and creature goes certain places each loop. Some objects are just there, no movement. Some objects might be moving with physics deterministically, like a rolling tube.

Test simple interference on entities by pausing them by clicking on them, and then letting them go again and have the engine find their path back so they can go back to their normal predetermined schedule. Measure impact on performance.
Test multiple entity interference at once; right click to make explosion; affect several entities at once; measure performance; the longer you hold click the larger the radius so we can test more affect at once.

We add the player as a controllable (WASD) point with its own special color and shape; your inputs get recorded (see `../ARCHITECTURE.md`), and at the end you respawn at the same starting location and can move around again while seeing your Echoes move around.
We can speed up time to test multiple loops. The loop length stays configurable.
We should also test rewind to test determinism is intact.

## Stage Three - Optimization
Consider if some deterministic entities can be/use particle systems or other clever tricks to offload the main thread, as long as they are not interfered with they can basically be very long animations etc.
Test with really high numbers and track performance, determine where bottlenecks are and determine where simplification or efficiency should be applied. Try to reduce memory usage, detect memory leakage. See what causes CPU spikes; can we load some things gradually? Initial load doesn't need to be instant; can we use streaming strategies?
What byte-level optimizations can we do?
What compute shaders can we use to make visuals and untouched background crowds faster? Can we use HLSL for things now or later?
Monitor and report.
Test determinism, rewind and speed up; measure performance; optimize.
The focus is 1,000 entities; larger numbers are only checked by the stress benchmark. Byte packing, particles, compute shaders and streaming wait until a measurement calls for them.

## Stage Four - Obstacles
Now we focus on physical paths; or rather areas that are accessible for which entities.
We now expand the simple 2D map with a third dimension, starting with some simple elements like buildings, walls, trees, lampposts; but still without any 3D engine, we already track the Z coordinates and we should be able to utilize that through deterministic routes; no-one is jumping on anything yet; the only thing we should be concerned about for now is multiple floors; entities go up stairs and move in their z-index.
We might have a slider to move our 2D view up so we see more of the top map layer; kind of like a disection, while still showing the very ground floor we highlight the current focused Z levels and bring the entities into focus that are on that level.
This all still stays separate from the simulation layer, this is just a debugging and benchmarking tool to inspect the simulation.

We distinguish loose objects from things that are immovable or attached to the world (roads, buildings, barriers, trees); even though in some cases they might come loose. And those would be classified as infrastructure, architecture, nature etc.
Buildings are basically boxes with openings and walls inside;
We classify certain areas, like roads, residencies, work, store, public space, private space, nature. (we can research real life property law, zoning laws to determine a list of area types) And we can probably use the same or similar research to determine the classification of things; e.g. is a lamppost infrastructure or a utility, or is it its own category? How granular do we want to go? For now we keep it simple but in the future we might want to expand taxonomy depth.
Each entity type has their own general areas where they will move; NPCs walk on footpaths, inside building etc. animals might walk mainly in parks, nature, but might cross roads. We're not building any intelligence yet, we're just building a predetermined scene that can be looped, instead of the previous randomized simulation tests.
Buildings have insides: rooms either side of a corridor from the door, with people in the room that their job, pay or injury calls for.

## Stage Five - Determinism
Nail down that the same world and the same inputs always give the same result, before anything builds on it: on every run, after a rewind or a save and load, in Debug and Release.
The first result is a few randomly generated layouts to look at. One is picked and continued from, and becomes the basis for the first handmade deterministic levels, where names, companies and the like can be set by hand.

## Stage Six - Time Rift Resolution
What happens when you change something for an Echo (`../MECHANICS.md`, Time Rifts): you get spit out of its bubble and rewound, choose to resolve the rift, play that Echo past the interference, sync up with the timeline it already had, and return to your present self just before where you were.
A rift that cannot be resolved puts you back before the interference.

## Stage Seven - Possession
Possession is where you take over an NPC, creature or object and act in the physical world through it.
To test it in the top-down view: a follow camera, zoomed in on the player and moving with you, still from above. A click possesses what you click, from close by. Each thing you can possess moves its own way, so that they can be compared.
Above zones can be used as areas where the player is not allowed to be; while possessing you can then walk around as an NPC that IS allowed to be there, and you won't alert other NPCs of your class as long as you don't do really weird things.
Your ethereal body cannot move through solid objects; to get through certain smaller spaces you need to possess a small creature, which you are only able to do later when you have progressed and collected a certain amount of XP-like items. At first you can possess large creatures and NPCs of humanoid size (a bit bigger than your own).
When not possessing you are invisible to the physical world.
When you leave an NPC it is left there, status confused, takes some time readjusting, and then tries to get back to where it would have been; if that is far away it might run to catch up. If it can never catch up, it adjusts its schedule and still tries to do the things it planned. This is the player affect and conflict resolution layer.
NPCs show symbols or emotes above their heads for their status. We can start with emojis and later replace them with icons in the style of the game.

### Possessing objects: haunting
Objects can be possessed too.
1. At first you cannot move at all.
2. Later you unlock making the object make a noise.
3. Later still you can nudge it a little, for example so that it falls off something.

This is haunting: it affects NPCs, frightening them or making them come and investigate. It is where the idea for the Haunted Cabin Simulator came from.

## Stage Eight - Playtesting
Play what there is, rifts and possession, and find out what is fun and what is not before building on it. Questions kept for this stage include how precise matching an Echo's result has to be, and how objects are placed (`../MECHANICS.md`, Time Rifts).

## Stage Nine - World Building
Define and refine the NPCs, creatures and objects further, including their tendencies per type, inherited and overridable like other properties:
- how much of their time they are indoors (creatures mostly outside, with a small chance of getting in; a mouse about half),
- what they stay close to (walls, bushes),
- where they rest (birds mostly in trees, on high walls, on buildings),
- where objects are likely to be.

## Stage Ten - Deterministic Test Scenes
We implement a few different predetermined scenes we can switch between to test, tiny loop (minimal puzzle type prototype), small map (house in forest), medium (hotel on island) and large map (City Block). We remember the one last selected.
This is still minimal UI, top-down testing the core simulation. We can now also finetune and brainstorm about how the data should be shaped, how we will make our game engine talk to/interpret this data layer and the interaction layer; the affect & conflict resoltion layer.
All maps have mostly flat or wavy landscapes (we can test the Z axis works correctly), except the city block is just flat concrete. The simple vertex models have no complex textures or lighting etc, just basic global illumination. The models are simple and serve as placeholders, and have no hitdetection or anything, purely for rough visualization of the simulation.

## Stage Eleven - Affect types testing
Now interference with clicks in the simulation screen applies different effects.
We can test and experiment to simulate different degrees and types of affect we impose on entities like NPCs to test their response;
An NPC you have just left might panic based on the context or their personality type. This would be a second order affect that the player caused and their panic might influence other NPCs or it might affect the job they were supposed to be doing.
For example a NPC should be watching a gate or monitor, but then either they get possessed, or someone else does and distracts them by panicking afterwards

## Stage Twelve - Consequences & Replanning
Once the deterministic work is in place, we test consequences: when an event is traumatic enough, like an explosion, an NPC replans their whole day. At the very least they leave the affected area, and if their home is outside it they go there. Other places to fall back on are described in `../CONSEQUENCES.md`.
This includes injury and death: the injured go to a hospital, a clinic or home, and a death affects other NPCs, who call an ambulance or friends (`../CONSEQUENCES.md`).
A replanned day has to stay deterministic, so that it repeats in every loop. Measure what it costs when many NPCs replan at once.

## Stage Thirteen - Optimization
Another optimization pass. Push the sim to its limits. Try to see if half of NPCs are panicking, what if all of them are? What if we randomly set status on all NPCs? What cascading effects will certain actions have?
Look into coarse-grained parallelism and other strategies to utilize multi-cores without creating a debugging nightmare.
Monitor and report.



## Final Stages
Implement our simulation into Unreal Engine 5.9

### Level
The first level will be in the very abstract alien dimension; with very abstract objects, alien entities in the controlled prototyping dimension.

### Controls
Primarily third person (might implement a 1st person toggle later, as long as it doesn't require changing existing interaction too much)

### Interface
Immersive interface, minimal onscreen HUD elements, if any.

#### Possession
Possession shows your etherial form disappearing like a cloud being sucked into what you are possessing.
The two states look different: in your etherial form the physical world looks a bit foggier, more etherial, once you're possessing someone the world turns normal; as you see it from their eyes. Some things might be only visible to you in the world from the etherial form.

### Mechanics
In the tutorial, you might move around etherial objects because we are in the etherial realm, but later when you switch between ether and physical reality you might have to possess NPCs to grab physical objects.


# Levels
Make levels to create and test different puzzle levels, solve abstract problems, and later more complex situations

## Intro
Short cinematic with chronography history,

## Tutorial
The first levels are in the test-chamber that teaches you basic mechanics.
They will require increasing amounts of loops to solve. Some might have multiple solutions with less loops or other clever leverage of mechanics.
### Specifics
Will have NPCs in the style of our aliens but as sort of test-dummies that move on tracks that we can see

#### Tutorial 1
#### Tutorial 2
#### Tutorial 3
You possess someone; now you are visible
Zones, stealth

## Final Challenge
Combines all learned mechanics into a big puzzle in a large test chamber
### Specifics
NPCs will move on invisible tracks; getting closer to the real-life scenario we'll see in the Field Test

## Field Test
You are sent to a remote homeplanet to investigate a rift in space-time, and are challenged with all knowledge you have to solve it.