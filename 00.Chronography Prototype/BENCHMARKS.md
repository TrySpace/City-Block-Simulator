# Stress benchmark
One entry per build, newest last, from `sim/stress.ps1` (which says what is run and what buckling means).

## 0.9, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000: worst tick 1.77 ms (budget 33.3), worst skip 3 ms, mismatches 0, holds
core 10000: worst tick 19.03 ms (budget 33.3), worst skip 35 ms, mismatches 0, holds
viewer 1000: average frame 2.03 ms, 99th percentile 3.93 ms, worst 66.52 ms, holds
viewer 10000: average frame 12.65 ms, 99th percentile 20.87 ms, worst 37.36 ms, holds
```

## 0.10, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000: worst tick 1.80 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000: worst tick 21.02 ms (budget 33.3), worst skip 37 ms, mismatches 0, holds
viewer 1000: average frame 1.75 ms, 99th percentile 3.86 ms, worst 66.4 ms, holds
viewer 10000: average frame 12.34 ms, 99th percentile 18.99 ms, worst 23.46 ms, holds
```

## 0.11, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 8 ms, worst tick 2.35 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 46 ms, worst tick 19.38 ms (budget 33.3), worst skip 37 ms, mismatches 0, holds
core 1000, Obstacle course: build 982 ms, worst tick 10.35 ms (budget 33.3), worst skip 22 ms, mismatches 0, holds
core 3000, Obstacle course: build 1952 ms, worst tick 26.32 ms (budget 33.3), worst skip 78 ms, mismatches 0, holds
viewer 1000, open ground: average frame 1.72 ms, 99th percentile 3.75 ms, worst 50.06 ms, holds
viewer 10000, open ground: average frame 11.82 ms, 99th percentile 18 ms, worst 48.78 ms, holds
viewer 1000, obstacle course: average frame 3.34 ms, 99th percentile 8.18 ms, worst 66.19 ms, holds
viewer 3000, obstacle course: average frame 7.6 ms, 99th percentile 10.92 ms, worst 47.38 ms, holds
```
