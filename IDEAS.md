Ideas to draw inspiration from.

# Animals vs Humans
In physical form animals will generally respond more by your presence than NPCs, NPCs are mostly busy with their life, like in real life. Except when  the NPC is a security guard and you are in their space.
But animals will respond often when you're near, most often by running away, depending on their kind, but a bear will more likely attack you or chase you. When in etherial form animals might respond to your presence, especially birds will flock away.

# Crow
A crow could just sit there near the start and when you pass it by it will be scared off and not return for the whole loop. This can hide a sneaky method very well; if you decide to walk the other way at the start and go around it, the crow will actually do it's normal routine of stealing a thing and dropping it somewhere, for you to later pick up, something that was impossible otherwise (or would require an entirely different solution)



# Achievements
Using different solutions to achieve something will give you certain achievement badges, but only after you completed the level, this way you don't get spoiled on every little mechanic you used immediately.
For example if I pickup whatever that crow dropped, but it's not used to achieve the solution, then the achievement will not be there. The achievement for the crow thing would be something like "Don't Scarecrow".
We could generate a lot of achievements through simulations of solutions.


# Feedback Generator
We generate and export a complete graph of generated entities that we can feed back into an LLM to analyse which things don't make sense and need to be changed or removed, and what's missing and needs to be added.
And generates a comprehensive list of new activities/statuses/entities etc that should be added or changed in the configs and code of the sim if they didnt already exist or existing interfaces can be expanded with it.
This will be limited and curated for smaller levels where a lot of activities etc arent even possible.

Some Examples:
- Homemaker goes to work; homemaker would never go to work! But would generally do shopping and do things around the house; cleaning, doing dishes, mowing lawn.
  - Mowing lawn becomes new activity; new location type is added: lawn
  - Shopping is new activity; shopping bag becomes new object; carrying becomes new status type.
  - Cleaning is new activity;
- Car goes in a loop? Who owns the car? who is driving it? where is it parked? Is car taxi-driver?
  - Car owner is new object property
  - Car currentdriver becomes car property
  - Parkinglot becomes new location type (do animals come there? which ones etc) do people gallavant around parking lots? sometimes maybe.
  - Taxidriver becomes new possible job.
These should be some clear examples of what is meant by "Feedback Generator"


# The Stranded Time Guardian
A time guardian is stranded and has been looping the same night for years. They have left a logbook of what they saw and tried, which the player can find and learn from.


# The First Loop in the Cabin
- The first loop has to be played in full, so you explore first. Ending a loop yourself unlocks after that (the tutorials allow it). 12 minutes may be too long.
- Suggestion (Claude's): the uncle's experiment is what ends that first loop.

# Echoes
- Slightly transparent, with a soft glow from the collar, a different colour per loop. Only you see that light; it doesn't affect the world.
- Suggestion (Claude's): the glow also shows on a borrowed body.
- As little UI as possible. Maybe a quick timeline overview on the wrist.

# Seeing a Conflict Before It Becomes a Rift
- No permanent bubble around Echoes, only when you're about to interfere. Walking in front of an Echo is not interfering.
- When you put something on an Echo's path, a focus view fades the world and highlights that Echo, even far away, with its whole path and bubble. A few blinks, then it stays highlighted.
- Around the spot, a small radius shows a 1-2 s replay of the Echo passing there as it first did.
- Suggestions (Claude's): loop that replay while the conflict lasts, fade the obstacle inside it, show only the first conflict, and blink an object an Echo needs later.
