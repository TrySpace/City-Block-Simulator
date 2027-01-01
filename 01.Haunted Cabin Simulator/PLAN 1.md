# Haunted Cabin Simulator - TBD

Version 0.01
Update this document when steps have been executed, and edit when the executed steps have deviated from the written content, or if additional or less steps have been done.

# PLAN
Planning stages to gradually and incrementally hill-climb the simulation framework towards its goal of running as smoothly as digitally possible.
The simulation will essentially run as a separate process like a dedicated server and talks directly to the engine layer that will be added later. This keeps the option for multiplayer/coop open for later iterations/expansions.
The end goal is to have a very configurable and iterable piece of software that is versatile and easy to improve on and modify once the core is setup.

# Specs
It should be able to run on an older computer, albeit with graphics turned all the way down, the core should run smooth and minimally.
We build several layers:
- The data layer
- Logic layer - responds and makes decisions to changes in data
- UI layer
- Player affect layer
- Graphics layer

# Tracking Data Models
With each stage of development we document and inform about the change in the basic data models.
Things like how small/large some property would be in bytes and how we can optimize it by limiting certain values (like 0/15, 0/255 or clever hex tricks to store certain specific values) mostly for engine level data and things like shaders; for optimizing and minimizing overhead and redundancy; when it runs well at 100, how about 10000? would halving a certain values bit-size save twice the memory?
For each new classification type we keep track of newly added properties, like enumerations of certain types; so for each commit we do we can clearly see new additions.
Function names should be named well and provide clues to their function. their self documentation should be extensive and give human coders a way to sensibly understand what is going on, no matter how complex a whole holistic set of tightly coupled functions are; since for ultimate optimization some code will likely be very obtuse, but we still need to keep it comprehensible for people that want to comprehend what it does, and how it does it, without reading the code, but by reading the comments.

## Config & Documentation
The configs should function as self-documenting as much as possible.
At the end we want as much config files as possible; json or YAML whichever is more appropriate to have high level overviews of the different aspects of what we're simulating.
We keep these concerns separate, but grouped:
- Basic simulation component definitions
  - Entities; NPCs, objects, environments, behaviors etc.
- The generated spatial world maps
  - The maps's entity/asset locations
  - The simulated predetermined paths
- The recorded player paths
  - The player's entity affects/interferences



# Basic Data Simulation layer
By default, especially in the beginning we would randomize start locations and paths and have numberfields to scale up entity numbers.

## Stage One - Basic Simulation Loop
Create the basic simulation logic and data structure for a 1 day loop.
Track several entities across a 2D map in XYZ coordinates. Each entity starts with a basic state of neutral; meaning it is doing the thing it was planned to do; each entity has their daily deterministic route planned out; wether that is moving around, or just staying in one place all day. They're just little dots/circles for now.
Display it on a simple 2D screen; user can click on entities to select them and show details in sidebar.
We're able to pause/continue it.
Show list of all entities; their name and their current location.
This simulation has no meaning other than testing and verifying the data structure and logic of a looping system.
The data layer runs separate from the interaction layers.

## Stage Two - Add Specifics & Player
Entities get different types; NPC, animal, object. Each type with their own color.
Each NPC and animal goes certain places each day. Some objects are just there, no movement.
Test simple interference on entities by pausing them, then letting them go and have them find their path back again. Measure impact on performance.
Test multiple entity interference at once; right click to make explosion; affect several entities at once; measure performance; the longer you hold click the larger the radius so we can test more affect at once.
We add the player as a controllable (WASD) point with its own special color and shape; this movement gets tracked, and at the end you respawn at the same starting location and can move around again while seeing your past versions move around.

## Stage Three - Optimization
Consider if some deterministic entities can be/use particle systems or other clever tricks to offload the main thread, as long as they are not interfered with they can basically be very long animations etc.
Test with really high numbers and track performance, determine where bottlenecks are and determine where simplification or efficiency should be applied. Try to reduce memory usage, detect memory leakage. See what causes CPU spikes; can we load some things gradually? Initial load doesn't need to be instant; can we use streaming strategies?
What byte-level optimizations can we do?
What compute shaders can we use to make parts of the simulation faster? Can we use HLSL for things now or later?
Monitor and report.

## Stage Four - Obstacles
Now we focus on physical paths; or rather areas that are accessible for which entities.
We now expand the simple 2D map with a third dimension, starting with some simple elements like buildings, walls, trees, lampposts; but still without any 3D engine, we already know the Z coordinates and we should be able to utilize that through deterministic routes; no-one is jumping on anything yet; the only thing we should be concerned about for now is multiple floors; entities go up stairs and move in their z-index. We might have a slider to move our 2D view up so we see more of the top map layer; kind of like a disection, while still showing the very ground floor we highlight the current focused Z levels and bring the entities into focus that are on that level. This all still stays separate from the simulation layer, this is just a debugging and benchmarking tool to inspect the simulation.
We distuinguish entities like loose objects with things that are immovable or attached to the world (roads, buildings, barriers); even though in some cases they might come loose they would be classified as infrastructure, architecture, nature etc.
Buildings are basically boxes with openings and walls inside;
We classify certain areas, like roads, residencies, work, store, public space, private space, nature. (we can research real life property law, zoning laws to determine a list of area types) And we can probably use the same or similar research to determine the classification of things; e.g. is a lamppost infrastructure or a utility, or is it its own category? How granular do we want to go? For now we keep it simple but in the future we might want to expand taxonomy depth.
Each entity type has their own general areas where they will move; NPCs walk on footpaths, inside building etc. animals might walk mainly in parks, nature, but might cross roads. We're not building any intelligence yet, we're just building a predetermined scene that can be looped, instead of the previous randomized simulation tests.

## Stage Five - Determinism
We implement a few different predetermined scenes we can switch between to test, tiny loop (minimal puzzle type prototype), small map (house in forest), medium (hotel on island) and large map (City Block). We remember the one last selected.
They all have mostly flat or wavy landscapes, except the city block is just flat concrete. The models have no complex textures or any lighting yet, just basic global illumination. The models are simple and mostly serve as placeholders, and have no hitdetection yet.

## Stage Six - Affect types testing
Now interference with clicks have different effects. Now we simulate different degrees and types of affect we impose on entities like NPCs to test their response

## Stage Seven - Optimization
Another optimization pass. Push the sim to its limits.
Look into coarse-grained parallelism and other strategies to utilize multi-cores without creating a debugging nightmare.
Monitor and report.



## Final Stages
Implement simulation with the 3D layer of existing game engine. Probably want to test several to see how each one runs. Unreal, Unity, Godot, and three.js

The first iteration will be a very simplified version; very abstract objects, entities and NPCs based in the alien experimentation/prototyping dimension.

### Editor
Make level editor to create and test different puzzle levels, to solve abstract problems