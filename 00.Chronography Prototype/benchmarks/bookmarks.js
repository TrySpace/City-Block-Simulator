// What changed at the points that stand out in the graphs of report.html. Add one with every
// build that moves the numbers. kind: optimization, refactoring, architecture, new feature,
// heavier map, changed benchmark, or noise. likely: true if the cause is not certain.
// aspect and scenario say which graphs show it; leave one out for all of them.
window.BOOKMARKS = [
  { v: "0.11", kind: "architecture", text: "Maps and path finding: the obstacle course starts being measured." },
  { v: "0.12", kind: "new feature", scenario: "random layout", text: "Random layouts and floors with stairs. 3,000 on a random layout is over budget, so sizes were lowered." },
  { v: "0.15", kind: "noise", scenario: "obstacle course", likely: true, text: "A single spike to 39 ms at 2,000, gone the next run. That build changed only selecting." },
  { v: "0.19", kind: "noise", scenario: "random layout", likely: true, text: "A single spike at 1,000, gone the next run. That build added jobs and company names." },
  { v: "0.21", kind: "optimization", text: "Witnesses hang up a little apart, so their ways are no longer all found on one tick. The drop on the obstacle course and random layout (Town square went from 42 to 3 ms)." },
  { v: "0.26", kind: "changed benchmark", aspect: "everything together", text: "The levels, now filled with ground and things, join the run." },
  { v: "0.28", kind: "changed benchmark", aspect: "everything together", text: "Up to three days a loop: 3-day cases added." },
  { v: "0.29", kind: "changed benchmark", aspect: "window", text: "Paths are drawn from the start of the loop: window numbers before and after do not compare. 5,000 and up is over budget, so the window is tried at 2,000." },
  { v: "0.30", kind: "heavier map", text: "Tutorial levels and the cabin join the run." },
  { v: "0.31", kind: "new feature", aspect: "everything together", likely: true, text: "Days that change (rest ends, changes to the plan recorded). A jump on Level C as written here was gone a run later." },
  { v: "0.32", kind: "heavier map", scenario: "cabin", text: "The cabin became a large house of many rooms." },
  { v: "0.33", kind: "changed benchmark", text: "Path finding, cascades and replanning are measured on their own from here." },
  { v: "0.33", kind: "noise", aspect: "everything together", scenario: "open ground", text: "32.9 ms at 10,000 in this run; three reruns gave 20 to 22." },
  { v: "0.35", kind: "optimization", text: "At most 12 ways searched a tick on a map; the rest wait. A blast with 2,000 on a random layout: worst tick 41 ms to 14 ms, the last one gets up about 3 s later." },
  { v: "0.36", kind: "refactoring", text: "Reactions written once and shared; behaviour and records in files of their own. Same results tick for tick." },
  { v: "0.36", kind: "new feature", text: "The cap on paths searched a tick is a world setting (12), and benchmarked over a range." },
  { v: "0.36", kind: "noise", aspect: "route cap", text: "Obstacle course at a cap of 12 shows 33 ms in this run: a single slow tick. Three reruns gave 7 to 8 ms." },
  { v: "0.37", kind: "changed benchmark", aspect: "window", text: "The window runs show only the map now, without the side panels: frame times are lower from here and not comparable with before. The panels are timed in the comparison with headless." },
  { v: "0.37", kind: "new feature", text: "Headless compared with a window, with CPU use and memory." },
  { v: "0.38", kind: "optimization", aspect: "big bomb", text: "Walked detours are kept in the path picture instead of being dashed anew every frame: far shorter frames, less CPU and memory after a big blast." },
  { v: "0.38", kind: "changed drawing", aspect: "window", text: "Faded paths are one picture faded as a whole, so that crossing lines no longer add up over a selection." },
  { v: "0.38", kind: "noise", aspect: "everything together", scenario: "level c", text: "Level C with a crowd shows 39.6 ms in this run: a single slow tick. Three reruns gave 2.7 to 3.0 ms." },
  { v: "0.39", kind: "refactoring", text: "The viewer split into parts by subject. It draws the same pixels as before." },
];
