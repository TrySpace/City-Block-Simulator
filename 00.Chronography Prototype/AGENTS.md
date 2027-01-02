# AGENTS.md
Entry point and index for anyone (human or agent) developing this project.

## The project
City Block Simulator: a stealth puzzle game in which an ethereal time-guardian loops a stretch of time, possesses bodies and things, and changes a predetermined world without causing paradoxes. The work now is the first step, the Chronography Prototype: a looping simulation to find out what is fun to play.

Scope: we are not building a huge simulation now; that is far in the future. The goal is a prototype with some interesting puzzles, then a final level in the real world if there is time.

Priority now: a playable tutorial section.

## Prototype (this folder)
- [PLAN 0.md](PLAN%200.md): what each stage does.
- [IMPLEMENTATION.md](IMPLEMENTATION.md): how it is built, decisions, status and measurements.
- [QUESTIONS.md](QUESTIONS.md): open questions.
- [stack/CPP.md](stack/CPP.md): language and determinism rules.
- [stack/LIBRARIES.md](stack/LIBRARIES.md): libraries, build and run commands.
- [README.md](README.md): premise of the prototype.

## Design documents
- [../README.md](../README.md): the game and its phases.
- [../MECHANICS.md](../MECHANICS.md): possession, time loops, bubbles, chronography.
- [../SIMULATOR.md](../SIMULATOR.md): simulator, Echo replays, conflicts between you and your Echoes.
- [../ARCHITECTURE.md](../ARCHITECTURE.md): core components and what gets recorded.
- [../NPCs.md](../NPCs.md): NPC data, scheduler, state and profile.
- [../CONSEQUENCES.md](../CONSEQUENCES.md): how NPCs and the environment react to interference.
- [../LORE.md](../LORE.md): background story.
- [../TERMINOLOGY.md](../TERMINOLOGY.md): the words used in this project; use them.
- [../ROADMAP.md](../ROADMAP.md): order and focus of the work toward the prototype.

## Game mechanics (separate repository)
`docs/Game-Mechanics` at the root of `orders-of-magnitude` is its own git repository.
- [city-block-sim.md](../../../docs/Game-Mechanics/city-block-sim.md): the large-scale city block simulation (long term).
- [time-loop.md](../../../docs/Game-Mechanics/time-loop.md): time bubbles, re-dos and paradox prevention.

## Other folders
- [../01.Haunted Cabin Simulator/README.md](../01.Haunted%20Cabin%20Simulator/README.md): the next phase.

## Working rules
- Before handing over a new viewer build, raise `VERSION` in `sim/CMakeLists.txt` (scheme in `IMPLEMENTATION.md`), so the previous build is kept.
- For every fifth version (0.55, 0.60, ...), run `sim\stress.ps1`, the full run of about 19 minutes. Before starting it, tell the user that it is about to run and how long it takes, so they can keep the PC free: start on their go, or 10 minutes after the notice without an answer; meanwhile do only light work, run nothing else heavy during it, and say when it finishes. The full run measures the same sizes every time (1,000, 2,000, 3,000, 5,000, 10,000, mostly headless), also past the 33 ms budget, with a time cap per test recorded as over the limit; for every other build handed over, `sim\stress.ps1 -Short` (the big bomb and the headless numbers at 1,000). Run the full one early only if the short one is clearly slower. Both add the results for that version to `BENCHMARKS.md`; unmeasured numbers stay gaps, never repeated. Correctness (the same loop replaying exactly) is checked by the tests, headless at full speed, in every build. The target is 1,000 entities; larger sizes only show whether the sim still holds. If a size buckles, lower the script's `-Sizes` (open ground) or `-MapSizes` (obstacle course) default to what holds, tell the user, and carry on.
- `sim\report.ps1` draws every run (`benchmarks/report.html`). With every build that moves the numbers, add a bookmark to `benchmarks/bookmarks.js` saying what changed and what kind of change it was (optimization, refactoring, architecture, new feature, heavier map, changed benchmark, noise), marked `likely` if the cause is not certain.
- When the same inputs can give a different result than before, raise `kRulesVersion` in `sim/core/include/sim/simulation.h`, so old saves are refused and not replayed wrongly.
- Commit each build when it is finished, one commit per build, named after the version and what changed (`v0.12: add random map generator and multi-floor buildings`). Push each commit to the current branch once it is made (the owner's standing rule, 2027-01-02). Fetch first and never force-push; the owner pushes here too, so if origin has diverged beyond a clean fast-forward or rebase, stop and say so. The repository is public: before pushing, check the commits hold no secrets, personal details or local paths. Leave anything in the working tree that is not part of the build, and keep `builds/` and local settings out of git.
- The user makes the high-level decisions. Ask, with a recommendation.
- Change `PLAN 0.md` only when a stage's details change; don't add sections to it. Implementation details go in `IMPLEMENTATION.md`, questions in `QUESTIONS.md`.
- When a question in `QUESTIONS.md` is answered, move it out and record the answer in the document it belongs to.
- Add newly established terms to `../TERMINOLOGY.md`.
- Keep the simulation core free of UI, graphics and engine dependencies.
- Record new data types, enums and their byte sizes in `IMPLEMENTATION.md` with each change.
- Put new stack or environment specifics in `stack/` and link them here.
- Leave the existing render files alone.
