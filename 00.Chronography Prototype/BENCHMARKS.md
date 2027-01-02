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

## 0.12, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 8 ms, worst tick 1.95 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 44 ms, worst tick 19.44 ms (budget 33.3), worst skip 39 ms, mismatches 0, holds
core 1000, Obstacle course: build 1110 ms, worst tick 12.01 ms (budget 33.3), worst skip 21 ms, mismatches 0, holds
core 3000, Obstacle course: build 2132 ms, worst tick 31.89 ms (budget 33.3), worst skip 82 ms, mismatches 0, holds
core 1000, Random layout: build 1695 ms, worst tick 14.12 ms (budget 33.3), worst skip 25 ms, mismatches 0, holds
core 3000, Random layout: build 3320 ms, worst tick 41.42 ms (budget 33.3), worst skip 84 ms, mismatches 0, BUCKLES
viewer 1000, open ground: average frame 1.78 ms, 99th percentile 3.63 ms, worst 49.78 ms, holds
viewer 10000, open ground: average frame 11.92 ms, 99th percentile 20 ms, worst 47.83 ms, holds
viewer 1000, obstacle course: average frame 3.2 ms, 99th percentile 7.85 ms, worst 49.6 ms, holds
viewer 1000, random layout: average frame 4.06 ms, 99th percentile 8.22 ms, worst 50.62 ms, holds
viewer 3000, obstacle course: average frame 7.84 ms, 99th percentile 11.92 ms, worst 47.38 ms, holds
viewer 3000, random layout: average frame 9.89 ms, 99th percentile 14.31 ms, worst 76.47 ms, holds
```

The random layout buckles at 3,000, so the script's sizes for maps are now 1,000 and 2,000. At 2,000 (core only): obstacle course worst tick 21.55 ms, random layout 26.55 ms, both hold.

## 0.13, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 10 ms, worst tick 2.06 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 46 ms, worst tick 19.67 ms (budget 33.3), worst skip 41 ms, mismatches 0, holds
core 1000, Obstacle course: build 1111 ms, worst tick 12.10 ms (budget 33.3), worst skip 22 ms, mismatches 0, holds
core 2000, Obstacle course: build 1671 ms, worst tick 21.99 ms (budget 33.3), worst skip 53 ms, mismatches 0, holds
core 1000, Random layout: build 1665 ms, worst tick 14.00 ms (budget 33.3), worst skip 25 ms, mismatches 0, holds
core 2000, Random layout: build 2576 ms, worst tick 27.49 ms (budget 33.3), worst skip 53 ms, mismatches 0, holds
viewer 1000, open ground: average frame 1.86 ms, 99th percentile 3.75 ms, worst 49.64 ms, holds
viewer 10000, open ground: average frame 12.48 ms, 99th percentile 27.21 ms, worst 48.21 ms, holds
viewer 1000, obstacle course: average frame 3.54 ms, 99th percentile 10.44 ms, worst 49.5 ms, holds
viewer 1000, random layout: average frame 5.18 ms, 99th percentile 10.18 ms, worst 47.51 ms, holds
viewer 2000, obstacle course: average frame 6.02 ms, 99th percentile 11.44 ms, worst 48.73 ms, holds
viewer 2000, random layout: average frame 7.68 ms, 99th percentile 19.61 ms, worst 52.5 ms, holds
```

## 0.14, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 7 ms, worst tick 1.81 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 36 ms, worst tick 18.57 ms (budget 33.3), worst skip 40 ms, mismatches 0, holds
core 1000, Obstacle course: build 1117 ms, worst tick 11.70 ms (budget 33.3), worst skip 22 ms, mismatches 0, holds
core 2000, Obstacle course: build 1639 ms, worst tick 21.80 ms (budget 33.3), worst skip 53 ms, mismatches 0, holds
core 1000, Random layout: build 1655 ms, worst tick 14.35 ms (budget 33.3), worst skip 26 ms, mismatches 0, holds
core 2000, Random layout: build 2545 ms, worst tick 25.92 ms (budget 33.3), worst skip 53 ms, mismatches 0, holds
viewer 1000, open ground: average frame 1.68 ms, 99th percentile 3.88 ms, worst 7.09 ms, holds
viewer 10000, open ground: average frame 12.41 ms, 99th percentile 18.36 ms, worst 23.46 ms, holds
viewer 1000, obstacle course: average frame 3.18 ms, 99th percentile 8.27 ms, worst 15.4 ms, holds
viewer 1000, random layout: average frame 4.42 ms, 99th percentile 10.68 ms, worst 25.15 ms, holds
viewer 2000, obstacle course: average frame 5.59 ms, 99th percentile 11.46 ms, worst 29.81 ms, holds
viewer 2000, random layout: average frame 6.98 ms, 99th percentile 11.2 ms, worst 51.75 ms, holds
```

## 0.15, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 8 ms, worst tick 1.78 ms (budget 33.3), worst skip 5 ms, mismatches 0, holds
core 10000, open ground: build 39 ms, worst tick 19.06 ms (budget 33.3), worst skip 40 ms, mismatches 0, holds
core 1000, Obstacle course: build 1185 ms, worst tick 11.85 ms (budget 33.3), worst skip 22 ms, mismatches 0, holds
core 2000, Obstacle course: build 1735 ms, worst tick 39.22 ms (budget 33.3), worst skip 76 ms, mismatches 0, BUCKLES
core 1000, Random layout: build 1971 ms, worst tick 13.94 ms (budget 33.3), worst skip 25 ms, mismatches 0, holds
core 2000, Random layout: build 2868 ms, worst tick 32.09 ms (budget 33.3), worst skip 57 ms, mismatches 0, holds
viewer 1000, open ground: average frame 1.89 ms, 99th percentile 3.99 ms, worst 64.82 ms, holds
viewer 10000, open ground: average frame 13.59 ms, 99th percentile 30.63 ms, worst 50.94 ms, holds
viewer 1000, obstacle course: average frame 4.57 ms, 99th percentile 21.73 ms, worst 49.39 ms, holds
viewer 1000, random layout: average frame 4.37 ms, 99th percentile 9.81 ms, worst 26.09 ms, holds
viewer 2000, obstacle course: average frame 5.72 ms, 99th percentile 8.7 ms, worst 30.17 ms, holds
viewer 2000, random layout: average frame 7.57 ms, 99th percentile 10.06 ms, worst 51.59 ms, holds
```

Note on 0.15: the one BUCKLES above (core 2000, obstacle course, 39 ms) did not come back in three more runs (21, 22, 26 ms); the simulation is unchanged from 0.14.

## 0.16, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 13 ms, worst tick 1.87 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 38 ms, worst tick 19.55 ms (budget 33.3), worst skip 40 ms, mismatches 0, holds
core 1000, Obstacle course: build 1132 ms, worst tick 12.20 ms (budget 33.3), worst skip 22 ms, mismatches 0, holds
core 2000, Obstacle course: build 1752 ms, worst tick 22.21 ms (budget 33.3), worst skip 55 ms, mismatches 0, holds
core 1000, Random layout: build 1718 ms, worst tick 14.52 ms (budget 33.3), worst skip 27 ms, mismatches 0, holds
core 2000, Random layout: build 2541 ms, worst tick 25.64 ms (budget 33.3), worst skip 54 ms, mismatches 0, holds
viewer 1000, open ground: average frame 2.18 ms, 99th percentile 4.62 ms, worst 83.21 ms, holds
viewer 10000, open ground: average frame 13.04 ms, 99th percentile 20.54 ms, worst 48.67 ms, holds
viewer 1000, obstacle course: average frame 4.54 ms, 99th percentile 10.56 ms, worst 48.64 ms, holds
viewer 1000, random layout: average frame 4.55 ms, 99th percentile 12.49 ms, worst 31.39 ms, holds
viewer 2000, obstacle course: average frame 6.17 ms, 99th percentile 14.6 ms, worst 34.25 ms, holds
viewer 2000, random layout: average frame 7.61 ms, 99th percentile 16.53 ms, worst 50.63 ms, holds
```

## 0.17, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 7 ms, worst tick 1.90 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 39 ms, worst tick 19.63 ms (budget 33.3), worst skip 43 ms, mismatches 0, holds
core 1000, Obstacle course: build 1141 ms, worst tick 12.11 ms (budget 33.3), worst skip 23 ms, mismatches 0, holds
core 2000, Obstacle course: build 1703 ms, worst tick 22.07 ms (budget 33.3), worst skip 53 ms, mismatches 0, holds
core 1000, Random layout: build 1700 ms, worst tick 17.54 ms (budget 33.3), worst skip 30 ms, mismatches 0, holds
core 2000, Random layout: build 2716 ms, worst tick 26.72 ms (budget 33.3), worst skip 64 ms, mismatches 0, holds
viewer 1000, open ground: average frame 1.78 ms, 99th percentile 3.81 ms, worst 33.05 ms, holds
viewer 10000, open ground: average frame 13.06 ms, 99th percentile 24.08 ms, worst 48.82 ms, holds
viewer 1000, obstacle course: average frame 3.8 ms, 99th percentile 7.33 ms, worst 47.82 ms, holds
viewer 1000, random layout: average frame 4.76 ms, 99th percentile 8.59 ms, worst 45.06 ms, holds
viewer 2000, obstacle course: average frame 6.32 ms, 99th percentile 11.48 ms, worst 44.76 ms, holds
viewer 2000, random layout: average frame 7.84 ms, 99th percentile 12.28 ms, worst 56.69 ms, holds
```

## 0.18, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 7 ms, worst tick 1.83 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 37 ms, worst tick 19.67 ms (budget 33.3), worst skip 44 ms, mismatches 0, holds
core 1000, Obstacle course: build 1137 ms, worst tick 11.82 ms (budget 33.3), worst skip 22 ms, mismatches 0, holds
core 2000, Obstacle course: build 1662 ms, worst tick 21.47 ms (budget 33.3), worst skip 52 ms, mismatches 0, holds
core 1000, Random layout: build 1640 ms, worst tick 14.77 ms (budget 33.3), worst skip 25 ms, mismatches 0, holds
core 2000, Random layout: build 2580 ms, worst tick 37.14 ms (budget 33.3), worst skip 61 ms, mismatches 0, BUCKLES
viewer 1000, open ground: average frame 1.87 ms, 99th percentile 4.2 ms, worst 6.11 ms, holds
viewer 10000, open ground: average frame 13.83 ms, 99th percentile 29.05 ms, worst 95 ms, holds
viewer 1000, obstacle course: average frame 3.24 ms, 99th percentile 6.93 ms, worst 33.03 ms, holds
viewer 1000, random layout: average frame 6.13 ms, 99th percentile 20.52 ms, worst 49.41 ms, holds
viewer 2000, obstacle course: average frame 6.27 ms, 99th percentile 14.95 ms, worst 49.16 ms, holds
viewer 2000, random layout: average frame 7.53 ms, 99th percentile 13.76 ms, worst 73.66 ms, holds
```

## 0.18, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 7 ms, worst tick 1.93 ms (budget 33.3), worst skip 7 ms, mismatches 0, holds
core 10000, open ground: build 64 ms, worst tick 20.73 ms (budget 33.3), worst skip 41 ms, mismatches 0, holds
core 1000, Obstacle course: build 1141 ms, worst tick 12.74 ms (budget 33.3), worst skip 22 ms, mismatches 0, holds
core 2000, Obstacle course: build 1678 ms, worst tick 22.84 ms (budget 33.3), worst skip 55 ms, mismatches 0, holds
core 1000, Random layout: build 1687 ms, worst tick 13.79 ms (budget 33.3), worst skip 25 ms, mismatches 0, holds
core 2000, Random layout: build 2608 ms, worst tick 29.73 ms (budget 33.3), worst skip 55 ms, mismatches 0, holds
viewer 1000, open ground: average frame 2.15 ms, 99th percentile 3.95 ms, worst 49.72 ms, holds
viewer 10000, open ground: average frame 14.02 ms, 99th percentile 27.5 ms, worst 35.1 ms, holds
viewer 1000, obstacle course: average frame 3.63 ms, 99th percentile 6.38 ms, worst 16.04 ms, holds
viewer 1000, random layout: average frame 4.42 ms, 99th percentile 6.68 ms, worst 29.55 ms, holds
viewer 2000, obstacle course: average frame 6.08 ms, 99th percentile 10.65 ms, worst 31.81 ms, holds
viewer 2000, random layout: average frame 8.29 ms, 99th percentile 16.53 ms, worst 64.8 ms, holds
```

## 0.19, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 8 ms, worst tick 2.23 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 38 ms, worst tick 18.70 ms (budget 33.3), worst skip 40 ms, mismatches 0, holds
core 1000, Obstacle course: build 1140 ms, worst tick 12.21 ms (budget 33.3), worst skip 23 ms, mismatches 0, holds
core 2000, Obstacle course: build 1719 ms, worst tick 21.99 ms (budget 33.3), worst skip 52 ms, mismatches 0, holds
core 1000, Random layout: build 1645 ms, worst tick 27.89 ms (budget 33.3), worst skip 26 ms, mismatches 0, holds
core 2000, Random layout: build 2583 ms, worst tick 28.23 ms (budget 33.3), worst skip 53 ms, mismatches 0, holds
viewer 1000, open ground: average frame 2.19 ms, 99th percentile 4.93 ms, worst 6.38 ms, holds
viewer 10000, open ground: average frame 13.13 ms, 99th percentile 25.15 ms, worst 31.07 ms, holds
viewer 1000, obstacle course: average frame 3.34 ms, 99th percentile 11.03 ms, worst 15.44 ms, holds
viewer 1000, random layout: average frame 4.41 ms, 99th percentile 10.16 ms, worst 28.39 ms, holds
viewer 2000, obstacle course: average frame 5.65 ms, 99th percentile 9.99 ms, worst 29.38 ms, holds
viewer 2000, random layout: average frame 7.94 ms, 99th percentile 18.31 ms, worst 74.93 ms, holds
```

## 0.20, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 8 ms, worst tick 1.81 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 40 ms, worst tick 19.79 ms (budget 33.3), worst skip 43 ms, mismatches 0, holds
core 1000, Obstacle course: build 1376 ms, worst tick 12.96 ms (budget 33.3), worst skip 25 ms, mismatches 0, holds
core 2000, Obstacle course: build 1820 ms, worst tick 24.81 ms (budget 33.3), worst skip 52 ms, mismatches 0, holds
core 1000, Random layout: build 1669 ms, worst tick 13.90 ms (budget 33.3), worst skip 26 ms, mismatches 0, holds
core 2000, Random layout: build 2559 ms, worst tick 25.78 ms (budget 33.3), worst skip 53 ms, mismatches 0, holds
viewer 1000, open ground: average frame 1.83 ms, 99th percentile 3.71 ms, worst 5.43 ms, holds
viewer 10000, open ground: average frame 14.3 ms, 99th percentile 30.51 ms, worst 40.69 ms, holds
viewer 1000, obstacle course: average frame 3.76 ms, 99th percentile 7.8 ms, worst 26.84 ms, holds
viewer 1000, random layout: average frame 4.72 ms, 99th percentile 7.6 ms, worst 32.72 ms, holds
viewer 2000, obstacle course: average frame 6.04 ms, 99th percentile 9.35 ms, worst 36.36 ms, holds
viewer 2000, random layout: average frame 7.87 ms, 99th percentile 14.47 ms, worst 52.66 ms, holds
```

## 0.21, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 9 ms, worst tick 1.99 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 39 ms, worst tick 22.77 ms (budget 33.3), worst skip 41 ms, mismatches 0, holds
core 1000, Obstacle course: build 1181 ms, worst tick 2.99 ms (budget 33.3), worst skip 23 ms, mismatches 0, holds
core 2000, Obstacle course: build 1756 ms, worst tick 6.39 ms (budget 33.3), worst skip 55 ms, mismatches 0, holds
core 1000, Random layout: build 1814 ms, worst tick 3.59 ms (budget 33.3), worst skip 25 ms, mismatches 0, holds
core 2000, Random layout: build 2784 ms, worst tick 7.42 ms (budget 33.3), worst skip 57 ms, mismatches 0, holds
viewer 1000, open ground: average frame 2.08 ms, 99th percentile 4.45 ms, worst 48.7 ms, holds
viewer 10000, open ground: average frame 15.3 ms, 99th percentile 30.7 ms, worst 63.25 ms, holds
viewer 1000, obstacle course: average frame 3.84 ms, 99th percentile 6.09 ms, worst 9.54 ms, holds
viewer 1000, random layout: average frame 5.24 ms, 99th percentile 10.31 ms, worst 17.97 ms, holds
viewer 2000, obstacle course: average frame 6.49 ms, 99th percentile 13.94 ms, worst 24.88 ms, holds
viewer 2000, random layout: average frame 7.88 ms, 99th percentile 13.13 ms, worst 14.94 ms, holds
```

## 0.22, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 7 ms, worst tick 1.93 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 38 ms, worst tick 19.19 ms (budget 33.3), worst skip 39 ms, mismatches 0, holds
core 1000, Obstacle course: build 1127 ms, worst tick 2.97 ms (budget 33.3), worst skip 22 ms, mismatches 0, holds
core 2000, Obstacle course: build 1639 ms, worst tick 6.12 ms (budget 33.3), worst skip 52 ms, mismatches 0, holds
core 1000, Random layout: build 1650 ms, worst tick 3.58 ms (budget 33.3), worst skip 25 ms, mismatches 0, holds
core 2000, Random layout: build 2525 ms, worst tick 7.64 ms (budget 33.3), worst skip 54 ms, mismatches 0, holds
viewer 1000, open ground: average frame 2.2 ms, 99th percentile 6.42 ms, worst 49.78 ms, holds
viewer 10000, open ground: average frame 12.81 ms, 99th percentile 18.59 ms, worst 22.41 ms, holds
viewer 1000, obstacle course: average frame 3.86 ms, 99th percentile 6.86 ms, worst 7.69 ms, holds
viewer 1000, random layout: average frame 4.42 ms, 99th percentile 6.68 ms, worst 7.81 ms, holds
viewer 2000, obstacle course: average frame 6.06 ms, 99th percentile 9.48 ms, worst 10.73 ms, holds
viewer 2000, random layout: average frame 7.59 ms, 99th percentile 11.04 ms, worst 13.52 ms, holds
```

## 0.23, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 7 ms, worst tick 1.81 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 37 ms, worst tick 19.19 ms (budget 33.3), worst skip 39 ms, mismatches 0, holds
core 1000, Obstacle course: build 1102 ms, worst tick 2.99 ms (budget 33.3), worst skip 22 ms, mismatches 0, holds
core 2000, Obstacle course: build 1631 ms, worst tick 6.23 ms (budget 33.3), worst skip 52 ms, mismatches 0, holds
core 1000, Random layout: build 1692 ms, worst tick 3.63 ms (budget 33.3), worst skip 25 ms, mismatches 0, holds
core 2000, Random layout: build 2520 ms, worst tick 7.26 ms (budget 33.3), worst skip 53 ms, mismatches 0, holds
viewer 1000, open ground: average frame 1.46 ms, 99th percentile 2.63 ms, worst 4.9 ms, holds
viewer 10000, open ground: average frame 13.01 ms, 99th percentile 20.62 ms, worst 41.23 ms, holds
viewer 1000, obstacle course: average frame 3.3 ms, 99th percentile 9.39 ms, worst 12.87 ms, holds
viewer 1000, random layout: average frame 4.08 ms, 99th percentile 10.66 ms, worst 13.15 ms, holds
viewer 2000, obstacle course: average frame 5.46 ms, 99th percentile 10.9 ms, worst 13.77 ms, holds
viewer 2000, random layout: average frame 7.01 ms, 99th percentile 11.17 ms, worst 15.56 ms, holds
```

## 0.24, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 8 ms, worst tick 2.17 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 38 ms, worst tick 20.15 ms (budget 33.3), worst skip 41 ms, mismatches 0, holds
core 1000, Obstacle course: build 1135 ms, worst tick 3.01 ms (budget 33.3), worst skip 22 ms, mismatches 0, holds
core 2000, Obstacle course: build 1672 ms, worst tick 6.21 ms (budget 33.3), worst skip 53 ms, mismatches 0, holds
core 1000, Random layout: build 1679 ms, worst tick 3.58 ms (budget 33.3), worst skip 26 ms, mismatches 0, holds
core 2000, Random layout: build 2763 ms, worst tick 8.13 ms (budget 33.3), worst skip 55 ms, mismatches 0, holds
viewer 1000, open ground: average frame 2.19 ms, 99th percentile 5.06 ms, worst 48.61 ms, holds
viewer 10000, open ground: average frame 13.74 ms, 99th percentile 21.97 ms, worst 38.32 ms, holds
viewer 1000, obstacle course: average frame 4.01 ms, 99th percentile 7.45 ms, worst 25.49 ms, holds
viewer 1000, random layout: average frame 4.74 ms, 99th percentile 7.95 ms, worst 10.69 ms, holds
viewer 2000, obstacle course: average frame 6.28 ms, 99th percentile 9.72 ms, worst 10.38 ms, holds
viewer 2000, random layout: average frame 8.3 ms, 99th percentile 16.82 ms, worst 34.47 ms, holds
```

## 0.25, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 8 ms, worst tick 1.77 ms (budget 33.3), worst skip 4 ms, mismatches 0, holds
core 10000, open ground: build 39 ms, worst tick 19.04 ms (budget 33.3), worst skip 39 ms, mismatches 0, holds
core 1000, Obstacle course: build 1116 ms, worst tick 3.17 ms (budget 33.3), worst skip 22 ms, mismatches 0, holds
core 2000, Obstacle course: build 1633 ms, worst tick 6.05 ms (budget 33.3), worst skip 53 ms, mismatches 0, holds
core 1000, Random layout: build 1695 ms, worst tick 4.11 ms (budget 33.3), worst skip 25 ms, mismatches 0, holds
core 2000, Random layout: build 2884 ms, worst tick 7.43 ms (budget 33.3), worst skip 53 ms, mismatches 0, holds
viewer 1000, open ground: average frame 1.7 ms, 99th percentile 3.89 ms, worst 5.25 ms, holds
viewer 10000, open ground: average frame 12.92 ms, 99th percentile 20.83 ms, worst 37.63 ms, holds
viewer 1000, obstacle course: average frame 3.37 ms, 99th percentile 8.47 ms, worst 10.89 ms, holds
viewer 1000, random layout: average frame 4.02 ms, 99th percentile 9.08 ms, worst 12.38 ms, holds
viewer 2000, obstacle course: average frame 5.48 ms, 99th percentile 9.43 ms, worst 14.12 ms, holds
viewer 2000, random layout: average frame 6.94 ms, 99th percentile 12.27 ms, worst 16.23 ms, holds
```

## 0.26, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 5 ms, worst tick 1.81 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 39 ms, worst tick 21.30 ms (budget 33.3), worst skip 41 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1109 ms, worst tick 2.95 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1656 ms, worst tick 5.99 ms (budget 33.3), worst skip 53 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1674 ms, worst tick 3.58 ms (budget 33.3), worst skip 25 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2632 ms, worst tick 7.32 ms (budget 33.3), worst skip 54 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 97 ms, worst tick 1.97 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 113 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 97 ms, worst tick 0.78 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 364 ms, worst tick 3.94 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 411 ms, worst tick 4.77 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 409 ms, worst tick 4.52 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 700 ms, worst tick 8.06 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 811 ms, worst tick 5.63 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 831 ms, worst tick 7.88 ms (budget 33.3), worst skip 19 ms, mismatches 0, skip = play yes, holds
viewer 1000, open ground: average frame 1.56 ms, 99th percentile 2.98 ms, worst 4.22 ms, holds
viewer 10000, open ground: average frame 14.72 ms, 99th percentile 28.29 ms, worst 41.66 ms, holds
viewer 1000, obstacle course: average frame 4.01 ms, 99th percentile 6.42 ms, worst 7.13 ms, holds
viewer 1000, random layout: average frame 4.73 ms, 99th percentile 7.52 ms, worst 9.36 ms, holds
viewer 2000, obstacle course: average frame 6.53 ms, 99th percentile 9.79 ms, worst 11.51 ms, holds
viewer 2000, random layout: average frame 8.2 ms, 99th percentile 12.74 ms, worst 15.95 ms, holds
viewer as written, level A: average frame 0.88 ms, 99th percentile 1.31 ms, worst 1.85 ms, holds
viewer as written, level B: average frame 0.87 ms, 99th percentile 1.41 ms, worst 1.87 ms, holds
viewer as written, level C: average frame 0.88 ms, 99th percentile 1.4 ms, worst 1.75 ms, holds
```

## 0.27, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 5 ms, worst tick 1.93 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 39 ms, worst tick 19.35 ms (budget 33.3), worst skip 39 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1117 ms, worst tick 3.69 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1647 ms, worst tick 6.47 ms (budget 33.3), worst skip 53 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1654 ms, worst tick 3.82 ms (budget 33.3), worst skip 25 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2546 ms, worst tick 7.40 ms (budget 33.3), worst skip 55 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 99 ms, worst tick 1.95 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 110 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 95 ms, worst tick 0.82 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 366 ms, worst tick 4.00 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 417 ms, worst tick 4.55 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 412 ms, worst tick 4.40 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 697 ms, worst tick 7.98 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 786 ms, worst tick 5.60 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 839 ms, worst tick 7.92 ms (budget 33.3), worst skip 19 ms, mismatches 0, skip = play yes, holds
viewer 1000, open ground: average frame 1.71 ms, 99th percentile 3.96 ms, worst 7.02 ms, holds
viewer 10000, open ground: average frame 12.04 ms, 99th percentile 16.87 ms, worst 19.41 ms, holds
viewer 1000, obstacle course: average frame 2.24 ms, 99th percentile 5.06 ms, worst 6.76 ms, holds
viewer 1000, random layout: average frame 2.83 ms, 99th percentile 5.4 ms, worst 6.59 ms, holds
viewer 2000, obstacle course: average frame 3.58 ms, 99th percentile 5.71 ms, worst 6.79 ms, holds
viewer 2000, random layout: average frame 4.47 ms, 99th percentile 13.65 ms, worst 14.98 ms, holds
viewer as written, level A: average frame 0.95 ms, 99th percentile 2.27 ms, worst 2.85 ms, holds
viewer as written, level B: average frame 0.96 ms, 99th percentile 2.21 ms, worst 4.83 ms, holds
viewer as written, level C: average frame 0.96 ms, 99th percentile 2.26 ms, worst 3.42 ms, holds
```

## 0.28, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 6 ms, worst tick 1.89 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 38 ms, worst tick 19.55 ms (budget 33.3), worst skip 43 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1121 ms, worst tick 3.09 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1660 ms, worst tick 6.08 ms (budget 33.3), worst skip 52 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1633 ms, worst tick 3.67 ms (budget 33.3), worst skip 25 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2540 ms, worst tick 7.23 ms (budget 33.3), worst skip 55 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 100 ms, worst tick 1.95 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 111 ms, worst tick 0.34 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 96 ms, worst tick 0.80 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 376 ms, worst tick 3.96 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 417 ms, worst tick 4.54 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 408 ms, worst tick 4.42 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 707 ms, worst tick 8.07 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 787 ms, worst tick 5.67 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 843 ms, worst tick 7.46 ms (budget 33.3), worst skip 18 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 252 ms, worst tick 2.02 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 299 ms, worst tick 0.35 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 247 ms, worst tick 0.78 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1021 ms, worst tick 4.06 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1144 ms, worst tick 4.55 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1190 ms, worst tick 4.39 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 1994 ms, worst tick 8.03 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2277 ms, worst tick 6.79 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2445 ms, worst tick 8.14 ms (budget 33.3), worst skip 18 ms, mismatches 0, skip = play yes, holds
viewer 1000, open ground: average frame 1.67 ms, 99th percentile 3.54 ms, worst 6.7 ms, holds
viewer 10000, open ground: average frame 12.36 ms, 99th percentile 17.63 ms, worst 19.47 ms, holds
viewer 1000, obstacle course: average frame 2.22 ms, 99th percentile 5.13 ms, worst 7.76 ms, holds
viewer 1000, random layout: average frame 2.68 ms, 99th percentile 4.99 ms, worst 7.7 ms, holds
viewer 2000, obstacle course: average frame 3.65 ms, 99th percentile 6.13 ms, worst 7.77 ms, holds
viewer 2000, random layout: average frame 4.41 ms, 99th percentile 7.52 ms, worst 9.58 ms, holds
viewer as written, level A: average frame 0.92 ms, 99th percentile 3.44 ms, worst 4.13 ms, holds
viewer as written, level B: average frame 0.92 ms, 99th percentile 2.1 ms, worst 3.32 ms, holds
viewer as written, level C: average frame 0.85 ms, 99th percentile 2.53 ms, worst 4.32 ms, holds
```

## 0.29, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.82 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 38 ms, worst tick 19.65 ms (budget 33.3), worst skip 53 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1097 ms, worst tick 3.01 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1646 ms, worst tick 6.09 ms (budget 33.3), worst skip 54 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1627 ms, worst tick 3.72 ms (budget 33.3), worst skip 26 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2527 ms, worst tick 7.31 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 93 ms, worst tick 1.98 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 109 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 95 ms, worst tick 0.81 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 364 ms, worst tick 4.20 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 399 ms, worst tick 4.74 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 407 ms, worst tick 4.40 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 686 ms, worst tick 8.23 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 788 ms, worst tick 6.41 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 830 ms, worst tick 7.55 ms (budget 33.3), worst skip 20 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 248 ms, worst tick 1.96 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 298 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 247 ms, worst tick 0.84 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1011 ms, worst tick 4.06 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1139 ms, worst tick 4.58 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1166 ms, worst tick 4.38 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 1958 ms, worst tick 8.29 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2243 ms, worst tick 6.02 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2435 ms, worst tick 7.40 ms (budget 33.3), worst skip 20 ms, mismatches 0, skip = play yes, holds
viewer 1000, open ground: average frame 2.97 ms, 99th percentile 5.45 ms, worst 6.28 ms, holds
viewer 10000, open ground: average frame 23.23 ms, 99th percentile 65.12 ms, worst 72.95 ms, BUCKLES
viewer 1000, obstacle course: average frame 3.25 ms, 99th percentile 6.76 ms, worst 14.3 ms, holds
viewer 1000, random layout: average frame 3.92 ms, 99th percentile 8.87 ms, worst 16.36 ms, holds
viewer 2000, obstacle course: average frame 4.61 ms, 99th percentile 7.57 ms, worst 9.25 ms, holds
viewer 2000, random layout: average frame 5.68 ms, 99th percentile 10.2 ms, worst 11.95 ms, holds
viewer as written, level A: average frame 0.79 ms, 99th percentile 2.35 ms, worst 3.07 ms, holds
viewer as written, level B: average frame 0.95 ms, 99th percentile 2.4 ms, worst 4.06 ms, holds
viewer as written, level C: average frame 1.15 ms, 99th percentile 5.01 ms, worst 11.26 ms, holds
```

## 0.29, 2027-01-01, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.82 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 37 ms, worst tick 23.04 ms (budget 33.3), worst skip 62 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1091 ms, worst tick 3.00 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1906 ms, worst tick 6.24 ms (budget 33.3), worst skip 54 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1611 ms, worst tick 3.61 ms (budget 33.3), worst skip 26 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2753 ms, worst tick 7.31 ms (budget 33.3), worst skip 55 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 98 ms, worst tick 1.95 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 110 ms, worst tick 0.34 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 94 ms, worst tick 0.89 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 359 ms, worst tick 3.97 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 451 ms, worst tick 5.15 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 413 ms, worst tick 4.41 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 685 ms, worst tick 7.88 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 781 ms, worst tick 6.08 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 871 ms, worst tick 7.49 ms (budget 33.3), worst skip 20 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 253 ms, worst tick 2.00 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 301 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 247 ms, worst tick 0.85 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1006 ms, worst tick 4.01 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1149 ms, worst tick 4.51 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1176 ms, worst tick 4.86 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 1982 ms, worst tick 8.14 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2279 ms, worst tick 7.88 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2416 ms, worst tick 7.30 ms (budget 33.3), worst skip 19 ms, mismatches 0, skip = play yes, holds
viewer 1000, open ground: average frame 2.93 ms, 99th percentile 5.48 ms, worst 6.56 ms, holds
viewer 5000, open ground: average frame 11.09 ms, 99th percentile 44.14 ms, worst 56.05 ms, BUCKLES
viewer 1000, obstacle course: average frame 3.28 ms, 99th percentile 9.32 ms, worst 12.61 ms, holds
viewer 1000, random layout: average frame 3.64 ms, 99th percentile 8.27 ms, worst 10.63 ms, holds
viewer 2000, obstacle course: average frame 4.65 ms, 99th percentile 9.45 ms, worst 12.47 ms, holds
viewer 2000, random layout: average frame 5.78 ms, 99th percentile 10.13 ms, worst 13.72 ms, holds
viewer as written, level A: average frame 0.9 ms, 99th percentile 2.49 ms, worst 3.75 ms, holds
viewer as written, level B: average frame 0.73 ms, 99th percentile 1.36 ms, worst 2.35 ms, holds
viewer as written, level C: average frame 0.75 ms, 99th percentile 2 ms, worst 2.88 ms, holds
viewer 2000, open ground: average frame 4.44 ms, 99th percentile 7.58 ms, worst 7.98 ms, holds
```

## 0.30, 2027-01-02, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.83 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 39 ms, worst tick 19.87 ms (budget 33.3), worst skip 54 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1099 ms, worst tick 2.97 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1634 ms, worst tick 6.23 ms (budget 33.3), worst skip 53 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1621 ms, worst tick 3.60 ms (budget 33.3), worst skip 26 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2598 ms, worst tick 8.61 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 98 ms, worst tick 1.96 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 122 ms, worst tick 0.36 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 101 ms, worst tick 0.79 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 90, Cabin in the woods as written: build 104 ms, worst tick 0.46 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 377 ms, worst tick 4.17 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 415 ms, worst tick 5.08 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 468 ms, worst tick 5.33 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 554 ms, worst tick 2.53 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 498 ms, worst tick 2.42 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 536 ms, worst tick 2.45 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 529 ms, worst tick 7.69 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 707 ms, worst tick 8.13 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 814 ms, worst tick 6.48 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 838 ms, worst tick 7.69 ms (budget 33.3), worst skip 21 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1065 ms, worst tick 4.34 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 985 ms, worst tick 4.01 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1054 ms, worst tick 4.94 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 864 ms, worst tick 14.65 ms (budget 33.3), worst skip 18 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 250 ms, worst tick 1.97 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 306 ms, worst tick 0.36 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 254 ms, worst tick 0.80 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.03 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 90, Cabin in the woods as written, 3 days: build 205 ms, worst tick 0.49 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1024 ms, worst tick 4.00 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1172 ms, worst tick 4.71 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1183 ms, worst tick 5.47 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1654 ms, worst tick 2.26 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1430 ms, worst tick 2.24 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1593 ms, worst tick 2.36 ms (budget 33.3), worst skip 4 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1112 ms, worst tick 6.96 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 2046 ms, worst tick 8.56 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2320 ms, worst tick 7.71 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2453 ms, worst tick 7.52 ms (budget 33.3), worst skip 20 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3194 ms, worst tick 4.68 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2750 ms, worst tick 4.20 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3045 ms, worst tick 4.70 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2134 ms, worst tick 14.84 ms (budget 33.3), worst skip 18 ms, mismatches 0, skip = play yes, holds
viewer 1000, open ground: average frame 3.8 ms, 99th percentile 6.28 ms, worst 66.34 ms, holds
viewer 2000, open ground: average frame 5.36 ms, 99th percentile 10.35 ms, worst 12.95 ms, holds
viewer 1000, obstacle course: average frame 3.48 ms, 99th percentile 6.87 ms, worst 7.88 ms, holds
viewer 1000, random layout: average frame 3.77 ms, 99th percentile 6.51 ms, worst 10.54 ms, holds
viewer 2000, obstacle course: average frame 5.08 ms, 99th percentile 8.6 ms, worst 10.34 ms, holds
viewer 2000, random layout: average frame 6.27 ms, 99th percentile 12.04 ms, worst 19.93 ms, holds
viewer as written, level A: average frame 0.84 ms, 99th percentile 3.72 ms, worst 4.64 ms, holds
viewer as written, level B: average frame 0.83 ms, 99th percentile 1.79 ms, worst 3.59 ms, holds
viewer as written, level C: average frame 1.01 ms, 99th percentile 3.35 ms, worst 7.95 ms, holds
viewer as written, level G: average frame 1.12 ms, 99th percentile 1.96 ms, worst 2.97 ms, holds
```

## 0.31, 2027-01-02, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 5 ms, worst tick 1.89 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 37 ms, worst tick 21.31 ms (budget 33.3), worst skip 63 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1121 ms, worst tick 3.03 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1667 ms, worst tick 6.97 ms (budget 33.3), worst skip 60 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1628 ms, worst tick 3.83 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2609 ms, worst tick 7.38 ms (budget 33.3), worst skip 58 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 97 ms, worst tick 1.95 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 111 ms, worst tick 0.71 ms (budget 33.3), worst skip 3 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 101 ms, worst tick 3.54 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 2 ms, worst tick 0.03 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 4 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 90, Cabin in the woods as written: build 112 ms, worst tick 1.04 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 358 ms, worst tick 4.07 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 403 ms, worst tick 4.65 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 406 ms, worst tick 4.48 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 545 ms, worst tick 2.53 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 484 ms, worst tick 2.26 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 544 ms, worst tick 2.91 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 533 ms, worst tick 6.97 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 693 ms, worst tick 8.25 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 783 ms, worst tick 7.18 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 841 ms, worst tick 8.95 ms (budget 33.3), worst skip 21 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1065 ms, worst tick 4.15 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 931 ms, worst tick 3.94 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1027 ms, worst tick 4.70 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 845 ms, worst tick 14.94 ms (budget 33.3), worst skip 20 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 254 ms, worst tick 2.02 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 307 ms, worst tick 1.07 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 250 ms, worst tick 0.80 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.03 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 90, Cabin in the woods as written, 3 days: build 207 ms, worst tick 0.48 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1031 ms, worst tick 4.10 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1187 ms, worst tick 4.55 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1175 ms, worst tick 4.47 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1598 ms, worst tick 2.19 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1422 ms, worst tick 2.09 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1546 ms, worst tick 2.33 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1110 ms, worst tick 6.97 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 2070 ms, worst tick 10.31 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2291 ms, worst tick 6.57 ms (budget 33.3), worst skip 29 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2415 ms, worst tick 7.47 ms (budget 33.3), worst skip 29 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3053 ms, worst tick 4.13 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2752 ms, worst tick 4.04 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3079 ms, worst tick 5.04 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2030 ms, worst tick 14.27 ms (budget 33.3), worst skip 20 ms, mismatches 0, skip = play yes, holds
viewer 1000, open ground: average frame 3.05 ms, 99th percentile 5.61 ms, worst 10.86 ms, holds
viewer 2000, open ground: average frame 5.02 ms, 99th percentile 8.75 ms, worst 9.73 ms, holds
viewer 1000, obstacle course: average frame 3.15 ms, 99th percentile 5.86 ms, worst 7.86 ms, holds
viewer 1000, random layout: average frame 3.7 ms, 99th percentile 7.31 ms, worst 9.47 ms, holds
viewer 2000, obstacle course: average frame 4.99 ms, 99th percentile 9.9 ms, worst 12.76 ms, holds
viewer 2000, random layout: average frame 5.77 ms, 99th percentile 10.56 ms, worst 11.38 ms, holds
viewer as written, level A: average frame 0.73 ms, 99th percentile 2.19 ms, worst 2.84 ms, holds
viewer as written, level B: average frame 0.66 ms, 99th percentile 1.23 ms, worst 1.75 ms, holds
viewer as written, level C: average frame 0.7 ms, 99th percentile 1.86 ms, worst 2.95 ms, holds
viewer as written, level G: average frame 0.97 ms, 99th percentile 1.63 ms, worst 2.03 ms, holds
```

## 0.32, 2027-01-02, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.94 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 39 ms, worst tick 19.95 ms (budget 33.3), worst skip 71 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1104 ms, worst tick 3.08 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1645 ms, worst tick 6.76 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1656 ms, worst tick 3.76 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2519 ms, worst tick 7.51 ms (budget 33.3), worst skip 59 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 96 ms, worst tick 2.15 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 114 ms, worst tick 0.36 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 97 ms, worst tick 0.78 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 135 ms, worst tick 0.53 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 359 ms, worst tick 4.20 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 413 ms, worst tick 4.64 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 410 ms, worst tick 4.54 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 555 ms, worst tick 2.38 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 476 ms, worst tick 2.42 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 560 ms, worst tick 2.43 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 632 ms, worst tick 5.83 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 714 ms, worst tick 8.42 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 785 ms, worst tick 5.71 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 856 ms, worst tick 7.53 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1038 ms, worst tick 4.46 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 936 ms, worst tick 4.06 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1071 ms, worst tick 4.85 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 983 ms, worst tick 11.77 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 252 ms, worst tick 1.99 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 302 ms, worst tick 1.12 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 248 ms, worst tick 0.80 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 247 ms, worst tick 0.53 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1025 ms, worst tick 4.04 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1164 ms, worst tick 4.87 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1173 ms, worst tick 13.14 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1583 ms, worst tick 2.19 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1443 ms, worst tick 2.10 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1542 ms, worst tick 2.35 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1306 ms, worst tick 5.75 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 2003 ms, worst tick 8.29 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2274 ms, worst tick 5.65 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2415 ms, worst tick 7.44 ms (budget 33.3), worst skip 32 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3072 ms, worst tick 4.50 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2754 ms, worst tick 4.19 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3021 ms, worst tick 5.03 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2244 ms, worst tick 11.52 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
viewer 1000, open ground: average frame 3.11 ms, 99th percentile 5.6 ms, worst 7.66 ms, holds
viewer 2000, open ground: average frame 4.95 ms, 99th percentile 8.99 ms, worst 12.85 ms, holds
viewer 1000, obstacle course: average frame 3.63 ms, 99th percentile 11.92 ms, worst 65.99 ms, holds
viewer 1000, random layout: average frame 3.65 ms, 99th percentile 6.01 ms, worst 7.37 ms, holds
viewer 2000, obstacle course: average frame 4.91 ms, 99th percentile 9.02 ms, worst 12.83 ms, holds
viewer 2000, random layout: average frame 5.68 ms, 99th percentile 10.26 ms, worst 11.33 ms, holds
viewer as written, level A: average frame 0.72 ms, 99th percentile 1.25 ms, worst 1.46 ms, holds
viewer as written, level B: average frame 0.69 ms, 99th percentile 1.3 ms, worst 1.91 ms, holds
viewer as written, level C: average frame 0.71 ms, 99th percentile 1.31 ms, worst 1.75 ms, holds
viewer as written, level G: average frame 1.01 ms, 99th percentile 1.6 ms, worst 1.98 ms, holds
```

## 0.33, 2027-01-02, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 5 ms, worst tick 1.87 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 39 ms, worst tick 32.93 ms (budget 33.3), worst skip 64 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1107 ms, worst tick 3.19 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1653 ms, worst tick 6.35 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1663 ms, worst tick 3.60 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2533 ms, worst tick 7.44 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 96 ms, worst tick 1.95 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 114 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 98 ms, worst tick 0.79 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 130 ms, worst tick 0.51 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 360 ms, worst tick 4.02 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 412 ms, worst tick 4.58 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 416 ms, worst tick 4.49 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 537 ms, worst tick 2.57 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 486 ms, worst tick 2.10 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 558 ms, worst tick 2.34 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 615 ms, worst tick 5.78 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 708 ms, worst tick 8.96 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 789 ms, worst tick 5.76 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 859 ms, worst tick 9.72 ms (budget 33.3), worst skip 21 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1037 ms, worst tick 3.99 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 920 ms, worst tick 3.97 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1022 ms, worst tick 4.61 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 959 ms, worst tick 12.19 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 250 ms, worst tick 2.01 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 301 ms, worst tick 1.10 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 261 ms, worst tick 0.87 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.05 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 246 ms, worst tick 0.52 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1024 ms, worst tick 4.01 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1153 ms, worst tick 4.62 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1172 ms, worst tick 4.41 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1594 ms, worst tick 2.16 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1428 ms, worst tick 2.37 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1578 ms, worst tick 2.51 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1286 ms, worst tick 5.73 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 2012 ms, worst tick 8.23 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2279 ms, worst tick 5.84 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2438 ms, worst tick 7.51 ms (budget 33.3), worst skip 34 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3091 ms, worst tick 4.00 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2795 ms, worst tick 5.33 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3118 ms, worst tick 4.65 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2264 ms, worst tick 13.16 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;207.222
data;pathfinding;obstacle course;100;worst_ms;12.535
data;pathfinding;obstacle course;1000;total_ms;1706.167
data;pathfinding;obstacle course;1000;worst_ms;10.139
data;pathfinding;random layout;100;total_ms;213.869
data;pathfinding;random layout;100;worst_ms;7.539
data;pathfinding;random layout;1000;total_ms;1679.233
data;pathfinding;random layout;1000;worst_ms;8.723
data;pathfinding;cabin;100;total_ms;210.019
data;pathfinding;cabin;100;worst_ms;7.311
data;pathfinding;cabin;1000;total_ms;2075.795
data;pathfinding;cabin;1000;worst_ms;17.393
data;cascade;open ground;1000;blast_ms;0.374
data;cascade;open ground;1000;worst_ms;0.374
data;cascade;open ground;1000;total_ms;14.751
data;replanning;open ground;1000;worst_ms;0.098
data;replanning;open ground;1000;total_ms;16.533
data;cascade;open ground;10000;blast_ms;3.866
data;cascade;open ground;10000;worst_ms;3.866
data;cascade;open ground;10000;total_ms;242.320
data;replanning;open ground;10000;worst_ms;1.887
data;replanning;open ground;10000;total_ms;245.999
data;cascade with paths;obstacle course;1000;blast_ms;0.663
data;cascade with paths;obstacle course;1000;worst_ms;12.644
data;cascade with paths;obstacle course;1000;total_ms;120.448
data;replanning;obstacle course;1000;worst_ms;6.186
data;replanning;obstacle course;1000;total_ms;131.141
data;cascade with paths;obstacle course;2000;blast_ms;1.437
data;cascade with paths;obstacle course;2000;worst_ms;32.138
data;cascade with paths;obstacle course;2000;total_ms;246.440
data;replanning;obstacle course;2000;worst_ms;7.749
data;replanning;obstacle course;2000;total_ms;260.147
data;cascade with paths;random layout;1000;blast_ms;0.659
data;cascade with paths;random layout;1000;worst_ms;17.033
data;cascade with paths;random layout;1000;total_ms;163.873
data;replanning;random layout;1000;worst_ms;8.780
data;replanning;random layout;1000;total_ms;147.481
data;cascade with paths;random layout;2000;blast_ms;1.383
data;cascade with paths;random layout;2000;worst_ms;43.224
data;cascade with paths;random layout;2000;total_ms;289.010
data;replanning;random layout;2000;worst_ms;11.687
data;replanning;random layout;2000;total_ms;331.314
data;cascade with paths;cabin;1000;blast_ms;0.737
data;cascade with paths;cabin;1000;worst_ms;7.468
data;cascade with paths;cabin;1000;total_ms;35.804
data;replanning;cabin;1000;worst_ms;5.842
data;replanning;cabin;1000;total_ms;39.940
data;cascade with paths;cabin;2000;blast_ms;1.383
data;cascade with paths;cabin;2000;worst_ms;7.392
data;cascade with paths;cabin;2000;total_ms;68.226
data;replanning;cabin;2000;worst_ms;6.240
data;replanning;cabin;2000;total_ms;70.157
viewer 1000, open ground: average frame 2.9 ms, 99th percentile 5.41 ms, worst 6.43 ms, holds
viewer 2000, open ground: average frame 4.82 ms, 99th percentile 9.67 ms, worst 14.16 ms, holds
viewer 1000, obstacle course: average frame 3.2 ms, 99th percentile 5.46 ms, worst 7.29 ms, holds
viewer 1000, random layout: average frame 3.59 ms, 99th percentile 5.92 ms, worst 6.88 ms, holds
viewer 2000, obstacle course: average frame 4.84 ms, 99th percentile 8.72 ms, worst 11.03 ms, holds
viewer 2000, random layout: average frame 5.73 ms, 99th percentile 9.36 ms, worst 10.1 ms, holds
viewer as written, level A: average frame 0.75 ms, 99th percentile 2.43 ms, worst 2.87 ms, holds
viewer as written, level B: average frame 0.69 ms, 99th percentile 1.34 ms, worst 2.67 ms, holds
viewer as written, level C: average frame 0.72 ms, 99th percentile 1.81 ms, worst 2.16 ms, holds
viewer as written, level G: average frame 0.99 ms, 99th percentile 1.76 ms, worst 2.85 ms, holds
```

## 0.34, 2027-01-02, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 2.48 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 40 ms, worst tick 20.15 ms (budget 33.3), worst skip 63 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1115 ms, worst tick 3.04 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1647 ms, worst tick 6.33 ms (budget 33.3), worst skip 55 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1646 ms, worst tick 3.65 ms (budget 33.3), worst skip 26 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2558 ms, worst tick 7.72 ms (budget 33.3), worst skip 60 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 98 ms, worst tick 1.98 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 113 ms, worst tick 0.36 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 98 ms, worst tick 0.78 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 129 ms, worst tick 0.52 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 361 ms, worst tick 5.25 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 406 ms, worst tick 4.61 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 415 ms, worst tick 4.36 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 534 ms, worst tick 2.17 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 482 ms, worst tick 2.01 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 539 ms, worst tick 2.28 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 605 ms, worst tick 6.03 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 696 ms, worst tick 8.30 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 795 ms, worst tick 5.73 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 839 ms, worst tick 7.68 ms (budget 33.3), worst skip 25 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1104 ms, worst tick 4.12 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 913 ms, worst tick 4.03 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1021 ms, worst tick 4.72 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 958 ms, worst tick 11.44 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 254 ms, worst tick 1.95 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 307 ms, worst tick 1.07 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 251 ms, worst tick 0.80 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 262 ms, worst tick 0.52 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1020 ms, worst tick 4.11 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1177 ms, worst tick 4.74 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1214 ms, worst tick 4.53 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1657 ms, worst tick 2.28 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1432 ms, worst tick 2.06 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1584 ms, worst tick 2.43 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1304 ms, worst tick 5.77 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 2071 ms, worst tick 8.60 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2390 ms, worst tick 6.67 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2459 ms, worst tick 7.38 ms (budget 33.3), worst skip 29 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3083 ms, worst tick 4.07 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2922 ms, worst tick 4.01 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3075 ms, worst tick 4.74 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2268 ms, worst tick 11.54 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;193.886
data;pathfinding;obstacle course;100;worst_ms;7.566
data;pathfinding;obstacle course;1000;total_ms;1567.474
data;pathfinding;obstacle course;1000;worst_ms;9.346
data;pathfinding;random layout;100;total_ms;215.574
data;pathfinding;random layout;100;worst_ms;8.011
data;pathfinding;random layout;1000;total_ms;1677.299
data;pathfinding;random layout;1000;worst_ms;8.727
data;pathfinding;cabin;100;total_ms;199.154
data;pathfinding;cabin;100;worst_ms;6.269
data;pathfinding;cabin;1000;total_ms;1982.921
data;pathfinding;cabin;1000;worst_ms;16.137
data;cascade;open ground;1000;blast_ms;0.374
data;cascade;open ground;1000;worst_ms;0.374
data;cascade;open ground;1000;total_ms;14.861
data;replanning;open ground;1000;worst_ms;0.137
data;replanning;open ground;1000;total_ms;17.422
data;cascade;open ground;10000;blast_ms;4.049
data;cascade;open ground;10000;worst_ms;4.049
data;cascade;open ground;10000;total_ms;206.843
data;replanning;open ground;10000;worst_ms;1.303
data;replanning;open ground;10000;total_ms;242.921
data;cascade with paths;obstacle course;1000;blast_ms;0.671
data;cascade with paths;obstacle course;1000;worst_ms;12.639
data;cascade with paths;obstacle course;1000;total_ms;122.921
data;replanning;obstacle course;1000;worst_ms;6.145
data;replanning;obstacle course;1000;total_ms;129.625
data;cascade with paths;obstacle course;2000;blast_ms;1.398
data;cascade with paths;obstacle course;2000;worst_ms;29.331
data;cascade with paths;obstacle course;2000;total_ms;241.230
data;replanning;obstacle course;2000;worst_ms;7.982
data;replanning;obstacle course;2000;total_ms;266.493
data;cascade with paths;random layout;1000;blast_ms;0.618
data;cascade with paths;random layout;1000;worst_ms;17.758
data;cascade with paths;random layout;1000;total_ms;171.489
data;replanning;random layout;1000;worst_ms;7.628
data;replanning;random layout;1000;total_ms;135.229
data;cascade with paths;random layout;2000;blast_ms;1.256
data;cascade with paths;random layout;2000;worst_ms;41.442
data;cascade with paths;random layout;2000;total_ms;287.804
data;replanning;random layout;2000;worst_ms;8.734
data;replanning;random layout;2000;total_ms;288.177
data;cascade with paths;cabin;1000;blast_ms;0.668
data;cascade with paths;cabin;1000;worst_ms;6.104
data;cascade with paths;cabin;1000;total_ms;32.247
data;replanning;cabin;1000;worst_ms;5.664
data;replanning;cabin;1000;total_ms;40.073
data;cascade with paths;cabin;2000;blast_ms;1.334
data;cascade with paths;cabin;2000;worst_ms;6.923
data;cascade with paths;cabin;2000;total_ms;66.471
data;replanning;cabin;2000;worst_ms;11.821
data;replanning;cabin;2000;total_ms;85.217
viewer 1000, open ground: average frame 3.46 ms, 99th percentile 6.26 ms, worst 82.02 ms, holds
viewer 2000, open ground: average frame 5.09 ms, 99th percentile 10.36 ms, worst 49.63 ms, holds
viewer 1000, obstacle course: average frame 3.4 ms, 99th percentile 6.34 ms, worst 6.9 ms, holds
viewer 1000, random layout: average frame 3.7 ms, 99th percentile 6.42 ms, worst 8.13 ms, holds
viewer 2000, obstacle course: average frame 5.11 ms, 99th percentile 8.01 ms, worst 11.48 ms, holds
viewer 2000, random layout: average frame 5.75 ms, 99th percentile 9.18 ms, worst 10.77 ms, holds
viewer as written, level A: average frame 0.81 ms, 99th percentile 2.17 ms, worst 3.65 ms, holds
viewer as written, level B: average frame 1.02 ms, 99th percentile 6.3 ms, worst 21.97 ms, holds
viewer as written, level C: average frame 1.24 ms, 99th percentile 6.7 ms, worst 7.4 ms, holds
viewer as written, level G: average frame 1.15 ms, 99th percentile 2.66 ms, worst 3.17 ms, holds
```

## 0.35, 2027-01-02, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 2.05 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 61 ms, worst tick 21.16 ms (budget 33.3), worst skip 76 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1117 ms, worst tick 3.06 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1680 ms, worst tick 6.24 ms (budget 33.3), worst skip 56 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1664 ms, worst tick 4.31 ms (budget 33.3), worst skip 26 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2553 ms, worst tick 7.64 ms (budget 33.3), worst skip 60 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 95 ms, worst tick 1.99 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 110 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 95 ms, worst tick 1.04 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 129 ms, worst tick 0.51 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 363 ms, worst tick 4.26 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 416 ms, worst tick 2.67 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 418 ms, worst tick 2.68 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 527 ms, worst tick 2.10 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 486 ms, worst tick 2.09 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 537 ms, worst tick 2.39 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 608 ms, worst tick 5.79 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 701 ms, worst tick 10.94 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 819 ms, worst tick 4.96 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 882 ms, worst tick 4.44 ms (budget 33.3), worst skip 25 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1074 ms, worst tick 4.25 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 913 ms, worst tick 4.09 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1028 ms, worst tick 4.75 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 965 ms, worst tick 11.71 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 251 ms, worst tick 1.87 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 302 ms, worst tick 1.57 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 262 ms, worst tick 0.79 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 429 ms, worst tick 0.69 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1080 ms, worst tick 4.58 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1285 ms, worst tick 2.69 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1408 ms, worst tick 4.84 ms (budget 33.3), worst skip 18 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1614 ms, worst tick 2.50 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1500 ms, worst tick 2.10 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1611 ms, worst tick 2.34 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1269 ms, worst tick 5.90 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 2009 ms, worst tick 8.57 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2296 ms, worst tick 4.64 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2412 ms, worst tick 4.65 ms (budget 33.3), worst skip 33 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3095 ms, worst tick 4.19 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2760 ms, worst tick 4.13 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3026 ms, worst tick 4.75 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2332 ms, worst tick 11.71 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;194.514
data;pathfinding;obstacle course;100;worst_ms;8.048
data;pathfinding;obstacle course;1000;total_ms;1547.360
data;pathfinding;obstacle course;1000;worst_ms;8.159
data;pathfinding;random layout;100;total_ms;214.833
data;pathfinding;random layout;100;worst_ms;7.582
data;pathfinding;random layout;1000;total_ms;1747.224
data;pathfinding;random layout;1000;worst_ms;14.098
data;pathfinding;cabin;100;total_ms;194.480
data;pathfinding;cabin;100;worst_ms;7.084
data;pathfinding;cabin;1000;total_ms;1878.460
data;pathfinding;cabin;1000;worst_ms;10.418
data;cascade;open ground;1000;blast_ms;0.358
data;cascade;open ground;1000;worst_ms;0.358
data;cascade;open ground;1000;total_ms;14.364
data;replanning;open ground;1000;worst_ms;0.148
data;replanning;open ground;1000;total_ms;16.929
data;cascade;open ground;10000;blast_ms;3.827
data;cascade;open ground;10000;worst_ms;3.827
data;cascade;open ground;10000;total_ms;200.308
data;replanning;open ground;10000;worst_ms;2.436
data;replanning;open ground;10000;total_ms;314.724
data;cascade with paths;obstacle course;1000;blast_ms;0.752
data;cascade with paths;obstacle course;1000;worst_ms;8.210
data;cascade with paths;obstacle course;1000;total_ms;129.900
data;replanning;obstacle course;1000;worst_ms;6.038
data;replanning;obstacle course;1000;total_ms;129.559
data;cascade with paths;obstacle course;2000;blast_ms;1.565
data;cascade with paths;obstacle course;2000;worst_ms;7.510
data;cascade with paths;obstacle course;2000;total_ms;245.905
data;replanning;obstacle course;2000;worst_ms;8.014
data;replanning;obstacle course;2000;total_ms;259.393
data;cascade with paths;random layout;1000;blast_ms;0.689
data;cascade with paths;random layout;1000;worst_ms;12.841
data;cascade with paths;random layout;1000;total_ms;176.446
data;replanning;random layout;1000;worst_ms;10.509
data;replanning;random layout;1000;total_ms;140.700
data;cascade with paths;random layout;2000;blast_ms;1.703
data;cascade with paths;random layout;2000;worst_ms;15.539
data;cascade with paths;random layout;2000;total_ms;328.287
data;replanning;random layout;2000;worst_ms;10.473
data;replanning;random layout;2000;total_ms;293.836
data;cascade with paths;cabin;1000;blast_ms;0.690
data;cascade with paths;cabin;1000;worst_ms;6.107
data;cascade with paths;cabin;1000;total_ms;32.243
data;replanning;cabin;1000;worst_ms;5.709
data;replanning;cabin;1000;total_ms;40.537
data;cascade with paths;cabin;2000;blast_ms;1.380
data;cascade with paths;cabin;2000;worst_ms;6.310
data;cascade with paths;cabin;2000;total_ms;68.348
data;replanning;cabin;2000;worst_ms;6.465
data;replanning;cabin;2000;total_ms;75.143
viewer 1000, open ground: average frame 3.6 ms, 99th percentile 7.59 ms, worst 66.18 ms, holds
viewer 2000, open ground: average frame 5.44 ms, 99th percentile 9.63 ms, worst 13.05 ms, holds
viewer 1000, obstacle course: average frame 3.2 ms, 99th percentile 5.85 ms, worst 7.7 ms, holds
viewer 1000, random layout: average frame 3.79 ms, 99th percentile 10.07 ms, worst 14.6 ms, holds
viewer 2000, obstacle course: average frame 4.84 ms, 99th percentile 8.24 ms, worst 12.4 ms, holds
viewer 2000, random layout: average frame 5.69 ms, 99th percentile 9.15 ms, worst 12.42 ms, holds
viewer as written, level A: average frame 0.88 ms, 99th percentile 3.01 ms, worst 4 ms, holds
viewer as written, level B: average frame 0.77 ms, 99th percentile 2.33 ms, worst 2.65 ms, holds
viewer as written, level C: average frame 0.77 ms, 99th percentile 2.73 ms, worst 3.49 ms, holds
viewer as written, level G: average frame 1.16 ms, 99th percentile 2.64 ms, worst 3.42 ms, holds
```

## 0.36, 2027-01-02 02:34, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.98 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 38 ms, worst tick 20.32 ms (budget 33.3), worst skip 68 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1111 ms, worst tick 3.10 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1671 ms, worst tick 6.52 ms (budget 33.3), worst skip 60 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1663 ms, worst tick 4.05 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2803 ms, worst tick 7.36 ms (budget 33.3), worst skip 60 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 95 ms, worst tick 2.10 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 111 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 95 ms, worst tick 0.79 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.03 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 127 ms, worst tick 0.57 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 365 ms, worst tick 3.85 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 405 ms, worst tick 2.78 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 416 ms, worst tick 3.02 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 546 ms, worst tick 2.12 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 510 ms, worst tick 2.29 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 541 ms, worst tick 2.32 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 603 ms, worst tick 6.11 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 707 ms, worst tick 8.26 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 786 ms, worst tick 5.06 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 998 ms, worst tick 5.64 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1066 ms, worst tick 4.79 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 927 ms, worst tick 4.01 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1049 ms, worst tick 4.76 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 971 ms, worst tick 11.52 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 247 ms, worst tick 2.00 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 301 ms, worst tick 1.16 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 248 ms, worst tick 0.80 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 256 ms, worst tick 0.51 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1024 ms, worst tick 4.10 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1174 ms, worst tick 2.47 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1176 ms, worst tick 2.79 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1645 ms, worst tick 2.10 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1448 ms, worst tick 2.08 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1543 ms, worst tick 2.36 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1275 ms, worst tick 6.41 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 1993 ms, worst tick 8.32 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2274 ms, worst tick 4.54 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2426 ms, worst tick 4.20 ms (budget 33.3), worst skip 30 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3106 ms, worst tick 4.17 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2779 ms, worst tick 4.27 ms (budget 33.3), worst skip 19 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3068 ms, worst tick 4.79 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2559 ms, worst tick 13.48 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;202.780
data;pathfinding;obstacle course;100;worst_ms;7.611
data;pathfinding;obstacle course;1000;total_ms;1686.736
data;pathfinding;obstacle course;1000;worst_ms;8.334
data;pathfinding;random layout;100;total_ms;216.588
data;pathfinding;random layout;100;worst_ms;7.709
data;pathfinding;random layout;1000;total_ms;1722.224
data;pathfinding;random layout;1000;worst_ms;8.842
data;pathfinding;cabin;100;total_ms;198.164
data;pathfinding;cabin;100;worst_ms;6.588
data;pathfinding;cabin;1000;total_ms;1881.446
data;pathfinding;cabin;1000;worst_ms;10.204
data;cascade;open ground;1000;blast_ms;0.378
data;cascade;open ground;1000;worst_ms;0.378
data;cascade;open ground;1000;total_ms;15.171
data;replanning;open ground;1000;worst_ms;0.237
data;replanning;open ground;1000;total_ms;20.297
data;cascade;open ground;10000;blast_ms;3.760
data;cascade;open ground;10000;worst_ms;3.760
data;cascade;open ground;10000;total_ms;213.647
data;replanning;open ground;10000;worst_ms;3.078
data;replanning;open ground;10000;total_ms;410.554
data;cascade with paths;obstacle course;1000;blast_ms;0.701
data;cascade with paths;obstacle course;1000;worst_ms;7.502
data;cascade with paths;obstacle course;1000;total_ms;127.158
data;replanning;obstacle course;1000;worst_ms;6.777
data;replanning;obstacle course;1000;total_ms;133.130
data;cascade with paths;obstacle course;2000;blast_ms;1.444
data;cascade with paths;obstacle course;2000;worst_ms;7.939
data;cascade with paths;obstacle course;2000;total_ms;244.673
data;replanning;obstacle course;2000;worst_ms;8.032
data;replanning;obstacle course;2000;total_ms;257.063
data;cascade with paths;random layout;1000;blast_ms;0.632
data;cascade with paths;random layout;1000;worst_ms;13.240
data;cascade with paths;random layout;1000;total_ms;176.207
data;replanning;random layout;1000;worst_ms;7.591
data;replanning;random layout;1000;total_ms;142.112
data;cascade with paths;random layout;2000;blast_ms;1.276
data;cascade with paths;random layout;2000;worst_ms;13.204
data;cascade with paths;random layout;2000;total_ms;314.821
data;replanning;random layout;2000;worst_ms;8.809
data;replanning;random layout;2000;total_ms;281.576
data;cascade with paths;cabin;1000;blast_ms;0.689
data;cascade with paths;cabin;1000;worst_ms;6.641
data;cascade with paths;cabin;1000;total_ms;33.490
data;replanning;cabin;1000;worst_ms;5.667
data;replanning;cabin;1000;total_ms;41.224
data;cascade with paths;cabin;2000;blast_ms;1.571
data;cascade with paths;cabin;2000;worst_ms;7.112
data;cascade with paths;cabin;2000;total_ms;70.936
data;replanning;cabin;2000;worst_ms;6.208
data;replanning;cabin;2000;total_ms;72.493
data;route cap;obstacle course;4;worst_ms;6.632
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.925
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;32.512
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;14.779
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;29.217
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;28.857
data;route cap;obstacle course;10000;last_up_s;3.467
data;route cap;random layout;4;worst_ms;11.274
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;13.176
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;13.144
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;36.334
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;46.828
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;43.595
data;route cap;random layout;10000;last_up_s;3.467
data;route cap;cabin;4;worst_ms;6.104
data;route cap;cabin;4;last_up_s;7.467
data;route cap;cabin;8;worst_ms;6.419
data;route cap;cabin;8;last_up_s;4.967
data;route cap;cabin;12;worst_ms;6.240
data;route cap;cabin;12;last_up_s;4.133
data;route cap;cabin;24;worst_ms;7.522
data;route cap;cabin;24;last_up_s;3.500
data;route cap;cabin;48;worst_ms;6.924
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;7.993
data;route cap;cabin;10000;last_up_s;3.467
viewer 1000, open ground: average frame 3.36 ms, 99th percentile 6.66 ms, worst 66.16 ms, holds
viewer 2000, open ground: average frame 5.46 ms, 99th percentile 9.59 ms, worst 10.46 ms, holds
viewer 1000, obstacle course: average frame 3.27 ms, 99th percentile 6.04 ms, worst 7.76 ms, holds
viewer 1000, random layout: average frame 3.57 ms, 99th percentile 6.07 ms, worst 7.8 ms, holds
viewer 2000, obstacle course: average frame 4.93 ms, 99th percentile 12.09 ms, worst 17.38 ms, holds
viewer 2000, random layout: average frame 5.7 ms, 99th percentile 9.07 ms, worst 10.26 ms, holds
viewer as written, level A: average frame 0.76 ms, 99th percentile 2.61 ms, worst 3.36 ms, holds
viewer as written, level B: average frame 0.73 ms, 99th percentile 2.31 ms, worst 3.28 ms, holds
viewer as written, level C: average frame 0.78 ms, 99th percentile 2.46 ms, worst 3.24 ms, holds
viewer as written, level G: average frame 1.14 ms, 99th percentile 2.38 ms, worst 3.33 ms, holds
```

## 0.37, 2027-01-02 03:09, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 2.01 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 38 ms, worst tick 19.60 ms (budget 33.3), worst skip 65 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1110 ms, worst tick 2.94 ms (budget 33.3), worst skip 25 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1650 ms, worst tick 6.50 ms (budget 33.3), worst skip 58 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1673 ms, worst tick 3.59 ms (budget 33.3), worst skip 26 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2546 ms, worst tick 7.30 ms (budget 33.3), worst skip 59 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 97 ms, worst tick 1.95 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 112 ms, worst tick 0.38 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 95 ms, worst tick 0.79 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.04 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 132 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 362 ms, worst tick 4.12 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 409 ms, worst tick 2.95 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 408 ms, worst tick 2.84 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 530 ms, worst tick 2.01 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 487 ms, worst tick 2.20 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 539 ms, worst tick 2.30 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 622 ms, worst tick 5.64 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 701 ms, worst tick 8.11 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 791 ms, worst tick 4.40 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 840 ms, worst tick 4.03 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1051 ms, worst tick 4.09 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 918 ms, worst tick 4.08 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1013 ms, worst tick 4.56 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 965 ms, worst tick 11.59 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 247 ms, worst tick 2.03 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 304 ms, worst tick 1.09 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 250 ms, worst tick 0.83 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.26 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 246 ms, worst tick 0.51 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1020 ms, worst tick 4.17 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1160 ms, worst tick 2.43 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1185 ms, worst tick 2.84 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1589 ms, worst tick 2.02 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1431 ms, worst tick 2.04 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1551 ms, worst tick 2.41 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1306 ms, worst tick 5.73 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 2029 ms, worst tick 8.11 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2283 ms, worst tick 4.52 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2458 ms, worst tick 4.11 ms (budget 33.3), worst skip 30 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3095 ms, worst tick 4.10 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2761 ms, worst tick 4.00 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3065 ms, worst tick 4.97 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2255 ms, worst tick 11.45 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;200.452
data;pathfinding;obstacle course;100;worst_ms;9.058
data;pathfinding;obstacle course;1000;total_ms;1549.872
data;pathfinding;obstacle course;1000;worst_ms;8.985
data;pathfinding;random layout;100;total_ms;211.770
data;pathfinding;random layout;100;worst_ms;7.526
data;pathfinding;random layout;1000;total_ms;1678.543
data;pathfinding;random layout;1000;worst_ms;8.764
data;pathfinding;cabin;100;total_ms;196.442
data;pathfinding;cabin;100;worst_ms;6.104
data;pathfinding;cabin;1000;total_ms;1896.059
data;pathfinding;cabin;1000;worst_ms;10.237
data;cascade;open ground;1000;blast_ms;0.435
data;cascade;open ground;1000;worst_ms;0.435
data;cascade;open ground;1000;total_ms;16.861
data;replanning;open ground;1000;worst_ms;0.106
data;replanning;open ground;1000;total_ms;17.346
data;cascade;open ground;10000;blast_ms;3.724
data;cascade;open ground;10000;worst_ms;3.724
data;cascade;open ground;10000;total_ms;208.442
data;replanning;open ground;10000;worst_ms;2.295
data;replanning;open ground;10000;total_ms;276.656
data;cascade with paths;obstacle course;1000;blast_ms;0.673
data;cascade with paths;obstacle course;1000;worst_ms;7.114
data;cascade with paths;obstacle course;1000;total_ms;125.862
data;replanning;obstacle course;1000;worst_ms;6.189
data;replanning;obstacle course;1000;total_ms;129.966
data;cascade with paths;obstacle course;2000;blast_ms;1.287
data;cascade with paths;obstacle course;2000;worst_ms;7.680
data;cascade with paths;obstacle course;2000;total_ms;240.997
data;replanning;obstacle course;2000;worst_ms;7.823
data;replanning;obstacle course;2000;total_ms;248.478
data;cascade with paths;random layout;1000;blast_ms;0.602
data;cascade with paths;random layout;1000;worst_ms;12.796
data;cascade with paths;random layout;1000;total_ms;176.580
data;replanning;random layout;1000;worst_ms;8.322
data;replanning;random layout;1000;total_ms;147.524
data;cascade with paths;random layout;2000;blast_ms;1.321
data;cascade with paths;random layout;2000;worst_ms;13.629
data;cascade with paths;random layout;2000;total_ms;294.044
data;replanning;random layout;2000;worst_ms;8.701
data;replanning;random layout;2000;total_ms;283.978
data;cascade with paths;cabin;1000;blast_ms;0.697
data;cascade with paths;cabin;1000;worst_ms;6.018
data;cascade with paths;cabin;1000;total_ms;33.043
data;replanning;cabin;1000;worst_ms;5.714
data;replanning;cabin;1000;total_ms;40.681
data;cascade with paths;cabin;2000;blast_ms;1.398
data;cascade with paths;cabin;2000;worst_ms;6.197
data;cascade with paths;cabin;2000;total_ms;67.981
data;replanning;cabin;2000;worst_ms;6.425
data;replanning;cabin;2000;total_ms;75.108
data;route cap;obstacle course;4;worst_ms;6.261
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.865
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;8.393
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;16.656
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;29.768
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;30.227
data;route cap;obstacle course;10000;last_up_s;3.467
data;route cap;random layout;4;worst_ms;11.291
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;13.743
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;13.178
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;36.382
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;43.809
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;42.492
data;route cap;random layout;10000;last_up_s;3.467
data;route cap;cabin;4;worst_ms;6.939
data;route cap;cabin;4;last_up_s;7.467
data;route cap;cabin;8;worst_ms;6.766
data;route cap;cabin;8;last_up_s;4.967
data;route cap;cabin;12;worst_ms;6.399
data;route cap;cabin;12;last_up_s;4.133
data;route cap;cabin;24;worst_ms;7.211
data;route cap;cabin;24;last_up_s;3.500
data;route cap;cabin;48;worst_ms;7.276
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;7.809
data;route cap;cabin;10000;last_up_s;3.467
viewer 1000, open ground: average frame 2.4 ms, 99th percentile 4.81 ms, worst 5.38 ms, holds
viewer 2000, open ground: average frame 4.22 ms, 99th percentile 7.86 ms, worst 9.91 ms, holds
viewer 1000, obstacle course: average frame 2.48 ms, 99th percentile 5.55 ms, worst 6.26 ms, holds
viewer 1000, random layout: average frame 3.08 ms, 99th percentile 6.03 ms, worst 7.37 ms, holds
viewer 2000, obstacle course: average frame 4.36 ms, 99th percentile 8.51 ms, worst 10.08 ms, holds
viewer 2000, random layout: average frame 4.96 ms, 99th percentile 8.48 ms, worst 11.26 ms, holds
viewer as written, level A: average frame 0.4 ms, 99th percentile 1.54 ms, worst 2.15 ms, holds
viewer as written, level B: average frame 0.38 ms, 99th percentile 1.54 ms, worst 3.68 ms, holds
viewer as written, level C: average frame 0.37 ms, 99th percentile 1.57 ms, worst 1.85 ms, holds
viewer as written, level G: average frame 0.56 ms, 99th percentile 1.47 ms, worst 2.88 ms, holds
data;big bomb;headless;1000;tick_worst_ms;1.766
data;big bomb;headless;1000;cpu_avg_core;0.312
data;big bomb;headless;1000;cpu_max_core;3.111
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;2.159
data;big bomb;map only;1000;frame_worst_ms;59.840
data;big bomb;map only;1000;cpu_avg_core;67.700
data;big bomb;map only;1000;cpu_max_core;98.900
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.076
data;compare;headless;1000;worst_ms;2.247
data;compare;headless;1000;x_realtime;438.680
data;compare;headless;1000;memory_mb;46.817
data;compare;headless;1000;cpu_avg_core;1.171
data;compare;headless;1000;cpu_max_core;9.093
data;compare;headless;1000;cpu_avg_all;0.098
data;compare;headless;1000;cpu_max_all;0.758
data;compare;map only;1000;avg_ms;3.000
data;compare;map only;1000;worst_ms;8.130
data;compare;map only;1000;memory_mb;229.800
data;compare;map only;1000;cpu_avg_core;19.400
data;compare;map only;1000;cpu_max_core;26.600
data;compare;map only;1000;cpu_avg_all;1.617
data;compare;map only;1000;cpu_max_all;2.217
data;compare;with panels;1000;avg_ms;3.640
data;compare;with panels;1000;worst_ms;8.070
data;compare;with panels;1000;memory_mb;251.800
data;compare;with panels;1000;cpu_avg_core;24.200
data;compare;with panels;1000;cpu_max_core;32.800
data;compare;with panels;1000;cpu_avg_all;2.017
data;compare;with panels;1000;cpu_max_all;2.733
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.172
data;compare;headless;2000;worst_ms;2.769
data;compare;headless;2000;x_realtime;194.295
data;compare;headless;2000;memory_mb;76.882
data;compare;headless;2000;cpu_avg_core;1.250
data;compare;headless;2000;cpu_max_core;9.123
data;compare;headless;2000;cpu_avg_all;0.104
data;compare;headless;2000;cpu_max_all;0.760
data;compare;map only;2000;avg_ms;4.960
data;compare;map only;2000;worst_ms;10.400
data;compare;map only;2000;memory_mb;365.100
data;compare;map only;2000;cpu_avg_core;33.400
data;compare;map only;2000;cpu_max_core;47.700
data;compare;map only;2000;cpu_avg_all;2.783
data;compare;map only;2000;cpu_max_all;3.975
data;compare;with panels;2000;avg_ms;5.540
data;compare;with panels;2000;worst_ms;10.730
data;compare;with panels;2000;memory_mb;430.000
data;compare;with panels;2000;cpu_avg_core;36.300
data;compare;with panels;2000;cpu_max_core;51.500
data;compare;with panels;2000;cpu_avg_all;3.025
data;compare;with panels;2000;cpu_max_all;4.292
```

## 0.38, 2027-01-02 03:43, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 2.71 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 39 ms, worst tick 20.75 ms (budget 33.3), worst skip 74 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1150 ms, worst tick 3.17 ms (budget 33.3), worst skip 26 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1767 ms, worst tick 7.14 ms (budget 33.3), worst skip 56 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1657 ms, worst tick 3.60 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2586 ms, worst tick 7.31 ms (budget 33.3), worst skip 59 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 96 ms, worst tick 1.98 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 117 ms, worst tick 0.38 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 102 ms, worst tick 0.79 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 132 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 362 ms, worst tick 4.23 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 414 ms, worst tick 3.75 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 609 ms, worst tick 39.63 ms (budget 33.3), worst skip 34 ms, mismatches 0, skip = play yes, BUCKLES
core 1000, Tutorial 1 - Meet yourself with a crowd: build 760 ms, worst tick 2.50 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 577 ms, worst tick 2.42 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 672 ms, worst tick 2.43 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 621 ms, worst tick 5.59 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 705 ms, worst tick 14.29 ms (budget 33.3), worst skip 19 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 862 ms, worst tick 5.60 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 865 ms, worst tick 4.17 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1076 ms, worst tick 3.99 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 930 ms, worst tick 18.92 ms (budget 33.3), worst skip 17 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1356 ms, worst tick 6.78 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 1192 ms, worst tick 11.79 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 256 ms, worst tick 1.95 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 311 ms, worst tick 1.09 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 252 ms, worst tick 0.80 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.03 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 8 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 247 ms, worst tick 0.52 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1055 ms, worst tick 4.09 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1213 ms, worst tick 3.68 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1416 ms, worst tick 4.34 ms (budget 33.3), worst skip 17 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1619 ms, worst tick 3.13 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1787 ms, worst tick 2.08 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1865 ms, worst tick 2.31 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1337 ms, worst tick 5.81 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 2144 ms, worst tick 8.13 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2264 ms, worst tick 4.44 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2410 ms, worst tick 4.10 ms (budget 33.3), worst skip 32 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3099 ms, worst tick 4.05 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2743 ms, worst tick 3.99 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3035 ms, worst tick 4.73 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2253 ms, worst tick 30.12 ms (budget 33.3), worst skip 17 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;279.946
data;pathfinding;obstacle course;100;worst_ms;17.279
data;pathfinding;obstacle course;1000;total_ms;1837.837
data;pathfinding;obstacle course;1000;worst_ms;13.180
data;pathfinding;random layout;100;total_ms;209.664
data;pathfinding;random layout;100;worst_ms;7.343
data;pathfinding;random layout;1000;total_ms;1760.454
data;pathfinding;random layout;1000;worst_ms;9.441
data;pathfinding;cabin;100;total_ms;208.134
data;pathfinding;cabin;100;worst_ms;9.447
data;pathfinding;cabin;1000;total_ms;1977.311
data;pathfinding;cabin;1000;worst_ms;15.024
data;cascade;open ground;1000;blast_ms;0.463
data;cascade;open ground;1000;worst_ms;0.463
data;cascade;open ground;1000;total_ms;18.028
data;replanning;open ground;1000;worst_ms;0.167
data;replanning;open ground;1000;total_ms;17.740
data;cascade;open ground;10000;blast_ms;4.899
data;cascade;open ground;10000;worst_ms;4.899
data;cascade;open ground;10000;total_ms;215.059
data;replanning;open ground;10000;worst_ms;1.734
data;replanning;open ground;10000;total_ms;271.023
data;cascade with paths;obstacle course;1000;blast_ms;0.624
data;cascade with paths;obstacle course;1000;worst_ms;7.365
data;cascade with paths;obstacle course;1000;total_ms;122.849
data;replanning;obstacle course;1000;worst_ms;6.185
data;replanning;obstacle course;1000;total_ms;129.470
data;cascade with paths;obstacle course;2000;blast_ms;1.498
data;cascade with paths;obstacle course;2000;worst_ms;8.328
data;cascade with paths;obstacle course;2000;total_ms;248.224
data;replanning;obstacle course;2000;worst_ms;7.950
data;replanning;obstacle course;2000;total_ms;289.348
data;cascade with paths;random layout;1000;blast_ms;0.992
data;cascade with paths;random layout;1000;worst_ms;17.876
data;cascade with paths;random layout;1000;total_ms;211.024
data;replanning;random layout;1000;worst_ms;9.116
data;replanning;random layout;1000;total_ms;159.431
data;cascade with paths;random layout;2000;blast_ms;1.560
data;cascade with paths;random layout;2000;worst_ms;14.589
data;cascade with paths;random layout;2000;total_ms;320.744
data;replanning;random layout;2000;worst_ms;10.490
data;replanning;random layout;2000;total_ms;370.312
data;cascade with paths;cabin;1000;blast_ms;0.706
data;cascade with paths;cabin;1000;worst_ms;6.549
data;cascade with paths;cabin;1000;total_ms;34.965
data;replanning;cabin;1000;worst_ms;5.786
data;replanning;cabin;1000;total_ms;40.617
data;cascade with paths;cabin;2000;blast_ms;1.365
data;cascade with paths;cabin;2000;worst_ms;6.447
data;cascade with paths;cabin;2000;total_ms;70.229
data;replanning;cabin;2000;worst_ms;6.192
data;replanning;cabin;2000;total_ms;74.312
data;route cap;obstacle course;4;worst_ms;6.099
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.977
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;7.250
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;14.203
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;28.965
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;29.706
data;route cap;obstacle course;10000;last_up_s;3.467
data;route cap;random layout;4;worst_ms;11.142
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;11.533
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;12.455
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;34.935
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;41.191
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;42.726
data;route cap;random layout;10000;last_up_s;3.467
data;route cap;cabin;4;worst_ms;6.291
data;route cap;cabin;4;last_up_s;7.467
data;route cap;cabin;8;worst_ms;6.172
data;route cap;cabin;8;last_up_s;4.967
data;route cap;cabin;12;worst_ms;6.314
data;route cap;cabin;12;last_up_s;4.133
data;route cap;cabin;24;worst_ms;6.851
data;route cap;cabin;24;last_up_s;3.500
data;route cap;cabin;48;worst_ms;8.039
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;7.695
data;route cap;cabin;10000;last_up_s;3.467
viewer 1000, open ground: average frame 1.15 ms, 99th percentile 5.47 ms, worst 6.61 ms, holds
viewer 2000, open ground: average frame 2.08 ms, 99th percentile 4.14 ms, worst 4.87 ms, holds
viewer 1000, obstacle course: average frame 1.62 ms, 99th percentile 9.52 ms, worst 17.27 ms, holds
viewer 1000, random layout: average frame 1.9 ms, 99th percentile 10.51 ms, worst 11.86 ms, holds
viewer 2000, obstacle course: average frame 2.36 ms, 99th percentile 9.93 ms, worst 10.72 ms, holds
viewer 2000, random layout: average frame 2.84 ms, 99th percentile 9.49 ms, worst 11.44 ms, holds
viewer as written, level A: average frame 0.49 ms, 99th percentile 4.78 ms, worst 7.25 ms, holds
viewer as written, level B: average frame 0.42 ms, 99th percentile 4.82 ms, worst 4.99 ms, holds
viewer as written, level C: average frame 0.44 ms, 99th percentile 4.74 ms, worst 6.59 ms, holds
viewer as written, level G: average frame 0.61 ms, 99th percentile 4.55 ms, worst 4.96 ms, holds
data;big bomb;headless;1000;tick_worst_ms;1.724
data;big bomb;headless;1000;cpu_avg_core;0.781
data;big bomb;headless;1000;cpu_max_core;4.509
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.698
data;big bomb;map only;1000;frame_worst_ms;10.120
data;big bomb;map only;1000;cpu_avg_core;37.200
data;big bomb;map only;1000;cpu_max_core;47.600
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.077
data;compare;headless;1000;worst_ms;2.239
data;compare;headless;1000;x_realtime;433.268
data;compare;headless;1000;memory_mb;46.641
data;compare;headless;1000;cpu_avg_core;0.469
data;compare;headless;1000;cpu_max_core;3.052
data;compare;headless;1000;cpu_avg_all;0.039
data;compare;headless;1000;cpu_max_all;0.254
data;compare;map only;1000;avg_ms;5.170
data;compare;map only;1000;worst_ms;84.390
data;compare;map only;1000;memory_mb;141.600
data;compare;map only;1000;cpu_avg_core;17.200
data;compare;map only;1000;cpu_max_core;23.400
data;compare;map only;1000;cpu_avg_all;1.433
data;compare;map only;1000;cpu_max_all;1.950
data;compare;with panels;1000;avg_ms;1.900
data;compare;with panels;1000;worst_ms;4.520
data;compare;with panels;1000;memory_mb;158.400
data;compare;with panels;1000;cpu_avg_core;20.900
data;compare;with panels;1000;cpu_max_core;26.600
data;compare;with panels;1000;cpu_avg_all;1.742
data;compare;with panels;1000;cpu_max_all;2.217
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.166
data;compare;headless;2000;worst_ms;3.009
data;compare;headless;2000;x_realtime;200.571
data;compare;headless;2000;memory_mb;76.923
data;compare;headless;2000;cpu_avg_core;1.874
data;compare;headless;2000;cpu_max_core;10.475
data;compare;headless;2000;cpu_avg_all;0.156
data;compare;headless;2000;cpu_max_all;0.873
data;compare;map only;2000;avg_ms;2.440
data;compare;map only;2000;worst_ms;6.690
data;compare;map only;2000;memory_mb;181.900
data;compare;map only;2000;cpu_avg_core;23.900
data;compare;map only;2000;cpu_max_core;30.700
data;compare;map only;2000;cpu_avg_all;1.992
data;compare;map only;2000;cpu_max_all;2.558
data;compare;with panels;2000;avg_ms;3.100
data;compare;with panels;2000;worst_ms;6.630
data;compare;with panels;2000;memory_mb;201.600
data;compare;with panels;2000;cpu_avg_core;28.600
data;compare;with panels;2000;cpu_max_core;35.900
data;compare;with panels;2000;cpu_avg_all;2.383
data;compare;with panels;2000;cpu_max_all;2.992
```

## 0.39, 2027-01-02 04:15, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.88 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 38 ms, worst tick 19.27 ms (budget 33.3), worst skip 64 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1093 ms, worst tick 2.96 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1622 ms, worst tick 6.10 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1632 ms, worst tick 3.63 ms (budget 33.3), worst skip 26 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2521 ms, worst tick 7.21 ms (budget 33.3), worst skip 56 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 94 ms, worst tick 1.94 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 112 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 94 ms, worst tick 0.78 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 128 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 360 ms, worst tick 4.49 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 405 ms, worst tick 2.40 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 408 ms, worst tick 2.82 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 534 ms, worst tick 2.00 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 473 ms, worst tick 2.07 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 525 ms, worst tick 2.30 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 601 ms, worst tick 5.60 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 691 ms, worst tick 8.32 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 795 ms, worst tick 4.38 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 832 ms, worst tick 3.93 ms (budget 33.3), worst skip 21 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1037 ms, worst tick 3.95 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 902 ms, worst tick 4.01 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1022 ms, worst tick 4.62 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 951 ms, worst tick 11.45 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 248 ms, worst tick 1.97 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 300 ms, worst tick 1.15 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 248 ms, worst tick 0.78 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 246 ms, worst tick 0.52 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1008 ms, worst tick 4.10 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1149 ms, worst tick 2.39 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1168 ms, worst tick 2.74 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1611 ms, worst tick 2.06 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1404 ms, worst tick 2.05 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1537 ms, worst tick 2.28 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1271 ms, worst tick 5.61 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 1987 ms, worst tick 8.12 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2269 ms, worst tick 4.61 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2399 ms, worst tick 4.09 ms (budget 33.3), worst skip 29 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3071 ms, worst tick 4.13 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2742 ms, worst tick 4.11 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 2993 ms, worst tick 4.94 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2236 ms, worst tick 11.21 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;189.088
data;pathfinding;obstacle course;100;worst_ms;7.488
data;pathfinding;obstacle course;1000;total_ms;1515.748
data;pathfinding;obstacle course;1000;worst_ms;8.267
data;pathfinding;random layout;100;total_ms;210.244
data;pathfinding;random layout;100;worst_ms;8.863
data;pathfinding;random layout;1000;total_ms;1685.662
data;pathfinding;random layout;1000;worst_ms;8.503
data;pathfinding;cabin;100;total_ms;196.982
data;pathfinding;cabin;100;worst_ms;6.611
data;pathfinding;cabin;1000;total_ms;1853.084
data;pathfinding;cabin;1000;worst_ms;9.845
data;cascade;open ground;1000;blast_ms;0.374
data;cascade;open ground;1000;worst_ms;0.374
data;cascade;open ground;1000;total_ms;15.212
data;replanning;open ground;1000;worst_ms;0.103
data;replanning;open ground;1000;total_ms;17.420
data;cascade;open ground;10000;blast_ms;3.626
data;cascade;open ground;10000;worst_ms;3.626
data;cascade;open ground;10000;total_ms;231.907
data;replanning;open ground;10000;worst_ms;1.645
data;replanning;open ground;10000;total_ms;246.250
data;cascade with paths;obstacle course;1000;blast_ms;0.610
data;cascade with paths;obstacle course;1000;worst_ms;7.765
data;cascade with paths;obstacle course;1000;total_ms;124.894
data;replanning;obstacle course;1000;worst_ms;6.030
data;replanning;obstacle course;1000;total_ms;126.672
data;cascade with paths;obstacle course;2000;blast_ms;1.386
data;cascade with paths;obstacle course;2000;worst_ms;7.447
data;cascade with paths;obstacle course;2000;total_ms;239.771
data;replanning;obstacle course;2000;worst_ms;7.934
data;replanning;obstacle course;2000;total_ms;242.743
data;cascade with paths;random layout;1000;blast_ms;0.671
data;cascade with paths;random layout;1000;worst_ms;14.479
data;cascade with paths;random layout;1000;total_ms;174.985
data;replanning;random layout;1000;worst_ms;8.792
data;replanning;random layout;1000;total_ms;137.693
data;cascade with paths;random layout;2000;blast_ms;1.231
data;cascade with paths;random layout;2000;worst_ms;12.846
data;cascade with paths;random layout;2000;total_ms;285.242
data;replanning;random layout;2000;worst_ms;8.776
data;replanning;random layout;2000;total_ms;281.497
data;cascade with paths;cabin;1000;blast_ms;0.698
data;cascade with paths;cabin;1000;worst_ms;6.128
data;cascade with paths;cabin;1000;total_ms;32.610
data;replanning;cabin;1000;worst_ms;5.730
data;replanning;cabin;1000;total_ms;39.929
data;cascade with paths;cabin;2000;blast_ms;1.460
data;cascade with paths;cabin;2000;worst_ms;7.033
data;cascade with paths;cabin;2000;total_ms;72.525
data;replanning;cabin;2000;worst_ms;6.243
data;replanning;cabin;2000;total_ms;70.464
data;route cap;obstacle course;4;worst_ms;6.582
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.702
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;8.355
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;14.390
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;29.276
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;28.833
data;route cap;obstacle course;10000;last_up_s;3.467
data;route cap;random layout;4;worst_ms;11.206
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;11.184
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;13.103
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;34.987
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;42.228
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;42.041
data;route cap;random layout;10000;last_up_s;3.467
data;route cap;cabin;4;worst_ms;6.590
data;route cap;cabin;4;last_up_s;7.467
data;route cap;cabin;8;worst_ms;6.258
data;route cap;cabin;8;last_up_s;4.967
data;route cap;cabin;12;worst_ms;6.064
data;route cap;cabin;12;last_up_s;4.133
data;route cap;cabin;24;worst_ms;6.972
data;route cap;cabin;24;last_up_s;3.500
data;route cap;cabin;48;worst_ms;6.867
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;6.849
data;route cap;cabin;10000;last_up_s;3.467
viewer 1000, open ground: average frame 0.92 ms, 99th percentile 1.81 ms, worst 2.34 ms, holds
viewer 2000, open ground: average frame 1.79 ms, 99th percentile 3.18 ms, worst 4.27 ms, holds
viewer 1000, obstacle course: average frame 1.24 ms, 99th percentile 3.35 ms, worst 3.96 ms, holds
viewer 1000, random layout: average frame 1.44 ms, 99th percentile 3.64 ms, worst 4.84 ms, holds
viewer 2000, obstacle course: average frame 1.96 ms, 99th percentile 4.31 ms, worst 7.13 ms, holds
viewer 2000, random layout: average frame 2.48 ms, 99th percentile 5.33 ms, worst 7.24 ms, holds
viewer as written, level A: average frame 0.29 ms, 99th percentile 0.68 ms, worst 1 ms, holds
viewer as written, level B: average frame 0.27 ms, 99th percentile 0.53 ms, worst 1.29 ms, holds
viewer as written, level C: average frame 0.27 ms, 99th percentile 0.46 ms, worst 1.05 ms, holds
viewer as written, level G: average frame 0.5 ms, 99th percentile 0.82 ms, worst 1.38 ms, holds
data;big bomb;headless;1000;tick_worst_ms;1.796
data;big bomb;headless;1000;cpu_avg_core;0.573
data;big bomb;headless;1000;cpu_max_core;6.241
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.803
data;big bomb;map only;1000;frame_worst_ms;8.620
data;big bomb;map only;1000;cpu_avg_core;30.800
data;big bomb;map only;1000;cpu_max_core;43.000
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.073
data;compare;headless;1000;worst_ms;2.217
data;compare;headless;1000;x_realtime;458.143
data;compare;headless;1000;memory_mb;46.973
data;compare;headless;1000;cpu_avg_core;0.234
data;compare;headless;1000;cpu_max_core;3.024
data;compare;headless;1000;cpu_avg_all;0.020
data;compare;headless;1000;cpu_max_all;0.252
data;compare;map only;1000;avg_ms;1.420
data;compare;map only;1000;worst_ms;5.720
data;compare;map only;1000;memory_mb;140.500
data;compare;map only;1000;cpu_avg_core;16.000
data;compare;map only;1000;cpu_max_core;23.400
data;compare;map only;1000;cpu_avg_all;1.333
data;compare;map only;1000;cpu_max_all;1.950
data;compare;with panels;1000;avg_ms;1.890
data;compare;with panels;1000;worst_ms;4.860
data;compare;with panels;1000;memory_mb;156.700
data;compare;with panels;1000;cpu_avg_core;20.600
data;compare;with panels;1000;cpu_max_core;24.900
data;compare;with panels;1000;cpu_avg_all;1.717
data;compare;with panels;1000;cpu_max_all;2.075
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.162
data;compare;headless;2000;worst_ms;2.535
data;compare;headless;2000;x_realtime;205.883
data;compare;headless;2000;memory_mb;77.255
data;compare;headless;2000;cpu_avg_core;0.390
data;compare;headless;2000;cpu_max_core;3.065
data;compare;headless;2000;cpu_avg_all;0.033
data;compare;headless;2000;cpu_max_all;0.255
data;compare;map only;2000;avg_ms;2.470
data;compare;map only;2000;worst_ms;6.260
data;compare;map only;2000;memory_mb;182.100
data;compare;map only;2000;cpu_avg_core;23.600
data;compare;map only;2000;cpu_max_core;31.200
data;compare;map only;2000;cpu_avg_all;1.967
data;compare;map only;2000;cpu_max_all;2.600
data;compare;with panels;2000;avg_ms;3.180
data;compare;with panels;2000;worst_ms;7.850
data;compare;with panels;2000;memory_mb;204.800
data;compare;with panels;2000;cpu_avg_core;27.700
data;compare;with panels;2000;cpu_max_core;32.200
data;compare;with panels;2000;cpu_avg_all;2.308
data;compare;with panels;2000;cpu_max_all;2.683
```

## 0.40, 2027-01-02 04:49, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.87 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 37 ms, worst tick 21.26 ms (budget 33.3), worst skip 63 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1075 ms, worst tick 3.10 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1614 ms, worst tick 6.18 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1603 ms, worst tick 3.74 ms (budget 33.3), worst skip 26 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2481 ms, worst tick 7.42 ms (budget 33.3), worst skip 58 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 95 ms, worst tick 1.93 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 110 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 93 ms, worst tick 0.77 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 141 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 358 ms, worst tick 4.66 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 404 ms, worst tick 2.41 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 402 ms, worst tick 3.04 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 522 ms, worst tick 2.07 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 486 ms, worst tick 2.08 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 535 ms, worst tick 2.31 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 624 ms, worst tick 3.74 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 680 ms, worst tick 8.21 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 775 ms, worst tick 4.45 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 829 ms, worst tick 4.20 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1019 ms, worst tick 4.17 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 910 ms, worst tick 4.09 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1002 ms, worst tick 4.64 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 933 ms, worst tick 7.41 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 248 ms, worst tick 1.94 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 299 ms, worst tick 1.11 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 258 ms, worst tick 0.77 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 260 ms, worst tick 0.51 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1002 ms, worst tick 4.19 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1138 ms, worst tick 2.46 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1162 ms, worst tick 2.68 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1561 ms, worst tick 2.12 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1400 ms, worst tick 2.02 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1533 ms, worst tick 2.52 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1206 ms, worst tick 3.62 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 1963 ms, worst tick 8.02 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2239 ms, worst tick 4.50 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2404 ms, worst tick 4.05 ms (budget 33.3), worst skip 28 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3030 ms, worst tick 4.14 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2702 ms, worst tick 4.08 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 2983 ms, worst tick 4.69 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2034 ms, worst tick 7.12 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;192.726
data;pathfinding;obstacle course;100;worst_ms;7.913
data;pathfinding;obstacle course;1000;total_ms;1506.601
data;pathfinding;obstacle course;1000;worst_ms;8.246
data;pathfinding;random layout;100;total_ms;207.414
data;pathfinding;random layout;100;worst_ms;7.442
data;pathfinding;random layout;1000;total_ms;1679.982
data;pathfinding;random layout;1000;worst_ms;9.052
data;pathfinding;cabin;100;total_ms;203.274
data;pathfinding;cabin;100;worst_ms;6.401
data;pathfinding;cabin;1000;total_ms;1932.940
data;pathfinding;cabin;1000;worst_ms;10.616
data;cascade;open ground;1000;blast_ms;0.405
data;cascade;open ground;1000;worst_ms;0.405
data;cascade;open ground;1000;total_ms;15.074
data;replanning;open ground;1000;worst_ms;0.094
data;replanning;open ground;1000;total_ms;17.189
data;cascade;open ground;10000;blast_ms;4.275
data;cascade;open ground;10000;worst_ms;4.275
data;cascade;open ground;10000;total_ms;191.095
data;replanning;open ground;10000;worst_ms;1.651
data;replanning;open ground;10000;total_ms;227.818
data;cascade with paths;obstacle course;1000;blast_ms;0.644
data;cascade with paths;obstacle course;1000;worst_ms;7.342
data;cascade with paths;obstacle course;1000;total_ms;122.329
data;replanning;obstacle course;1000;worst_ms;5.907
data;replanning;obstacle course;1000;total_ms;126.760
data;cascade with paths;obstacle course;2000;blast_ms;1.290
data;cascade with paths;obstacle course;2000;worst_ms;7.429
data;cascade with paths;obstacle course;2000;total_ms;235.836
data;replanning;obstacle course;2000;worst_ms;7.744
data;replanning;obstacle course;2000;total_ms;248.658
data;cascade with paths;random layout;1000;blast_ms;0.620
data;cascade with paths;random layout;1000;worst_ms;12.956
data;cascade with paths;random layout;1000;total_ms;172.350
data;replanning;random layout;1000;worst_ms;7.778
data;replanning;random layout;1000;total_ms;134.364
data;cascade with paths;random layout;2000;blast_ms;1.408
data;cascade with paths;random layout;2000;worst_ms;12.750
data;cascade with paths;random layout;2000;total_ms;285.888
data;replanning;random layout;2000;worst_ms;8.578
data;replanning;random layout;2000;total_ms;269.362
data;cascade with paths;cabin;1000;blast_ms;1.974
data;cascade with paths;cabin;1000;worst_ms;7.680
data;cascade with paths;cabin;1000;total_ms;41.232
data;replanning;cabin;1000;worst_ms;6.465
data;replanning;cabin;1000;total_ms;31.531
data;cascade with paths;cabin;2000;blast_ms;3.861
data;cascade with paths;cabin;2000;worst_ms;7.077
data;cascade with paths;cabin;2000;total_ms;74.053
data;replanning;cabin;2000;worst_ms;6.907
data;replanning;cabin;2000;total_ms;69.570
data;route cap;obstacle course;4;worst_ms;5.846
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.699
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;7.215
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;16.251
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;28.678
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;28.834
data;route cap;obstacle course;10000;last_up_s;3.467
data;route cap;random layout;4;worst_ms;11.407
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;11.607
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;12.873
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;34.813
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;41.688
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;41.931
data;route cap;random layout;10000;last_up_s;3.467
data;route cap;cabin;4;worst_ms;8.126
data;route cap;cabin;4;last_up_s;6.867
data;route cap;cabin;8;worst_ms;8.126
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;7.149
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;7.695
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;7.895
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;9.281
data;route cap;cabin;10000;last_up_s;3.467
viewer 1000, open ground: average frame 0.92 ms, 99th percentile 1.78 ms, worst 2.5 ms, holds
viewer 2000, open ground: average frame 1.8 ms, 99th percentile 3 ms, worst 3.87 ms, holds
viewer 1000, obstacle course: average frame 1.28 ms, 99th percentile 3.1 ms, worst 4.95 ms, holds
viewer 1000, random layout: average frame 1.47 ms, 99th percentile 3.72 ms, worst 4.57 ms, holds
viewer 2000, obstacle course: average frame 2 ms, 99th percentile 4.32 ms, worst 5.17 ms, holds
viewer 2000, random layout: average frame 2.46 ms, 99th percentile 5.2 ms, worst 6.69 ms, holds
viewer as written, level A: average frame 0.33 ms, 99th percentile 1.25 ms, worst 3.12 ms, holds
viewer as written, level B: average frame 0.27 ms, 99th percentile 0.52 ms, worst 1.01 ms, holds
viewer as written, level C: average frame 0.29 ms, 99th percentile 0.51 ms, worst 1.61 ms, holds
viewer as written, level G: average frame 0.5 ms, 99th percentile 0.76 ms, worst 1.35 ms, holds
data;big bomb;headless;1000;tick_worst_ms;1.866
data;big bomb;headless;1000;cpu_avg_core;0.781
data;big bomb;headless;1000;cpu_max_core;7.706
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.806
data;big bomb;map only;1000;frame_worst_ms;8.270
data;big bomb;map only;1000;cpu_avg_core;31.300
data;big bomb;map only;1000;cpu_max_core;48.400
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.074
data;compare;headless;1000;worst_ms;2.214
data;compare;headless;1000;x_realtime;448.379
data;compare;headless;1000;memory_mb;46.621
data;compare;headless;1000;cpu_avg_core;0.469
data;compare;headless;1000;cpu_max_core;3.125
data;compare;headless;1000;cpu_avg_all;0.039
data;compare;headless;1000;cpu_max_all;0.260
data;compare;map only;1000;avg_ms;1.410
data;compare;map only;1000;worst_ms;4.320
data;compare;map only;1000;memory_mb;141.600
data;compare;map only;1000;cpu_avg_core;16.200
data;compare;map only;1000;cpu_max_core;21.900
data;compare;map only;1000;cpu_avg_all;1.350
data;compare;map only;1000;cpu_max_all;1.825
data;compare;with panels;1000;avg_ms;1.900
data;compare;with panels;1000;worst_ms;8.230
data;compare;with panels;1000;memory_mb;156.100
data;compare;with panels;1000;cpu_avg_core;20.900
data;compare;with panels;1000;cpu_max_core;27.700
data;compare;with panels;1000;cpu_avg_all;1.742
data;compare;with panels;1000;cpu_max_all;2.308
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.165
data;compare;headless;2000;worst_ms;2.765
data;compare;headless;2000;x_realtime;201.501
data;compare;headless;2000;memory_mb;77.009
data;compare;headless;2000;cpu_avg_core;0.703
data;compare;headless;2000;cpu_max_core;4.546
data;compare;headless;2000;cpu_avg_all;0.059
data;compare;headless;2000;cpu_max_all;0.379
data;compare;map only;2000;avg_ms;2.460
data;compare;map only;2000;worst_ms;6.250
data;compare;map only;2000;memory_mb;184.700
data;compare;map only;2000;cpu_avg_core;23.900
data;compare;map only;2000;cpu_max_core;29.700
data;compare;map only;2000;cpu_avg_all;1.992
data;compare;map only;2000;cpu_max_all;2.475
data;compare;with panels;2000;avg_ms;3.110
data;compare;with panels;2000;worst_ms;7.120
data;compare;with panels;2000;memory_mb;206.300
data;compare;with panels;2000;cpu_avg_core;28.500
data;compare;with panels;2000;cpu_max_core;37.000
data;compare;with panels;2000;cpu_avg_all;2.375
data;compare;with panels;2000;cpu_max_all;3.083
```

## 0.41, 2027-01-02 05:20, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 5 ms, worst tick 1.82 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 38 ms, worst tick 19.92 ms (budget 33.3), worst skip 62 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1097 ms, worst tick 3.00 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1628 ms, worst tick 6.17 ms (budget 33.3), worst skip 56 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1603 ms, worst tick 3.91 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2484 ms, worst tick 7.61 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 93 ms, worst tick 2.14 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 109 ms, worst tick 0.46 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 94 ms, worst tick 0.83 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 136 ms, worst tick 0.52 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 359 ms, worst tick 4.04 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 400 ms, worst tick 2.43 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 404 ms, worst tick 2.69 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 530 ms, worst tick 2.14 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 469 ms, worst tick 2.10 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 527 ms, worst tick 2.32 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 617 ms, worst tick 3.55 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 684 ms, worst tick 8.22 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 779 ms, worst tick 4.81 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 832 ms, worst tick 3.97 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1033 ms, worst tick 4.01 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 909 ms, worst tick 4.05 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1007 ms, worst tick 4.55 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 940 ms, worst tick 6.95 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 248 ms, worst tick 1.95 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 302 ms, worst tick 1.07 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 246 ms, worst tick 0.80 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 3 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 257 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 999 ms, worst tick 4.46 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1138 ms, worst tick 2.51 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1165 ms, worst tick 2.89 ms (budget 33.3), worst skip 17 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1557 ms, worst tick 2.26 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1409 ms, worst tick 2.00 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1529 ms, worst tick 2.20 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1207 ms, worst tick 3.84 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 1964 ms, worst tick 8.33 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2257 ms, worst tick 4.45 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2391 ms, worst tick 3.97 ms (budget 33.3), worst skip 29 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3054 ms, worst tick 4.14 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2678 ms, worst tick 4.12 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 2968 ms, worst tick 5.09 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2027 ms, worst tick 6.96 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;189.406
data;pathfinding;obstacle course;100;worst_ms;7.554
data;pathfinding;obstacle course;1000;total_ms;1507.167
data;pathfinding;obstacle course;1000;worst_ms;8.173
data;pathfinding;random layout;100;total_ms;205.426
data;pathfinding;random layout;100;worst_ms;7.645
data;pathfinding;random layout;1000;total_ms;1654.461
data;pathfinding;random layout;1000;worst_ms;8.546
data;pathfinding;cabin;100;total_ms;214.961
data;pathfinding;cabin;100;worst_ms;7.151
data;pathfinding;cabin;1000;total_ms;1939.263
data;pathfinding;cabin;1000;worst_ms;11.160
data;cascade;open ground;1000;blast_ms;0.403
data;cascade;open ground;1000;worst_ms;0.403
data;cascade;open ground;1000;total_ms;14.999
data;replanning;open ground;1000;worst_ms;0.089
data;replanning;open ground;1000;total_ms;16.561
data;cascade;open ground;10000;blast_ms;4.230
data;cascade;open ground;10000;worst_ms;4.230
data;cascade;open ground;10000;total_ms;173.313
data;replanning;open ground;10000;worst_ms;1.314
data;replanning;open ground;10000;total_ms;219.307
data;cascade with paths;obstacle course;1000;blast_ms;0.694
data;cascade with paths;obstacle course;1000;worst_ms;8.425
data;cascade with paths;obstacle course;1000;total_ms;123.640
data;replanning;obstacle course;1000;worst_ms;6.035
data;replanning;obstacle course;1000;total_ms;127.628
data;cascade with paths;obstacle course;2000;blast_ms;1.488
data;cascade with paths;obstacle course;2000;worst_ms;7.544
data;cascade with paths;obstacle course;2000;total_ms;237.265
data;replanning;obstacle course;2000;worst_ms;7.898
data;replanning;obstacle course;2000;total_ms;247.234
data;cascade with paths;random layout;1000;blast_ms;0.618
data;cascade with paths;random layout;1000;worst_ms;12.833
data;cascade with paths;random layout;1000;total_ms;172.476
data;replanning;random layout;1000;worst_ms;7.420
data;replanning;random layout;1000;total_ms;132.071
data;cascade with paths;random layout;2000;blast_ms;1.321
data;cascade with paths;random layout;2000;worst_ms;13.606
data;cascade with paths;random layout;2000;total_ms;283.869
data;replanning;random layout;2000;worst_ms;8.696
data;replanning;random layout;2000;total_ms;272.984
data;cascade with paths;cabin;1000;blast_ms;1.824
data;cascade with paths;cabin;1000;worst_ms;6.814
data;cascade with paths;cabin;1000;total_ms;36.375
data;replanning;cabin;1000;worst_ms;6.484
data;replanning;cabin;1000;total_ms;31.528
data;cascade with paths;cabin;2000;blast_ms;3.928
data;cascade with paths;cabin;2000;worst_ms;7.153
data;cascade with paths;cabin;2000;total_ms;74.500
data;replanning;cabin;2000;worst_ms;7.059
data;replanning;cabin;2000;total_ms;68.801
data;route cap;obstacle course;4;worst_ms;6.186
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.897
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;7.257
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;14.254
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;32.343
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;28.801
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;48.315
data;rift check;obstacle course;1000;loop_10min_ms;457.306
data;route cap;random layout;4;worst_ms;11.260
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;14.883
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;12.950
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;35.031
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;41.480
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;41.298
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;45.248
data;rift check;random layout;1000;loop_10min_ms;457.665
data;route cap;cabin;4;worst_ms;7.165
data;route cap;cabin;4;last_up_s;6.867
data;route cap;cabin;8;worst_ms;7.766
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;7.407
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;9.600
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;7.931
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;7.809
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;44.209
data;rift check;cabin;1000;loop_10min_ms;438.119
viewer 1000, open ground: average frame 0.92 ms, 99th percentile 1.65 ms, worst 2.55 ms, holds
viewer 2000, open ground: average frame 1.81 ms, 99th percentile 3.3 ms, worst 4.1 ms, holds
viewer 1000, obstacle course: average frame 1.17 ms, 99th percentile 2.87 ms, worst 3.84 ms, holds
viewer 1000, random layout: average frame 1.49 ms, 99th percentile 3.75 ms, worst 4.97 ms, holds
viewer 2000, obstacle course: average frame 2.01 ms, 99th percentile 3.99 ms, worst 4.61 ms, holds
viewer 2000, random layout: average frame 2.56 ms, 99th percentile 5.24 ms, worst 6.89 ms, holds
viewer as written, level A: average frame 0.28 ms, 99th percentile 0.68 ms, worst 1 ms, holds
viewer as written, level B: average frame 0.28 ms, 99th percentile 0.47 ms, worst 0.92 ms, holds
viewer as written, level C: average frame 0.28 ms, 99th percentile 0.5 ms, worst 0.94 ms, holds
viewer as written, level G: average frame 0.51 ms, 99th percentile 0.84 ms, worst 1.43 ms, holds
data;big bomb;headless;1000;tick_worst_ms;3.004
data;big bomb;headless;1000;cpu_avg_core;0.364
data;big bomb;headless;1000;cpu_max_core;3.029
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.796
data;big bomb;map only;1000;frame_worst_ms;7.840
data;big bomb;map only;1000;cpu_avg_core;30.400
data;big bomb;map only;1000;cpu_max_core;46.200
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.074
data;compare;headless;1000;worst_ms;2.275
data;compare;headless;1000;x_realtime;447.897
data;compare;headless;1000;memory_mb;46.744
data;compare;headless;1000;cpu_avg_core;0.156
data;compare;headless;1000;cpu_max_core;1.556
data;compare;headless;1000;cpu_avg_all;0.013
data;compare;headless;1000;cpu_max_all;0.130
data;compare;map only;1000;avg_ms;1.440
data;compare;map only;1000;worst_ms;4.860
data;compare;map only;1000;memory_mb;142.700
data;compare;map only;1000;cpu_avg_core;17.800
data;compare;map only;1000;cpu_max_core;21.500
data;compare;map only;1000;cpu_avg_all;1.483
data;compare;map only;1000;cpu_max_all;1.792
data;compare;with panels;1000;avg_ms;1.850
data;compare;with panels;1000;worst_ms;6.370
data;compare;with panels;1000;memory_mb;159.600
data;compare;with panels;1000;cpu_avg_core;22.400
data;compare;with panels;1000;cpu_max_core;31.200
data;compare;with panels;1000;cpu_avg_all;1.867
data;compare;with panels;1000;cpu_max_all;2.600
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.165
data;compare;headless;2000;worst_ms;2.942
data;compare;headless;2000;x_realtime;201.756
data;compare;headless;2000;memory_mb;77.308
data;compare;headless;2000;cpu_avg_core;0.703
data;compare;headless;2000;cpu_max_core;3.032
data;compare;headless;2000;cpu_avg_all;0.059
data;compare;headless;2000;cpu_max_all;0.253
data;compare;map only;2000;avg_ms;2.530
data;compare;map only;2000;worst_ms;6.600
data;compare;map only;2000;memory_mb;184.600
data;compare;map only;2000;cpu_avg_core;23.400
data;compare;map only;2000;cpu_max_core;30.700
data;compare;map only;2000;cpu_avg_all;1.950
data;compare;map only;2000;cpu_max_all;2.558
data;compare;with panels;2000;avg_ms;3.190
data;compare;with panels;2000;worst_ms;10.180
data;compare;with panels;2000;memory_mb;203.100
data;compare;with panels;2000;cpu_avg_core;28.600
data;compare;with panels;2000;cpu_max_core;35.400
data;compare;with panels;2000;cpu_avg_all;2.383
data;compare;with panels;2000;cpu_max_all;2.950
```

## 0.42, 2027-01-02 05:48, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 6 ms, worst tick 2.16 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 37 ms, worst tick 19.71 ms (budget 33.3), worst skip 69 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1087 ms, worst tick 3.10 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1647 ms, worst tick 6.24 ms (budget 33.3), worst skip 56 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1620 ms, worst tick 4.03 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2502 ms, worst tick 7.54 ms (budget 33.3), worst skip 58 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 93 ms, worst tick 1.94 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 110 ms, worst tick 0.36 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 94 ms, worst tick 0.90 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 133 ms, worst tick 0.51 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 357 ms, worst tick 4.17 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 405 ms, worst tick 2.43 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 403 ms, worst tick 2.53 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 528 ms, worst tick 2.33 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 469 ms, worst tick 2.03 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 529 ms, worst tick 2.42 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 626 ms, worst tick 3.65 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 686 ms, worst tick 8.45 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 779 ms, worst tick 4.42 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 824 ms, worst tick 4.09 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1033 ms, worst tick 4.22 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 904 ms, worst tick 3.97 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1003 ms, worst tick 4.72 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 933 ms, worst tick 7.17 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 250 ms, worst tick 1.94 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 297 ms, worst tick 1.06 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 247 ms, worst tick 0.79 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 266 ms, worst tick 0.51 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1007 ms, worst tick 4.19 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1150 ms, worst tick 3.25 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1164 ms, worst tick 2.77 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1590 ms, worst tick 2.09 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1412 ms, worst tick 2.14 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1529 ms, worst tick 2.39 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1204 ms, worst tick 3.71 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 1968 ms, worst tick 8.33 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2244 ms, worst tick 4.60 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2403 ms, worst tick 4.40 ms (budget 33.3), worst skip 29 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3035 ms, worst tick 4.25 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2727 ms, worst tick 4.18 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3001 ms, worst tick 4.79 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2035 ms, worst tick 7.46 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;190.466
data;pathfinding;obstacle course;100;worst_ms;7.575
data;pathfinding;obstacle course;1000;total_ms;1533.903
data;pathfinding;obstacle course;1000;worst_ms;8.357
data;pathfinding;random layout;100;total_ms;211.591
data;pathfinding;random layout;100;worst_ms;7.341
data;pathfinding;random layout;1000;total_ms;1663.758
data;pathfinding;random layout;1000;worst_ms;8.549
data;pathfinding;cabin;100;total_ms;201.635
data;pathfinding;cabin;100;worst_ms;6.242
data;pathfinding;cabin;1000;total_ms;1953.204
data;pathfinding;cabin;1000;worst_ms;12.252
data;cascade;open ground;1000;blast_ms;0.384
data;cascade;open ground;1000;worst_ms;0.384
data;cascade;open ground;1000;total_ms;15.117
data;replanning;open ground;1000;worst_ms;0.091
data;replanning;open ground;1000;total_ms;16.774
data;cascade;open ground;10000;blast_ms;4.253
data;cascade;open ground;10000;worst_ms;4.253
data;cascade;open ground;10000;total_ms;182.195
data;replanning;open ground;10000;worst_ms;1.905
data;replanning;open ground;10000;total_ms;240.043
data;cascade with paths;obstacle course;1000;blast_ms;0.630
data;cascade with paths;obstacle course;1000;worst_ms;7.189
data;cascade with paths;obstacle course;1000;total_ms;121.454
data;replanning;obstacle course;1000;worst_ms;5.976
data;replanning;obstacle course;1000;total_ms;126.055
data;cascade with paths;obstacle course;2000;blast_ms;1.304
data;cascade with paths;obstacle course;2000;worst_ms;8.238
data;cascade with paths;obstacle course;2000;total_ms;242.590
data;replanning;obstacle course;2000;worst_ms;7.697
data;replanning;obstacle course;2000;total_ms;242.509
data;cascade with paths;random layout;1000;blast_ms;0.621
data;cascade with paths;random layout;1000;worst_ms;12.564
data;cascade with paths;random layout;1000;total_ms;181.222
data;replanning;random layout;1000;worst_ms;7.285
data;replanning;random layout;1000;total_ms;131.043
data;cascade with paths;random layout;2000;blast_ms;1.230
data;cascade with paths;random layout;2000;worst_ms;12.694
data;cascade with paths;random layout;2000;total_ms;283.101
data;replanning;random layout;2000;worst_ms;9.005
data;replanning;random layout;2000;total_ms;278.009
data;cascade with paths;cabin;1000;blast_ms;1.990
data;cascade with paths;cabin;1000;worst_ms;6.891
data;cascade with paths;cabin;1000;total_ms;36.678
data;replanning;cabin;1000;worst_ms;6.385
data;replanning;cabin;1000;total_ms;31.437
data;cascade with paths;cabin;2000;blast_ms;3.813
data;cascade with paths;cabin;2000;worst_ms;7.396
data;cascade with paths;cabin;2000;total_ms;73.852
data;replanning;cabin;2000;worst_ms;6.901
data;replanning;cabin;2000;total_ms;69.225
data;route cap;obstacle course;4;worst_ms;5.930
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.667
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;7.380
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;14.343
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;28.723
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;28.622
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;45.466
data;rift check;obstacle course;1000;loop_10min_ms;457.702
data;route cap;random layout;4;worst_ms;11.068
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;11.206
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;12.794
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;34.774
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;40.971
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;44.207
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;53.061
data;rift check;random layout;1000;loop_10min_ms;456.225
data;route cap;cabin;4;worst_ms;6.936
data;route cap;cabin;4;last_up_s;6.867
data;route cap;cabin;8;worst_ms;7.737
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;6.949
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;7.943
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;8.126
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;8.961
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;43.466
data;rift check;cabin;1000;loop_10min_ms;446.151
viewer 1000, open ground: average frame 0.92 ms, 99th percentile 1.69 ms, worst 2.74 ms, holds
viewer 2000, open ground: average frame 1.81 ms, 99th percentile 3.32 ms, worst 7.72 ms, holds
viewer 1000, obstacle course: average frame 1.27 ms, 99th percentile 2.93 ms, worst 5.11 ms, holds
viewer 1000, random layout: average frame 1.42 ms, 99th percentile 3.71 ms, worst 4.64 ms, holds
viewer 2000, obstacle course: average frame 1.99 ms, 99th percentile 4.31 ms, worst 5.26 ms, holds
viewer 2000, random layout: average frame 2.51 ms, 99th percentile 5.39 ms, worst 6.49 ms, holds
viewer as written, level A: average frame 0.31 ms, 99th percentile 0.68 ms, worst 1.04 ms, holds
viewer as written, level B: average frame 0.28 ms, 99th percentile 0.54 ms, worst 1.56 ms, holds
viewer as written, level C: average frame 0.27 ms, 99th percentile 0.45 ms, worst 0.91 ms, holds
viewer as written, level G: average frame 0.52 ms, 99th percentile 0.88 ms, worst 1.31 ms, holds
data;big bomb;headless;1000;tick_worst_ms;1.741
data;big bomb;headless;1000;cpu_avg_core;1.458
data;big bomb;headless;1000;cpu_max_core;12.476
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.766
data;big bomb;map only;1000;frame_worst_ms;14.700
data;big bomb;map only;1000;cpu_avg_core;30.400
data;big bomb;map only;1000;cpu_max_core;38.500
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.080
data;compare;headless;1000;worst_ms;2.242
data;compare;headless;1000;x_realtime;417.293
data;compare;headless;1000;memory_mb;46.604
data;compare;headless;1000;cpu_avg_core;1.172
data;compare;headless;1000;cpu_max_core;6.220
data;compare;headless;1000;cpu_avg_all;0.098
data;compare;headless;1000;cpu_max_all;0.518
data;compare;map only;1000;avg_ms;1.460
data;compare;map only;1000;worst_ms;5.630
data;compare;map only;1000;memory_mb;141.900
data;compare;map only;1000;cpu_avg_core;16.800
data;compare;map only;1000;cpu_max_core;20.300
data;compare;map only;1000;cpu_avg_all;1.400
data;compare;map only;1000;cpu_max_all;1.692
data;compare;with panels;1000;avg_ms;1.900
data;compare;with panels;1000;worst_ms;10.740
data;compare;with panels;1000;memory_mb;158.300
data;compare;with panels;1000;cpu_avg_core;21.200
data;compare;with panels;1000;cpu_max_core;25.000
data;compare;with panels;1000;cpu_avg_all;1.767
data;compare;with panels;1000;cpu_max_all;2.083
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.164
data;compare;headless;2000;worst_ms;2.745
data;compare;headless;2000;x_realtime;202.982
data;compare;headless;2000;memory_mb;77.238
data;compare;headless;2000;cpu_avg_core;1.249
data;compare;headless;2000;cpu_max_core;9.095
data;compare;headless;2000;cpu_avg_all;0.104
data;compare;headless;2000;cpu_max_all;0.758
data;compare;map only;2000;avg_ms;2.500
data;compare;map only;2000;worst_ms;6.680
data;compare;map only;2000;memory_mb;183.400
data;compare;map only;2000;cpu_avg_core;21.600
data;compare;map only;2000;cpu_max_core;31.200
data;compare;map only;2000;cpu_avg_all;1.800
data;compare;map only;2000;cpu_max_all;2.600
data;compare;with panels;2000;avg_ms;3.120
data;compare;with panels;2000;worst_ms;7.430
data;compare;with panels;2000;memory_mb;207.800
data;compare;with panels;2000;cpu_avg_core;27.300
data;compare;with panels;2000;cpu_max_core;32.200
data;compare;with panels;2000;cpu_avg_all;2.275
data;compare;with panels;2000;cpu_max_all;2.683
```

## 0.43, 2027-01-02 06:16, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.87 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 37 ms, worst tick 20.12 ms (budget 33.3), worst skip 64 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1100 ms, worst tick 3.05 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1643 ms, worst tick 6.23 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1623 ms, worst tick 3.64 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2514 ms, worst tick 7.37 ms (budget 33.3), worst skip 61 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 94 ms, worst tick 1.99 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 110 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 94 ms, worst tick 0.79 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 141 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 358 ms, worst tick 4.03 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 403 ms, worst tick 2.44 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 410 ms, worst tick 2.96 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 528 ms, worst tick 2.19 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 496 ms, worst tick 2.11 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 530 ms, worst tick 2.34 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 636 ms, worst tick 3.62 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 693 ms, worst tick 8.22 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 781 ms, worst tick 4.40 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 830 ms, worst tick 4.00 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1044 ms, worst tick 4.16 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 938 ms, worst tick 4.14 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 999 ms, worst tick 4.66 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 947 ms, worst tick 7.00 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 248 ms, worst tick 2.02 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 299 ms, worst tick 1.19 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 253 ms, worst tick 0.80 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 256 ms, worst tick 0.52 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1006 ms, worst tick 4.31 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1161 ms, worst tick 2.55 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1171 ms, worst tick 2.70 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1574 ms, worst tick 2.06 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1422 ms, worst tick 2.05 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1535 ms, worst tick 2.40 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1202 ms, worst tick 3.70 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 1972 ms, worst tick 8.26 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2251 ms, worst tick 4.55 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2404 ms, worst tick 4.23 ms (budget 33.3), worst skip 29 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3023 ms, worst tick 4.15 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2716 ms, worst tick 4.06 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3005 ms, worst tick 4.80 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2024 ms, worst tick 7.09 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;191.350
data;pathfinding;obstacle course;100;worst_ms;7.517
data;pathfinding;obstacle course;1000;total_ms;1573.156
data;pathfinding;obstacle course;1000;worst_ms;8.514
data;pathfinding;random layout;100;total_ms;212.420
data;pathfinding;random layout;100;worst_ms;7.644
data;pathfinding;random layout;1000;total_ms;1693.427
data;pathfinding;random layout;1000;worst_ms;9.055
data;pathfinding;cabin;100;total_ms;210.112
data;pathfinding;cabin;100;worst_ms;6.595
data;pathfinding;cabin;1000;total_ms;1983.912
data;pathfinding;cabin;1000;worst_ms;12.642
data;cascade;open ground;1000;blast_ms;0.394
data;cascade;open ground;1000;worst_ms;0.394
data;cascade;open ground;1000;total_ms;14.854
data;replanning;open ground;1000;worst_ms;0.186
data;replanning;open ground;1000;total_ms;17.461
data;cascade;open ground;10000;blast_ms;4.413
data;cascade;open ground;10000;worst_ms;4.413
data;cascade;open ground;10000;total_ms;226.042
data;replanning;open ground;10000;worst_ms;1.359
data;replanning;open ground;10000;total_ms;237.274
data;cascade with paths;obstacle course;1000;blast_ms;0.668
data;cascade with paths;obstacle course;1000;worst_ms;7.094
data;cascade with paths;obstacle course;1000;total_ms;121.381
data;replanning;obstacle course;1000;worst_ms;6.165
data;replanning;obstacle course;1000;total_ms;127.145
data;cascade with paths;obstacle course;2000;blast_ms;1.435
data;cascade with paths;obstacle course;2000;worst_ms;7.447
data;cascade with paths;obstacle course;2000;total_ms;238.551
data;replanning;obstacle course;2000;worst_ms;7.922
data;replanning;obstacle course;2000;total_ms;245.197
data;cascade with paths;random layout;1000;blast_ms;0.676
data;cascade with paths;random layout;1000;worst_ms;12.803
data;cascade with paths;random layout;1000;total_ms;172.095
data;replanning;random layout;1000;worst_ms;7.453
data;replanning;random layout;1000;total_ms;135.262
data;cascade with paths;random layout;2000;blast_ms;1.408
data;cascade with paths;random layout;2000;worst_ms;12.796
data;cascade with paths;random layout;2000;total_ms;289.751
data;replanning;random layout;2000;worst_ms;8.745
data;replanning;random layout;2000;total_ms;275.645
data;cascade with paths;cabin;1000;blast_ms;1.879
data;cascade with paths;cabin;1000;worst_ms;7.093
data;cascade with paths;cabin;1000;total_ms;37.357
data;replanning;cabin;1000;worst_ms;6.451
data;replanning;cabin;1000;total_ms;31.181
data;cascade with paths;cabin;2000;blast_ms;3.881
data;cascade with paths;cabin;2000;worst_ms;7.146
data;cascade with paths;cabin;2000;total_ms;73.825
data;replanning;cabin;2000;worst_ms;6.997
data;replanning;cabin;2000;total_ms;68.789
data;route cap;obstacle course;4;worst_ms;6.069
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.666
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;7.160
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;14.525
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;28.422
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;29.284
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;45.723
data;rift check;obstacle course;1000;loop_10min_ms;466.023
data;route cap;random layout;4;worst_ms;11.219
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;11.502
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;13.491
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;40.077
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;45.541
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;40.971
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;44.982
data;rift check;random layout;1000;loop_10min_ms;456.077
data;route cap;cabin;4;worst_ms;7.241
data;route cap;cabin;4;last_up_s;6.867
data;route cap;cabin;8;worst_ms;7.891
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;7.130
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;8.009
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;7.980
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;8.533
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;43.790
data;rift check;cabin;1000;loop_10min_ms;453.878
viewer 1000, open ground: average frame 0.94 ms, 99th percentile 1.77 ms, worst 2.62 ms, holds
viewer 2000, open ground: average frame 1.79 ms, 99th percentile 3.03 ms, worst 4.63 ms, holds
viewer 1000, obstacle course: average frame 1.2 ms, 99th percentile 2.75 ms, worst 4.02 ms, holds
viewer 1000, random layout: average frame 1.36 ms, 99th percentile 3.34 ms, worst 4.79 ms, holds
viewer 2000, obstacle course: average frame 1.94 ms, 99th percentile 4.23 ms, worst 5.71 ms, holds
viewer 2000, random layout: average frame 2.45 ms, 99th percentile 5.49 ms, worst 6.32 ms, holds
viewer as written, level A: average frame 0.29 ms, 99th percentile 0.72 ms, worst 1.14 ms, holds
viewer as written, level B: average frame 0.29 ms, 99th percentile 0.62 ms, worst 1.45 ms, holds
viewer as written, level C: average frame 0.28 ms, 99th percentile 0.54 ms, worst 0.92 ms, holds
viewer as written, level G: average frame 0.5 ms, 99th percentile 0.79 ms, worst 1.21 ms, holds
data;big bomb;headless;1000;tick_worst_ms;1.904
data;big bomb;headless;1000;cpu_avg_core;0.208
data;big bomb;headless;1000;cpu_max_core;3.123
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.742
data;big bomb;map only;1000;frame_worst_ms;9.620
data;big bomb;map only;1000;cpu_avg_core;30.800
data;big bomb;map only;1000;cpu_max_core;42.200
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.073
data;compare;headless;1000;worst_ms;2.239
data;compare;headless;1000;x_realtime;456.194
data;compare;headless;1000;memory_mb;46.998
data;compare;headless;1000;cpu_avg_core;0.156
data;compare;headless;1000;cpu_max_core;1.517
data;compare;headless;1000;cpu_avg_all;0.013
data;compare;headless;1000;cpu_max_all;0.126
data;compare;map only;1000;avg_ms;1.440
data;compare;map only;1000;worst_ms;4.310
data;compare;map only;1000;memory_mb;140.200
data;compare;map only;1000;cpu_avg_core;15.600
data;compare;map only;1000;cpu_max_core;20.300
data;compare;map only;1000;cpu_avg_all;1.300
data;compare;map only;1000;cpu_max_all;1.692
data;compare;with panels;1000;avg_ms;1.940
data;compare;with panels;1000;worst_ms;4.730
data;compare;with panels;1000;memory_mb;157.500
data;compare;with panels;1000;cpu_avg_core;19.100
data;compare;with panels;1000;cpu_max_core;27.700
data;compare;with panels;1000;cpu_avg_all;1.592
data;compare;with panels;1000;cpu_max_all;2.308
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.163
data;compare;headless;2000;worst_ms;2.762
data;compare;headless;2000;x_realtime;204.624
data;compare;headless;2000;memory_mb;76.816
data;compare;headless;2000;cpu_avg_core;0.703
data;compare;headless;2000;cpu_max_core;3.109
data;compare;headless;2000;cpu_avg_all;0.059
data;compare;headless;2000;cpu_max_all;0.259
data;compare;map only;2000;avg_ms;2.530
data;compare;map only;2000;worst_ms;7.290
data;compare;map only;2000;memory_mb;183.100
data;compare;map only;2000;cpu_avg_core;23.700
data;compare;map only;2000;cpu_max_core;31.200
data;compare;map only;2000;cpu_avg_all;1.975
data;compare;map only;2000;cpu_max_all;2.600
data;compare;with panels;2000;avg_ms;3.230
data;compare;with panels;2000;worst_ms;7.700
data;compare;with panels;2000;memory_mb;200.800
data;compare;with panels;2000;cpu_avg_core;26.800
data;compare;with panels;2000;cpu_max_core;33.800
data;compare;with panels;2000;cpu_avg_all;2.233
data;compare;with panels;2000;cpu_max_all;2.817
```

## 0.44, 2027-01-02 06:45, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.87 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 39 ms, worst tick 20.87 ms (budget 33.3), worst skip 63 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1096 ms, worst tick 3.04 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1635 ms, worst tick 6.19 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1616 ms, worst tick 3.64 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2488 ms, worst tick 7.52 ms (budget 33.3), worst skip 58 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 93 ms, worst tick 2.29 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 111 ms, worst tick 0.37 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 95 ms, worst tick 0.95 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 136 ms, worst tick 0.52 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 360 ms, worst tick 4.05 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 404 ms, worst tick 2.45 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 402 ms, worst tick 2.93 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 539 ms, worst tick 2.05 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 474 ms, worst tick 2.10 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 523 ms, worst tick 2.38 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 635 ms, worst tick 3.62 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 685 ms, worst tick 8.38 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 779 ms, worst tick 4.76 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 830 ms, worst tick 4.01 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1049 ms, worst tick 4.25 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 906 ms, worst tick 4.04 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1009 ms, worst tick 4.74 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 948 ms, worst tick 7.07 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 251 ms, worst tick 2.18 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 301 ms, worst tick 1.10 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 248 ms, worst tick 0.80 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 7 ms, worst tick 0.03 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 265 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 999 ms, worst tick 4.47 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1142 ms, worst tick 2.43 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1172 ms, worst tick 2.94 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1554 ms, worst tick 2.16 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1415 ms, worst tick 2.05 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1543 ms, worst tick 2.36 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1202 ms, worst tick 3.59 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 1985 ms, worst tick 8.23 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2269 ms, worst tick 4.41 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2411 ms, worst tick 4.13 ms (budget 33.3), worst skip 29 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3019 ms, worst tick 4.15 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2709 ms, worst tick 4.07 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3046 ms, worst tick 4.78 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2045 ms, worst tick 7.26 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;202.528
data;pathfinding;obstacle course;100;worst_ms;8.709
data;pathfinding;obstacle course;1000;total_ms;1541.948
data;pathfinding;obstacle course;1000;worst_ms;8.457
data;pathfinding;random layout;100;total_ms;209.117
data;pathfinding;random layout;100;worst_ms;7.419
data;pathfinding;random layout;1000;total_ms;1699.438
data;pathfinding;random layout;1000;worst_ms;9.032
data;pathfinding;cabin;100;total_ms;207.737
data;pathfinding;cabin;100;worst_ms;6.610
data;pathfinding;cabin;1000;total_ms;1934.329
data;pathfinding;cabin;1000;worst_ms;11.348
data;cascade;open ground;1000;blast_ms;0.394
data;cascade;open ground;1000;worst_ms;0.394
data;cascade;open ground;1000;total_ms;15.017
data;replanning;open ground;1000;worst_ms;0.110
data;replanning;open ground;1000;total_ms;17.093
data;cascade;open ground;10000;blast_ms;4.446
data;cascade;open ground;10000;worst_ms;4.446
data;cascade;open ground;10000;total_ms;187.357
data;replanning;open ground;10000;worst_ms;1.455
data;replanning;open ground;10000;total_ms;231.426
data;cascade with paths;obstacle course;1000;blast_ms;0.641
data;cascade with paths;obstacle course;1000;worst_ms;7.464
data;cascade with paths;obstacle course;1000;total_ms;123.339
data;replanning;obstacle course;1000;worst_ms;6.086
data;replanning;obstacle course;1000;total_ms;128.886
data;cascade with paths;obstacle course;2000;blast_ms;1.340
data;cascade with paths;obstacle course;2000;worst_ms;7.194
data;cascade with paths;obstacle course;2000;total_ms;234.832
data;replanning;obstacle course;2000;worst_ms;7.745
data;replanning;obstacle course;2000;total_ms;241.282
data;cascade with paths;random layout;1000;blast_ms;0.633
data;cascade with paths;random layout;1000;worst_ms;12.728
data;cascade with paths;random layout;1000;total_ms;176.953
data;replanning;random layout;1000;worst_ms;7.508
data;replanning;random layout;1000;total_ms;132.039
data;cascade with paths;random layout;2000;blast_ms;1.247
data;cascade with paths;random layout;2000;worst_ms;12.635
data;cascade with paths;random layout;2000;total_ms;281.049
data;replanning;random layout;2000;worst_ms;8.547
data;replanning;random layout;2000;total_ms;276.845
data;cascade with paths;cabin;1000;blast_ms;1.907
data;cascade with paths;cabin;1000;worst_ms;7.038
data;cascade with paths;cabin;1000;total_ms;37.695
data;replanning;cabin;1000;worst_ms;6.698
data;replanning;cabin;1000;total_ms;31.781
data;cascade with paths;cabin;2000;blast_ms;3.922
data;cascade with paths;cabin;2000;worst_ms;7.473
data;cascade with paths;cabin;2000;total_ms;74.590
data;replanning;cabin;2000;worst_ms;6.917
data;replanning;cabin;2000;total_ms;68.605
data;route cap;obstacle course;4;worst_ms;6.421
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.694
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;7.247
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;14.753
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;29.178
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;29.597
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;45.143
data;rift check;obstacle course;1000;loop_10min_ms;446.941
data;route cap;random layout;4;worst_ms;11.221
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;12.940
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;12.645
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;35.288
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;41.212
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;41.211
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;45.450
data;rift check;random layout;1000;loop_10min_ms;449.884
data;route cap;cabin;4;worst_ms;7.968
data;route cap;cabin;4;last_up_s;6.867
data;route cap;cabin;8;worst_ms;7.896
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;8.092
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;8.044
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;8.189
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;7.858
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;44.056
data;rift check;cabin;1000;loop_10min_ms;471.628
viewer 1000, open ground: average frame 0.98 ms, 99th percentile 1.9 ms, worst 3.22 ms, holds
viewer 2000, open ground: average frame 1.83 ms, 99th percentile 3.33 ms, worst 5.68 ms, holds
viewer 1000, obstacle course: average frame 1.2 ms, 99th percentile 2.8 ms, worst 4.65 ms, holds
viewer 1000, random layout: average frame 1.42 ms, 99th percentile 3.49 ms, worst 7.92 ms, holds
viewer 2000, obstacle course: average frame 2.01 ms, 99th percentile 4.3 ms, worst 5.65 ms, holds
viewer 2000, random layout: average frame 2.56 ms, 99th percentile 5.74 ms, worst 6.51 ms, holds
viewer as written, level A: average frame 0.29 ms, 99th percentile 0.74 ms, worst 1.44 ms, holds
viewer as written, level B: average frame 0.27 ms, 99th percentile 0.43 ms, worst 0.91 ms, holds
viewer as written, level C: average frame 0.28 ms, 99th percentile 0.48 ms, worst 1.9 ms, holds
viewer as written, level G: average frame 0.51 ms, 99th percentile 0.77 ms, worst 1.29 ms, holds
data;big bomb;headless;1000;tick_worst_ms;1.819
data;big bomb;headless;1000;cpu_avg_core;0.364
data;big bomb;headless;1000;cpu_max_core;4.557
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.755
data;big bomb;map only;1000;frame_worst_ms;10.120
data;big bomb;map only;1000;cpu_avg_core;31.700
data;big bomb;map only;1000;cpu_max_core;45.300
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.078
data;compare;headless;1000;worst_ms;2.220
data;compare;headless;1000;x_realtime;430.067
data;compare;headless;1000;memory_mb;46.969
data;compare;headless;1000;cpu_avg_core;0.234
data;compare;headless;1000;cpu_max_core;3.085
data;compare;headless;1000;cpu_avg_all;0.020
data;compare;headless;1000;cpu_max_all;0.257
data;compare;map only;1000;avg_ms;1.400
data;compare;map only;1000;worst_ms;6.200
data;compare;map only;1000;memory_mb;142.300
data;compare;map only;1000;cpu_avg_core;14.700
data;compare;map only;1000;cpu_max_core;21.500
data;compare;map only;1000;cpu_avg_all;1.225
data;compare;map only;1000;cpu_max_all;1.792
data;compare;with panels;1000;avg_ms;1.900
data;compare;with panels;1000;worst_ms;5.530
data;compare;with panels;1000;memory_mb;158.500
data;compare;with panels;1000;cpu_avg_core;22.300
data;compare;with panels;1000;cpu_max_core;29.300
data;compare;with panels;1000;cpu_avg_all;1.858
data;compare;with panels;1000;cpu_max_all;2.442
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.165
data;compare;headless;2000;worst_ms;2.849
data;compare;headless;2000;x_realtime;202.257
data;compare;headless;2000;memory_mb;76.861
data;compare;headless;2000;cpu_avg_core;1.015
data;compare;headless;2000;cpu_max_core;7.585
data;compare;headless;2000;cpu_avg_all;0.085
data;compare;headless;2000;cpu_max_all;0.632
data;compare;map only;2000;avg_ms;2.570
data;compare;map only;2000;worst_ms;6.730
data;compare;map only;2000;memory_mb;183.700
data;compare;map only;2000;cpu_avg_core;23.700
data;compare;map only;2000;cpu_max_core;34.300
data;compare;map only;2000;cpu_avg_all;1.975
data;compare;map only;2000;cpu_max_all;2.858
data;compare;with panels;2000;avg_ms;3.110
data;compare;with panels;2000;worst_ms;7.670
data;compare;with panels;2000;memory_mb;202.900
data;compare;with panels;2000;cpu_avg_core;27.500
data;compare;with panels;2000;cpu_max_core;35.300
data;compare;with panels;2000;cpu_avg_all;2.292
data;compare;with panels;2000;cpu_max_all;2.942
```

## 0.45, 2027-01-02 07:24, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 2.02 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 38 ms, worst tick 20.61 ms (budget 33.3), worst skip 65 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1120 ms, worst tick 3.15 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1663 ms, worst tick 6.21 ms (budget 33.3), worst skip 56 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1659 ms, worst tick 3.67 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2582 ms, worst tick 7.63 ms (budget 33.3), worst skip 58 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 94 ms, worst tick 2.12 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 114 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 94 ms, worst tick 0.79 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 141 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 365 ms, worst tick 4.32 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 407 ms, worst tick 2.49 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 411 ms, worst tick 3.05 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 560 ms, worst tick 2.14 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 500 ms, worst tick 2.09 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 561 ms, worst tick 2.40 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 650 ms, worst tick 3.57 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 698 ms, worst tick 8.18 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 801 ms, worst tick 4.49 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 839 ms, worst tick 4.20 ms (budget 33.3), worst skip 21 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1110 ms, worst tick 4.40 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 964 ms, worst tick 4.20 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1069 ms, worst tick 4.68 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 971 ms, worst tick 7.21 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 249 ms, worst tick 2.33 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 314 ms, worst tick 1.27 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 253 ms, worst tick 0.81 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 3 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 8 ms, worst tick 0.03 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 269 ms, worst tick 0.54 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1018 ms, worst tick 4.05 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1163 ms, worst tick 2.53 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1178 ms, worst tick 2.78 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1681 ms, worst tick 2.14 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1499 ms, worst tick 2.03 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1648 ms, worst tick 2.35 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1242 ms, worst tick 3.77 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 2002 ms, worst tick 8.26 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2318 ms, worst tick 4.36 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2451 ms, worst tick 4.28 ms (budget 33.3), worst skip 29 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3250 ms, worst tick 4.24 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 2883 ms, worst tick 4.26 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3191 ms, worst tick 4.62 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2116 ms, worst tick 7.07 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;201.079
data;pathfinding;obstacle course;100;worst_ms;7.979
data;pathfinding;obstacle course;1000;total_ms;1588.824
data;pathfinding;obstacle course;1000;worst_ms;8.570
data;pathfinding;random layout;100;total_ms;228.709
data;pathfinding;random layout;100;worst_ms;7.822
data;pathfinding;random layout;1000;total_ms;1758.608
data;pathfinding;random layout;1000;worst_ms;9.066
data;pathfinding;cabin;100;total_ms;214.763
data;pathfinding;cabin;100;worst_ms;6.852
data;pathfinding;cabin;1000;total_ms;2037.653
data;pathfinding;cabin;1000;worst_ms;10.949
data;cascade;open ground;1000;blast_ms;0.400
data;cascade;open ground;1000;worst_ms;0.400
data;cascade;open ground;1000;total_ms;15.230
data;replanning;open ground;1000;worst_ms;0.092
data;replanning;open ground;1000;total_ms;16.976
data;cascade;open ground;10000;blast_ms;3.732
data;cascade;open ground;10000;worst_ms;3.732
data;cascade;open ground;10000;total_ms;183.059
data;replanning;open ground;10000;worst_ms;1.127
data;replanning;open ground;10000;total_ms;230.268
data;cascade with paths;obstacle course;1000;blast_ms;0.629
data;cascade with paths;obstacle course;1000;worst_ms;7.714
data;cascade with paths;obstacle course;1000;total_ms;126.631
data;replanning;obstacle course;1000;worst_ms;6.191
data;replanning;obstacle course;1000;total_ms;131.124
data;cascade with paths;obstacle course;2000;blast_ms;1.306
data;cascade with paths;obstacle course;2000;worst_ms;8.506
data;cascade with paths;obstacle course;2000;total_ms;241.005
data;replanning;obstacle course;2000;worst_ms;8.012
data;replanning;obstacle course;2000;total_ms;252.634
data;cascade with paths;random layout;1000;blast_ms;0.622
data;cascade with paths;random layout;1000;worst_ms;13.264
data;cascade with paths;random layout;1000;total_ms;175.700
data;replanning;random layout;1000;worst_ms;7.794
data;replanning;random layout;1000;total_ms;136.015
data;cascade with paths;random layout;2000;blast_ms;1.492
data;cascade with paths;random layout;2000;worst_ms;13.884
data;cascade with paths;random layout;2000;total_ms;296.408
data;replanning;random layout;2000;worst_ms;8.954
data;replanning;random layout;2000;total_ms;284.539
data;cascade with paths;cabin;1000;blast_ms;1.895
data;cascade with paths;cabin;1000;worst_ms;7.377
data;cascade with paths;cabin;1000;total_ms;38.403
data;replanning;cabin;1000;worst_ms;6.674
data;replanning;cabin;1000;total_ms;31.959
data;cascade with paths;cabin;2000;blast_ms;3.927
data;cascade with paths;cabin;2000;worst_ms;7.241
data;cascade with paths;cabin;2000;total_ms;78.347
data;replanning;cabin;2000;worst_ms;7.249
data;replanning;cabin;2000;total_ms;70.490
data;route cap;obstacle course;4;worst_ms;6.162
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.864
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;7.753
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;14.935
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;29.240
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;32.816
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;44.991
data;rift check;obstacle course;1000;loop_10min_ms;450.970
data;rocks;obstacle course;1000;worst_ms;10.101
data;rocks;obstacle course;1000;total_ms;1234.735
data;route cap;random layout;4;worst_ms;11.823
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;11.825
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;13.643
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;39.711
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;47.757
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;48.633
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;45.393
data;rift check;random layout;1000;loop_10min_ms;471.465
data;rocks;random layout;1000;worst_ms;15.312
data;rocks;random layout;1000;total_ms;1193.801
data;route cap;cabin;4;worst_ms;7.251
data;route cap;cabin;4;last_up_s;6.867
data;route cap;cabin;8;worst_ms;8.275
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;7.425
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;8.269
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;8.709
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;9.017
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;44.739
data;rift check;cabin;1000;loop_10min_ms;453.009
data;rocks;cabin;1000;worst_ms;16.278
data;rocks;cabin;1000;total_ms;1523.588
viewer 1000, open ground: average frame 0.94 ms, 99th percentile 1.81 ms, worst 2.47 ms, holds
viewer 2000, open ground: average frame 1.8 ms, 99th percentile 3.24 ms, worst 4.4 ms, holds
viewer 1000, obstacle course: average frame 1.23 ms, 99th percentile 3.07 ms, worst 5.39 ms, holds
viewer 1000, random layout: average frame 1.42 ms, 99th percentile 3.67 ms, worst 4.29 ms, holds
viewer 2000, obstacle course: average frame 2.11 ms, 99th percentile 4.74 ms, worst 6.47 ms, holds
viewer 2000, random layout: average frame 2.48 ms, 99th percentile 5.58 ms, worst 6.8 ms, holds
viewer as written, level A: average frame 0.3 ms, 99th percentile 0.83 ms, worst 1.34 ms, holds
viewer as written, level B: average frame 0.27 ms, 99th percentile 0.6 ms, worst 1.12 ms, holds
viewer as written, level C: average frame 0.28 ms, 99th percentile 0.52 ms, worst 1.03 ms, holds
viewer as written, level G: average frame 0.5 ms, 99th percentile 0.75 ms, worst 1.33 ms, holds
data;big bomb;headless;1000;tick_worst_ms;1.883
data;big bomb;headless;1000;cpu_avg_core;1.510
data;big bomb;headless;1000;cpu_max_core;7.577
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.730
data;big bomb;map only;1000;frame_worst_ms;11.860
data;big bomb;map only;1000;cpu_avg_core;31.900
data;big bomb;map only;1000;cpu_max_core;42.100
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.077
data;compare;headless;1000;worst_ms;2.300
data;compare;headless;1000;x_realtime;432.576
data;compare;headless;1000;memory_mb;46.756
data;compare;headless;1000;cpu_avg_core;0.625
data;compare;headless;1000;cpu_max_core;7.573
data;compare;headless;1000;cpu_avg_all;0.052
data;compare;headless;1000;cpu_max_all;0.631
data;compare;map only;1000;avg_ms;1.390
data;compare;map only;1000;worst_ms;14.130
data;compare;map only;1000;memory_mb;141.400
data;compare;map only;1000;cpu_avg_core;16.200
data;compare;map only;1000;cpu_max_core;20.000
data;compare;map only;1000;cpu_avg_all;1.350
data;compare;map only;1000;cpu_max_all;1.667
data;compare;with panels;1000;avg_ms;1.890
data;compare;with panels;1000;worst_ms;4.860
data;compare;with panels;1000;memory_mb;157.800
data;compare;with panels;1000;cpu_avg_core;21.200
data;compare;with panels;1000;cpu_max_core;26.600
data;compare;with panels;1000;cpu_avg_all;1.767
data;compare;with panels;1000;cpu_max_all;2.217
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.173
data;compare;headless;2000;worst_ms;2.819
data;compare;headless;2000;x_realtime;192.141
data;compare;headless;2000;memory_mb;77.373
data;compare;headless;2000;cpu_avg_core;1.718
data;compare;headless;2000;cpu_max_core;10.442
data;compare;headless;2000;cpu_avg_all;0.143
data;compare;headless;2000;cpu_max_all;0.870
data;compare;map only;2000;avg_ms;2.530
data;compare;map only;2000;worst_ms;8.630
data;compare;map only;2000;memory_mb;181.700
data;compare;map only;2000;cpu_avg_core;24.300
data;compare;map only;2000;cpu_max_core;31.200
data;compare;map only;2000;cpu_avg_all;2.025
data;compare;map only;2000;cpu_max_all;2.600
data;compare;with panels;2000;avg_ms;3.160
data;compare;with panels;2000;worst_ms;7.740
data;compare;with panels;2000;memory_mb;199.500
data;compare;with panels;2000;cpu_avg_core;28.100
data;compare;with panels;2000;cpu_max_core;39.900
data;compare;with panels;2000;cpu_avg_all;2.342
data;compare;with panels;2000;cpu_max_all;3.325
```

## 0.46, 2027-01-02 12:44, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 5 ms, worst tick 1.86 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 40 ms, worst tick 20.03 ms (budget 33.3), worst skip 71 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1241 ms, worst tick 3.01 ms (budget 33.3), worst skip 25 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1748 ms, worst tick 6.13 ms (budget 33.3), worst skip 60 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1731 ms, worst tick 4.11 ms (budget 33.3), worst skip 31 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 3010 ms, worst tick 8.50 ms (budget 33.3), worst skip 58 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 96 ms, worst tick 2.08 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 114 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 95 ms, worst tick 0.86 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.04 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 144 ms, worst tick 0.51 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd: build 368 ms, worst tick 4.03 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 435 ms, worst tick 3.44 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 423 ms, worst tick 9.60 ms (budget 33.3), worst skip 20 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 701 ms, worst tick 2.04 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd: build 612 ms, worst tick 2.07 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd: build 605 ms, worst tick 2.36 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 683 ms, worst tick 3.59 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd: build 704 ms, worst tick 8.31 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 813 ms, worst tick 4.49 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 870 ms, worst tick 4.29 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1167 ms, worst tick 4.26 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd: build 983 ms, worst tick 4.04 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd: build 1111 ms, worst tick 4.62 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 1027 ms, worst tick 7.43 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 250 ms, worst tick 2.70 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 312 ms, worst tick 1.14 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 254 ms, worst tick 0.90 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.02 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 8 ms, worst tick 0.01 ms (budget 33.3), worst skip 0 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 276 ms, worst tick 0.51 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Level A - Crossroads with a crowd, 3 days: build 1045 ms, worst tick 4.35 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1174 ms, worst tick 2.51 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1209 ms, worst tick 2.79 ms (budget 33.3), worst skip 18 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1782 ms, worst tick 2.09 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 2 - Don't touch with a crowd, 3 days: build 1675 ms, worst tick 2.07 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 1711 ms, worst tick 2.48 ms (budget 33.3), worst skip 5 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1399 ms, worst tick 3.78 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 2000, Level A - Crossroads with a crowd, 3 days: build 2053 ms, worst tick 8.32 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2351 ms, worst tick 4.43 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2484 ms, worst tick 7.38 ms (budget 33.3), worst skip 30 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3387 ms, worst tick 4.51 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 2 - Don't touch with a crowd, 3 days: build 3384 ms, worst tick 4.12 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 3 - Borrow a body with a crowd, 3 days: build 3322 ms, worst tick 4.88 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2172 ms, worst tick 7.20 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;209.279
data;pathfinding;obstacle course;100;worst_ms;9.005
data;pathfinding;obstacle course;1000;total_ms;1645.097
data;pathfinding;obstacle course;1000;worst_ms;8.758
data;pathfinding;random layout;100;total_ms;222.554
data;pathfinding;random layout;100;worst_ms;8.525
data;pathfinding;random layout;1000;total_ms;1815.212
data;pathfinding;random layout;1000;worst_ms;9.563
data;pathfinding;cabin;100;total_ms;220.073
data;pathfinding;cabin;100;worst_ms;6.978
data;pathfinding;cabin;1000;total_ms;2141.631
data;pathfinding;cabin;1000;worst_ms;12.235
data;cascade;open ground;1000;blast_ms;0.392
data;cascade;open ground;1000;worst_ms;0.392
data;cascade;open ground;1000;total_ms;15.037
data;replanning;open ground;1000;worst_ms;0.110
data;replanning;open ground;1000;total_ms;17.315
data;cascade;open ground;10000;blast_ms;4.228
data;cascade;open ground;10000;worst_ms;4.228
data;cascade;open ground;10000;total_ms;188.693
data;replanning;open ground;10000;worst_ms;1.304
data;replanning;open ground;10000;total_ms;238.878
data;cascade with paths;obstacle course;1000;blast_ms;0.759
data;cascade with paths;obstacle course;1000;worst_ms;8.084
data;cascade with paths;obstacle course;1000;total_ms;127.462
data;replanning;obstacle course;1000;worst_ms;6.219
data;replanning;obstacle course;1000;total_ms;134.465
data;cascade with paths;obstacle course;2000;blast_ms;1.317
data;cascade with paths;obstacle course;2000;worst_ms;8.339
data;cascade with paths;obstacle course;2000;total_ms;257.239
data;replanning;obstacle course;2000;worst_ms;8.205
data;replanning;obstacle course;2000;total_ms;267.860
data;cascade with paths;random layout;1000;blast_ms;0.685
data;cascade with paths;random layout;1000;worst_ms;13.630
data;cascade with paths;random layout;1000;total_ms;179.745
data;replanning;random layout;1000;worst_ms;18.377
data;replanning;random layout;1000;total_ms;152.163
data;cascade with paths;random layout;2000;blast_ms;1.387
data;cascade with paths;random layout;2000;worst_ms;13.768
data;cascade with paths;random layout;2000;total_ms;306.817
data;replanning;random layout;2000;worst_ms;11.867
data;replanning;random layout;2000;total_ms;302.853
data;cascade with paths;cabin;1000;blast_ms;1.933
data;cascade with paths;cabin;1000;worst_ms;7.707
data;cascade with paths;cabin;1000;total_ms;40.678
data;replanning;cabin;1000;worst_ms;7.271
data;replanning;cabin;1000;total_ms;34.045
data;cascade with paths;cabin;2000;blast_ms;4.431
data;cascade with paths;cabin;2000;worst_ms;7.786
data;cascade with paths;cabin;2000;total_ms;77.783
data;replanning;cabin;2000;worst_ms;7.369
data;replanning;cabin;2000;total_ms;71.354
data;route cap;obstacle course;4;worst_ms;7.438
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;7.120
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;8.105
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;17.705
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;30.065
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;36.900
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;51.081
data;rift check;obstacle course;1000;loop_10min_ms;479.265
data;rocks;obstacle course;1000;worst_ms;10.443
data;rocks;obstacle course;1000;total_ms;1267.187
data;route cap;random layout;4;worst_ms;11.780
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;12.069
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;13.454
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;39.619
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;43.876
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;61.394
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;52.655
data;rift check;random layout;1000;loop_10min_ms;476.045
data;rocks;random layout;1000;worst_ms;13.618
data;rocks;random layout;1000;total_ms;1302.669
data;route cap;cabin;4;worst_ms;7.439
data;route cap;cabin;4;last_up_s;6.867
data;route cap;cabin;8;worst_ms;10.935
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;7.473
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;9.429
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;9.482
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;10.277
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;50.295
data;rift check;cabin;1000;loop_10min_ms;489.178
data;rocks;cabin;1000;worst_ms;18.478
data;rocks;cabin;1000;total_ms;1606.361
viewer 1000, open ground: average frame 1.39 ms, 99th percentile 3.6 ms, worst 66.47 ms, holds
viewer 2000, open ground: average frame 2.81 ms, 99th percentile 5.9 ms, worst 125.31 ms, holds
viewer 1000, obstacle course: average frame 1.44 ms, 99th percentile 2.99 ms, worst 66.38 ms, holds
viewer 1000, random layout: average frame 1.87 ms, 99th percentile 6.62 ms, worst 7.66 ms, holds
viewer 2000, obstacle course: average frame 2.64 ms, 99th percentile 7.44 ms, worst 8.01 ms, holds
viewer 2000, random layout: average frame 2.9 ms, 99th percentile 6.23 ms, worst 7.67 ms, holds
viewer as written, level A: average frame 0.45 ms, 99th percentile 1.11 ms, worst 1.75 ms, holds
viewer as written, level B: average frame 0.45 ms, 99th percentile 1.09 ms, worst 1.15 ms, holds
viewer as written, level C: average frame 0.46 ms, 99th percentile 1.07 ms, worst 1.48 ms, holds
viewer as written, level G: average frame 0.62 ms, 99th percentile 1.59 ms, worst 2.57 ms, holds
data;big bomb;headless;1000;tick_worst_ms;1.817
data;big bomb;headless;1000;cpu_avg_core;0.521
data;big bomb;headless;1000;cpu_max_core;6.064
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;2.091
data;big bomb;map only;1000;frame_worst_ms;12.270
data;big bomb;map only;1000;cpu_avg_core;32.700
data;big bomb;map only;1000;cpu_max_core;52.200
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.079
data;compare;headless;1000;worst_ms;2.365
data;compare;headless;1000;x_realtime;420.867
data;compare;headless;1000;memory_mb;46.608
data;compare;headless;1000;cpu_avg_core;0.625
data;compare;headless;1000;cpu_max_core;2.995
data;compare;headless;1000;cpu_avg_all;0.052
data;compare;headless;1000;cpu_max_all;0.250
data;compare;map only;1000;avg_ms;1.820
data;compare;map only;1000;worst_ms;9.650
data;compare;map only;1000;memory_mb;136.500
data;compare;map only;1000;cpu_avg_core;19.300
data;compare;map only;1000;cpu_max_core;25.000
data;compare;map only;1000;cpu_avg_all;1.608
data;compare;map only;1000;cpu_max_all;2.083
data;compare;with panels;1000;avg_ms;2.430
data;compare;with panels;1000;worst_ms;9.920
data;compare;with panels;1000;memory_mb;155.700
data;compare;with panels;1000;cpu_avg_core;22.200
data;compare;with panels;1000;cpu_max_core;28.100
data;compare;with panels;1000;cpu_avg_all;1.850
data;compare;with panels;1000;cpu_max_all;2.342
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.180
data;compare;headless;2000;worst_ms;2.928
data;compare;headless;2000;x_realtime;185.664
data;compare;headless;2000;memory_mb;76.988
data;compare;headless;2000;cpu_avg_core;1.952
data;compare;headless;2000;cpu_max_core;23.401
data;compare;headless;2000;cpu_avg_all;0.163
data;compare;headless;2000;cpu_max_all;1.950
data;compare;map only;2000;avg_ms;3.180
data;compare;map only;2000;worst_ms;9.520
data;compare;map only;2000;memory_mb;180.000
data;compare;map only;2000;cpu_avg_core;24.900
data;compare;map only;2000;cpu_max_core;33.900
data;compare;map only;2000;cpu_avg_all;2.075
data;compare;map only;2000;cpu_max_all;2.825
data;compare;with panels;2000;avg_ms;3.660
data;compare;with panels;2000;worst_ms;10.070
data;compare;with panels;2000;memory_mb;205.900
data;compare;with panels;2000;cpu_avg_core;28.400
data;compare;with panels;2000;cpu_max_core;35.500
data;compare;with panels;2000;cpu_avg_all;2.367
data;compare;with panels;2000;cpu_max_all;2.958
```

## 0.47, 2027-01-02 13:22, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.77 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 36 ms, worst tick 19.93 ms (budget 33.3), worst skip 64 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1122 ms, worst tick 3.03 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1671 ms, worst tick 5.88 ms (budget 33.3), worst skip 54 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1675 ms, worst tick 3.84 ms (budget 33.3), worst skip 28 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2552 ms, worst tick 7.45 ms (budget 33.3), worst skip 59 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 93 ms, worst tick 1.88 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 109 ms, worst tick 0.37 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 92 ms, worst tick 0.83 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.13 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.08 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 4 ms, worst tick 0.05 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 143 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 1000, Level A - Crossroads with a crowd: build 376 ms, worst tick 3.94 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 401 ms, worst tick 2.53 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 406 ms, worst tick 2.78 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 582 ms, worst tick 1.88 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 667 ms, worst tick 3.58 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 2000, Level A - Crossroads with a crowd: build 691 ms, worst tick 8.28 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 801 ms, worst tick 4.39 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 836 ms, worst tick 4.16 ms (budget 33.3), worst skip 21 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1122 ms, worst tick 4.06 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 967 ms, worst tick 7.00 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 257 ms, worst tick 2.04 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 304 ms, worst tick 1.13 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 250 ms, worst tick 0.82 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 3 ms, worst tick 0.08 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.08 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 8 ms, worst tick 0.36 ms (budget 33.3), worst skip 3 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 267 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 1000, Level A - Crossroads with a crowd, 3 days: build 1006 ms, worst tick 3.73 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1156 ms, worst tick 2.51 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1172 ms, worst tick 2.86 ms (budget 33.3), worst skip 17 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1735 ms, worst tick 2.16 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1233 ms, worst tick 3.69 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 2000, Level A - Crossroads with a crowd, 3 days: build 1970 ms, worst tick 8.52 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2297 ms, worst tick 4.45 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2451 ms, worst tick 4.97 ms (budget 33.3), worst skip 39 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3368 ms, worst tick 4.12 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2158 ms, worst tick 7.18 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;203.012
data;pathfinding;obstacle course;100;worst_ms;8.069
data;pathfinding;obstacle course;1000;total_ms;1656.472
data;pathfinding;obstacle course;1000;worst_ms;8.746
data;pathfinding;random layout;100;total_ms;264.725
data;pathfinding;random layout;100;worst_ms;11.184
data;pathfinding;random layout;1000;total_ms;1792.894
data;pathfinding;random layout;1000;worst_ms;9.123
data;pathfinding;cabin;100;total_ms;216.164
data;pathfinding;cabin;100;worst_ms;6.980
data;pathfinding;cabin;1000;total_ms;2087.907
data;pathfinding;cabin;1000;worst_ms;11.248
data;cascade;open ground;1000;blast_ms;0.376
data;cascade;open ground;1000;worst_ms;0.376
data;cascade;open ground;1000;total_ms;14.882
data;replanning;open ground;1000;worst_ms;0.314
data;replanning;open ground;1000;total_ms;24.440
data;cascade;open ground;10000;blast_ms;4.845
data;cascade;open ground;10000;worst_ms;4.845
data;cascade;open ground;10000;total_ms;313.019
data;replanning;open ground;10000;worst_ms;2.617
data;replanning;open ground;10000;total_ms;281.058
data;cascade with paths;obstacle course;1000;blast_ms;0.660
data;cascade with paths;obstacle course;1000;worst_ms;7.474
data;cascade with paths;obstacle course;1000;total_ms;123.850
data;replanning;obstacle course;1000;worst_ms;6.510
data;replanning;obstacle course;1000;total_ms;133.391
data;cascade with paths;obstacle course;2000;blast_ms;1.465
data;cascade with paths;obstacle course;2000;worst_ms;8.406
data;cascade with paths;obstacle course;2000;total_ms;245.946
data;replanning;obstacle course;2000;worst_ms;8.426
data;replanning;obstacle course;2000;total_ms;259.110
data;cascade with paths;random layout;1000;blast_ms;0.612
data;cascade with paths;random layout;1000;worst_ms;13.802
data;cascade with paths;random layout;1000;total_ms;182.124
data;replanning;random layout;1000;worst_ms;9.903
data;replanning;random layout;1000;total_ms;137.894
data;cascade with paths;random layout;2000;blast_ms;1.271
data;cascade with paths;random layout;2000;worst_ms;13.281
data;cascade with paths;random layout;2000;total_ms;293.394
data;replanning;random layout;2000;worst_ms;10.294
data;replanning;random layout;2000;total_ms;311.393
data;cascade with paths;cabin;1000;blast_ms;1.890
data;cascade with paths;cabin;1000;worst_ms;7.586
data;cascade with paths;cabin;1000;total_ms;38.378
data;replanning;cabin;1000;worst_ms;6.904
data;replanning;cabin;1000;total_ms;34.055
data;cascade with paths;cabin;2000;blast_ms;4.052
data;cascade with paths;cabin;2000;worst_ms;7.956
data;cascade with paths;cabin;2000;total_ms;77.541
data;replanning;cabin;2000;worst_ms;7.659
data;replanning;cabin;2000;total_ms;73.178
data;route cap;obstacle course;4;worst_ms;6.974
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.976
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;8.554
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;15.479
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;29.912
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;30.133
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;44.790
data;rift check;obstacle course;1000;loop_10min_ms;464.596
data;rocks;obstacle course;1000;worst_ms;11.466
data;rocks;obstacle course;1000;total_ms;1313.757
data;route cap;random layout;4;worst_ms;15.517
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;11.812
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;13.633
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;36.499
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;48.398
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;50.886
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;52.344
data;rift check;random layout;1000;loop_10min_ms;499.147
data;rocks;random layout;1000;worst_ms;13.233
data;rocks;random layout;1000;total_ms;1357.088
data;route cap;cabin;4;worst_ms;7.632
data;route cap;cabin;4;last_up_s;6.867
data;route cap;cabin;8;worst_ms;17.008
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;8.532
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;11.243
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;9.868
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;8.829
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;44.799
data;rift check;cabin;1000;loop_10min_ms;1044.202
data;rocks;cabin;1000;worst_ms;25.033
data;rocks;cabin;1000;total_ms;2022.901
viewer 1000, open ground: average frame 1.6 ms, 99th percentile 4.35 ms, worst 66.5 ms, holds
viewer 2000, open ground: average frame 2.24 ms, 99th percentile 3.87 ms, worst 4.9 ms, holds
viewer 1000, obstacle course: average frame 2.22 ms, 99th percentile 8.96 ms, worst 15.84 ms, holds
viewer 1000, random layout: average frame 1.82 ms, 99th percentile 4.21 ms, worst 5.98 ms, holds
viewer 2000, obstacle course: average frame 2.69 ms, 99th percentile 6.02 ms, worst 9.59 ms, holds
viewer 2000, random layout: average frame 2.8 ms, 99th percentile 5.61 ms, worst 8.85 ms, holds
viewer as written, level A: average frame 0.43 ms, 99th percentile 2.96 ms, worst 3.09 ms, holds
viewer as written, level B: average frame 0.41 ms, 99th percentile 3 ms, worst 3.11 ms, holds
viewer as written, level C: average frame 0.48 ms, 99th percentile 2.94 ms, worst 3.21 ms, holds
viewer as written, level G: average frame 0.63 ms, 99th percentile 2.98 ms, worst 3.13 ms, holds
data;big bomb;headless;1000;tick_worst_ms;3.275
data;big bomb;headless;1000;cpu_avg_core;0.677
data;big bomb;headless;1000;cpu_max_core;6.221
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.751
data;big bomb;map only;1000;frame_worst_ms;21.950
data;big bomb;map only;1000;cpu_avg_core;33.400
data;big bomb;map only;1000;cpu_max_core;53.100
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.076
data;compare;headless;1000;worst_ms;2.315
data;compare;headless;1000;x_realtime;440.101
data;compare;headless;1000;memory_mb;46.731
data;compare;headless;1000;cpu_avg_core;0.625
data;compare;headless;1000;cpu_max_core;3.095
data;compare;headless;1000;cpu_avg_all;0.052
data;compare;headless;1000;cpu_max_all;0.258
data;compare;map only;1000;avg_ms;1.830
data;compare;map only;1000;worst_ms;5.990
data;compare;map only;1000;memory_mb;137.800
data;compare;map only;1000;cpu_avg_core;16.700
data;compare;map only;1000;cpu_max_core;20.300
data;compare;map only;1000;cpu_avg_all;1.392
data;compare;map only;1000;cpu_max_all;1.692
data;compare;with panels;1000;avg_ms;2.040
data;compare;with panels;1000;worst_ms;5.390
data;compare;with panels;1000;memory_mb;152.200
data;compare;with panels;1000;cpu_avg_core;21.100
data;compare;with panels;1000;cpu_max_core;26.500
data;compare;with panels;1000;cpu_avg_all;1.758
data;compare;with panels;1000;cpu_max_all;2.208
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.175
data;compare;headless;2000;worst_ms;2.875
data;compare;headless;2000;x_realtime;190.179
data;compare;headless;2000;memory_mb;76.968
data;compare;headless;2000;cpu_avg_core;0.937
data;compare;headless;2000;cpu_max_core;4.499
data;compare;headless;2000;cpu_avg_all;0.078
data;compare;headless;2000;cpu_max_all;0.375
data;compare;map only;2000;avg_ms;2.780
data;compare;map only;2000;worst_ms;7.550
data;compare;map only;2000;memory_mb;175.600
data;compare;map only;2000;cpu_avg_core;24.400
data;compare;map only;2000;cpu_max_core;29.200
data;compare;map only;2000;cpu_avg_all;2.033
data;compare;map only;2000;cpu_max_all;2.433
data;compare;with panels;2000;avg_ms;3.300
data;compare;with panels;2000;worst_ms;6.990
data;compare;with panels;2000;memory_mb;203.700
data;compare;with panels;2000;cpu_avg_core;31.900
data;compare;with panels;2000;cpu_max_core;48.300
data;compare;with panels;2000;cpu_avg_all;2.658
data;compare;with panels;2000;cpu_max_all;4.025
```

## 0.48, 2027-01-02 13:48, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.91 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 44 ms, worst tick 23.27 ms (budget 33.3), worst skip 70 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1137 ms, worst tick 2.97 ms (budget 33.3), worst skip 23 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1689 ms, worst tick 6.26 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1689 ms, worst tick 3.64 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2594 ms, worst tick 7.83 ms (budget 33.3), worst skip 61 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 95 ms, worst tick 2.10 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 115 ms, worst tick 0.36 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 97 ms, worst tick 1.36 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.05 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.05 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 3 ms, worst tick 0.14 ms (budget 33.3), worst skip 3 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 141 ms, worst tick 0.51 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 1000, Level A - Crossroads with a crowd: build 364 ms, worst tick 3.99 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 420 ms, worst tick 2.50 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 422 ms, worst tick 2.77 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 583 ms, worst tick 2.16 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 762 ms, worst tick 3.87 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 2000, Level A - Crossroads with a crowd: build 712 ms, worst tick 8.25 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 824 ms, worst tick 4.62 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 847 ms, worst tick 6.62 ms (budget 33.3), worst skip 26 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1142 ms, worst tick 4.15 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 998 ms, worst tick 7.11 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 249 ms, worst tick 2.04 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 326 ms, worst tick 1.75 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 249 ms, worst tick 0.81 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.10 ms (budget 33.3), worst skip 3 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.04 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 8 ms, worst tick 0.19 ms (budget 33.3), worst skip 3 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 287 ms, worst tick 0.52 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 1000, Level A - Crossroads with a crowd, 3 days: build 1055 ms, worst tick 4.07 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1224 ms, worst tick 2.46 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1184 ms, worst tick 2.81 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1703 ms, worst tick 2.30 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1270 ms, worst tick 3.74 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 2000, Level A - Crossroads with a crowd, 3 days: build 1998 ms, worst tick 8.43 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2299 ms, worst tick 4.73 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2455 ms, worst tick 4.53 ms (budget 33.3), worst skip 30 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3507 ms, worst tick 4.24 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2198 ms, worst tick 7.25 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;216.449
data;pathfinding;obstacle course;100;worst_ms;8.114
data;pathfinding;obstacle course;1000;total_ms;1616.347
data;pathfinding;obstacle course;1000;worst_ms;9.733
data;pathfinding;random layout;100;total_ms;232.084
data;pathfinding;random layout;100;worst_ms;7.885
data;pathfinding;random layout;1000;total_ms;1774.148
data;pathfinding;random layout;1000;worst_ms;9.159
data;pathfinding;cabin;100;total_ms;228.984
data;pathfinding;cabin;100;worst_ms;6.974
data;pathfinding;cabin;1000;total_ms;2157.484
data;pathfinding;cabin;1000;worst_ms;11.665
data;cascade;open ground;1000;blast_ms;0.488
data;cascade;open ground;1000;worst_ms;0.488
data;cascade;open ground;1000;total_ms;17.640
data;replanning;open ground;1000;worst_ms;0.140
data;replanning;open ground;1000;total_ms;19.440
data;cascade;open ground;10000;blast_ms;5.916
data;cascade;open ground;10000;worst_ms;5.916
data;cascade;open ground;10000;total_ms;236.642
data;replanning;open ground;10000;worst_ms;2.100
data;replanning;open ground;10000;total_ms;292.544
data;cascade with paths;obstacle course;1000;blast_ms;0.659
data;cascade with paths;obstacle course;1000;worst_ms;8.553
data;cascade with paths;obstacle course;1000;total_ms;130.585
data;replanning;obstacle course;1000;worst_ms;6.366
data;replanning;obstacle course;1000;total_ms;131.379
data;cascade with paths;obstacle course;2000;blast_ms;1.305
data;cascade with paths;obstacle course;2000;worst_ms;7.924
data;cascade with paths;obstacle course;2000;total_ms;240.943
data;replanning;obstacle course;2000;worst_ms;8.188
data;replanning;obstacle course;2000;total_ms;257.245
data;cascade with paths;random layout;1000;blast_ms;0.711
data;cascade with paths;random layout;1000;worst_ms;13.928
data;cascade with paths;random layout;1000;total_ms;177.449
data;replanning;random layout;1000;worst_ms;8.036
data;replanning;random layout;1000;total_ms;141.298
data;cascade with paths;random layout;2000;blast_ms;1.282
data;cascade with paths;random layout;2000;worst_ms;13.173
data;cascade with paths;random layout;2000;total_ms;292.471
data;replanning;random layout;2000;worst_ms;9.140
data;replanning;random layout;2000;total_ms;287.174
data;cascade with paths;cabin;1000;blast_ms;2.145
data;cascade with paths;cabin;1000;worst_ms;8.251
data;cascade with paths;cabin;1000;total_ms;40.633
data;replanning;cabin;1000;worst_ms;7.154
data;replanning;cabin;1000;total_ms;32.851
data;cascade with paths;cabin;2000;blast_ms;4.134
data;cascade with paths;cabin;2000;worst_ms;7.380
data;cascade with paths;cabin;2000;total_ms;75.711
data;replanning;cabin;2000;worst_ms;7.152
data;replanning;cabin;2000;total_ms;71.688
data;route cap;obstacle course;4;worst_ms;6.890
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;6.959
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;8.184
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;15.071
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;29.667
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;37.379
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;45.586
data;rift check;obstacle course;1000;loop_10min_ms;469.962
data;rocks;obstacle course;1000;worst_ms;10.409
data;rocks;obstacle course;1000;total_ms;1288.161
data;route cap;random layout;4;worst_ms;11.766
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;12.730
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;13.581
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;37.074
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;41.986
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;42.832
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;46.364
data;rift check;random layout;1000;loop_10min_ms;472.582
data;rocks;random layout;1000;worst_ms;13.579
data;rocks;random layout;1000;total_ms;1202.337
data;route cap;cabin;4;worst_ms;7.378
data;route cap;cabin;4;last_up_s;6.867
data;route cap;cabin;8;worst_ms;7.960
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;7.665
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;8.213
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;8.508
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;9.274
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;46.316
data;rift check;cabin;1000;loop_10min_ms;463.764
data;rocks;cabin;1000;worst_ms;15.398
data;rocks;cabin;1000;total_ms;1537.407
viewer 1000, open ground: average frame 1.49 ms, 99th percentile 4.11 ms, worst 33.07 ms, holds
viewer 2000, open ground: average frame 2.21 ms, 99th percentile 3.53 ms, worst 4.81 ms, holds
viewer 1000, obstacle course: average frame 1.51 ms, 99th percentile 5.52 ms, worst 7 ms, holds
viewer 1000, random layout: average frame 1.9 ms, 99th percentile 5.56 ms, worst 6.72 ms, holds
viewer 2000, obstacle course: average frame 2.38 ms, 99th percentile 6.32 ms, worst 7.46 ms, holds
viewer 2000, random layout: average frame 3.07 ms, 99th percentile 6.15 ms, worst 9.29 ms, holds
viewer as written, level A: average frame 0.48 ms, 99th percentile 2.85 ms, worst 3.32 ms, holds
viewer as written, level B: average frame 0.41 ms, 99th percentile 2.87 ms, worst 3.19 ms, holds
viewer as written, level C: average frame 0.42 ms, 99th percentile 2.96 ms, worst 3.16 ms, holds
viewer as written, level G: average frame 0.62 ms, 99th percentile 2.88 ms, worst 3.15 ms, holds
data;big bomb;headless;1000;tick_worst_ms;3.922
data;big bomb;headless;1000;cpu_avg_core;0.677
data;big bomb;headless;1000;cpu_max_core;4.534
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;2.446
data;big bomb;map only;1000;frame_worst_ms;48.400
data;big bomb;map only;1000;cpu_avg_core;35.200
data;big bomb;map only;1000;cpu_max_core;53.100
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.075
data;compare;headless;1000;worst_ms;2.419
data;compare;headless;1000;x_realtime;446.956
data;compare;headless;1000;memory_mb;46.965
data;compare;headless;1000;cpu_avg_core;0.781
data;compare;headless;1000;cpu_max_core;6.221
data;compare;headless;1000;cpu_avg_all;0.065
data;compare;headless;1000;cpu_max_all;0.518
data;compare;map only;1000;avg_ms;2.620
data;compare;map only;1000;worst_ms;17.870
data;compare;map only;1000;memory_mb;137.400
data;compare;map only;1000;cpu_avg_core;20.900
data;compare;map only;1000;cpu_max_core;29.700
data;compare;map only;1000;cpu_avg_all;1.742
data;compare;map only;1000;cpu_max_all;2.475
data;compare;with panels;1000;avg_ms;2.010
data;compare;with panels;1000;worst_ms;8.940
data;compare;with panels;1000;memory_mb;154.200
data;compare;with panels;1000;cpu_avg_core;23.500
data;compare;with panels;1000;cpu_max_core;35.700
data;compare;with panels;1000;cpu_avg_all;1.958
data;compare;with panels;1000;cpu_max_all;2.975
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.166
data;compare;headless;2000;worst_ms;2.760
data;compare;headless;2000;x_realtime;201.195
data;compare;headless;2000;memory_mb;77.025
data;compare;headless;2000;cpu_avg_core;0.937
data;compare;headless;2000;cpu_max_core;6.119
data;compare;headless;2000;cpu_avg_all;0.078
data;compare;headless;2000;cpu_max_all;0.510
data;compare;map only;2000;avg_ms;2.860
data;compare;map only;2000;worst_ms;11.300
data;compare;map only;2000;memory_mb;177.900
data;compare;map only;2000;cpu_avg_core;29.300
data;compare;map only;2000;cpu_max_core;44.700
data;compare;map only;2000;cpu_avg_all;2.442
data;compare;map only;2000;cpu_max_all;3.725
data;compare;with panels;2000;avg_ms;3.170
data;compare;with panels;2000;worst_ms;7.600
data;compare;with panels;2000;memory_mb;201.000
data;compare;with panels;2000;cpu_avg_core;28.300
data;compare;with panels;2000;cpu_max_core;36.900
data;compare;with panels;2000;cpu_avg_all;2.358
data;compare;with panels;2000;cpu_max_all;3.075
```

## 0.49, 2027-01-02 14:26, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.93 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 38 ms, worst tick 20.15 ms (budget 33.3), worst skip 64 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1137 ms, worst tick 3.21 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1681 ms, worst tick 6.22 ms (budget 33.3), worst skip 57 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1688 ms, worst tick 3.78 ms (budget 33.3), worst skip 28 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2580 ms, worst tick 7.43 ms (budget 33.3), worst skip 62 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 95 ms, worst tick 2.04 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 113 ms, worst tick 0.36 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 98 ms, worst tick 0.81 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.04 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.09 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 4 ms, worst tick 0.02 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 140 ms, worst tick 0.51 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 1000, Level A - Crossroads with a crowd: build 363 ms, worst tick 4.02 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 415 ms, worst tick 2.51 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 411 ms, worst tick 2.82 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 612 ms, worst tick 2.11 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 666 ms, worst tick 3.62 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 2000, Level A - Crossroads with a crowd: build 697 ms, worst tick 9.55 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 800 ms, worst tick 4.41 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 848 ms, worst tick 4.14 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1178 ms, worst tick 4.32 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 975 ms, worst tick 7.26 ms (budget 33.3), worst skip 18 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 252 ms, worst tick 2.11 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 305 ms, worst tick 1.15 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 251 ms, worst tick 0.81 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 3 ms, worst tick 0.04 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.09 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 9 ms, worst tick 0.14 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 269 ms, worst tick 0.49 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 1000, Level A - Crossroads with a crowd, 3 days: build 1031 ms, worst tick 4.03 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1174 ms, worst tick 2.63 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1184 ms, worst tick 2.79 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1796 ms, worst tick 2.18 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1269 ms, worst tick 3.58 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 2000, Level A - Crossroads with a crowd, 3 days: build 2016 ms, worst tick 8.66 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2330 ms, worst tick 4.44 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2446 ms, worst tick 4.09 ms (budget 33.3), worst skip 34 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3486 ms, worst tick 4.28 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2143 ms, worst tick 7.25 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;199.620
data;pathfinding;obstacle course;100;worst_ms;8.322
data;pathfinding;obstacle course;1000;total_ms;1611.321
data;pathfinding;obstacle course;1000;worst_ms;9.265
data;pathfinding;random layout;100;total_ms;223.691
data;pathfinding;random layout;100;worst_ms;7.825
data;pathfinding;random layout;1000;total_ms;1775.085
data;pathfinding;random layout;1000;worst_ms;9.219
data;pathfinding;cabin;100;total_ms;215.927
data;pathfinding;cabin;100;worst_ms;6.687
data;pathfinding;cabin;1000;total_ms;2076.088
data;pathfinding;cabin;1000;worst_ms;11.327
data;cascade;open ground;1000;blast_ms;0.393
data;cascade;open ground;1000;worst_ms;0.393
data;cascade;open ground;1000;total_ms;15.055
data;replanning;open ground;1000;worst_ms;0.123
data;replanning;open ground;1000;total_ms;17.791
data;cascade;open ground;10000;blast_ms;3.903
data;cascade;open ground;10000;worst_ms;3.903
data;cascade;open ground;10000;total_ms;195.127
data;replanning;open ground;10000;worst_ms;1.345
data;replanning;open ground;10000;total_ms;233.702
data;cascade with paths;obstacle course;1000;blast_ms;0.659
data;cascade with paths;obstacle course;1000;worst_ms;7.419
data;cascade with paths;obstacle course;1000;total_ms;125.708
data;replanning;obstacle course;1000;worst_ms;6.218
data;replanning;obstacle course;1000;total_ms;131.800
data;cascade with paths;obstacle course;2000;blast_ms;1.321
data;cascade with paths;obstacle course;2000;worst_ms;7.760
data;cascade with paths;obstacle course;2000;total_ms;243.722
data;replanning;obstacle course;2000;worst_ms;8.167
data;replanning;obstacle course;2000;total_ms;260.509
data;cascade with paths;random layout;1000;blast_ms;0.636
data;cascade with paths;random layout;1000;worst_ms;13.557
data;cascade with paths;random layout;1000;total_ms;180.665
data;replanning;random layout;1000;worst_ms;8.035
data;replanning;random layout;1000;total_ms;139.842
data;cascade with paths;random layout;2000;blast_ms;1.297
data;cascade with paths;random layout;2000;worst_ms;13.284
data;cascade with paths;random layout;2000;total_ms;293.868
data;replanning;random layout;2000;worst_ms;9.047
data;replanning;random layout;2000;total_ms;284.905
data;cascade with paths;cabin;1000;blast_ms;1.882
data;cascade with paths;cabin;1000;worst_ms;7.243
data;cascade with paths;cabin;1000;total_ms;38.536
data;replanning;cabin;1000;worst_ms;6.766
data;replanning;cabin;1000;total_ms;33.958
data;cascade with paths;cabin;2000;blast_ms;4.489
data;cascade with paths;cabin;2000;worst_ms;7.489
data;cascade with paths;cabin;2000;total_ms;79.430
data;replanning;cabin;2000;worst_ms;7.606
data;replanning;cabin;2000;total_ms;65.473
data;route cap;obstacle course;4;worst_ms;6.194
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;7.097
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;8.159
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;15.129
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;30.077
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;30.376
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;45.784
data;rift check;obstacle course;1000;loop_10min_ms;453.835
data;rocks;obstacle course;1000;worst_ms;10.074
data;rocks;obstacle course;1000;total_ms;1250.128
data;route cap;random layout;4;worst_ms;12.068
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;12.233
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;13.105
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;36.640
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;45.068
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;43.282
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;46.591
data;rift check;random layout;1000;loop_10min_ms;466.686
data;rocks;random layout;1000;worst_ms;13.124
data;rocks;random layout;1000;total_ms;1222.285
data;route cap;cabin;4;worst_ms;8.900
data;route cap;cabin;4;last_up_s;6.833
data;route cap;cabin;8;worst_ms;8.686
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;7.375
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;8.589
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;8.276
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;8.315
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;53.618
data;rift check;cabin;1000;loop_10min_ms;453.529
data;rocks;cabin;1000;worst_ms;15.492
data;rocks;cabin;1000;total_ms;1557.689
viewer 1000, open ground: average frame 1.1 ms, 99th percentile 3.75 ms, worst 5.31 ms, holds
viewer 2000, open ground: average frame 1.97 ms, 99th percentile 3.41 ms, worst 4.13 ms, holds
viewer 1000, obstacle course: average frame 1.42 ms, 99th percentile 5.77 ms, worst 6.52 ms, holds
viewer 1000, random layout: average frame 1.64 ms, 99th percentile 5.68 ms, worst 7.21 ms, holds
viewer 2000, obstacle course: average frame 2.16 ms, 99th percentile 5.74 ms, worst 6.28 ms, holds
viewer 2000, random layout: average frame 2.64 ms, 99th percentile 6.11 ms, worst 7.23 ms, holds
viewer as written, level A: average frame 0.41 ms, 99th percentile 1.12 ms, worst 1.93 ms, holds
viewer as written, level B: average frame 0.4 ms, 99th percentile 1.76 ms, worst 2.67 ms, holds
viewer as written, level C: average frame 0.41 ms, 99th percentile 1.14 ms, worst 3 ms, holds
viewer as written, level G: average frame 0.76 ms, 99th percentile 1.63 ms, worst 2.17 ms, holds
data;big bomb;headless;1000;tick_worst_ms;1.802
data;big bomb;headless;1000;cpu_avg_core;0.677
data;big bomb;headless;1000;cpu_max_core;3.058
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.879
data;big bomb;map only;1000;frame_worst_ms;9.420
data;big bomb;map only;1000;cpu_avg_core;32.700
data;big bomb;map only;1000;cpu_max_core;45.300
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.076
data;compare;headless;1000;worst_ms;2.334
data;compare;headless;1000;x_realtime;437.943
data;compare;headless;1000;memory_mb;46.846
data;compare;headless;1000;cpu_avg_core;1.249
data;compare;headless;1000;cpu_max_core;9.057
data;compare;headless;1000;cpu_avg_all;0.104
data;compare;headless;1000;cpu_max_all;0.755
data;compare;map only;1000;avg_ms;1.590
data;compare;map only;1000;worst_ms;6.600
data;compare;map only;1000;memory_mb;135.600
data;compare;map only;1000;cpu_avg_core;20.500
data;compare;map only;1000;cpu_max_core;30.700
data;compare;map only;1000;cpu_avg_all;1.708
data;compare;map only;1000;cpu_max_all;2.558
data;compare;with panels;1000;avg_ms;2.140
data;compare;with panels;1000;worst_ms;5.920
data;compare;with panels;1000;memory_mb;154.000
data;compare;with panels;1000;cpu_avg_core;20.700
data;compare;with panels;1000;cpu_max_core;26.600
data;compare;with panels;1000;cpu_avg_all;1.725
data;compare;with panels;1000;cpu_max_all;2.217
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.170
data;compare;headless;2000;worst_ms;2.880
data;compare;headless;2000;x_realtime;196.206
data;compare;headless;2000;memory_mb;77.074
data;compare;headless;2000;cpu_avg_core;0.000
data;compare;headless;2000;cpu_max_core;0.000
data;compare;headless;2000;cpu_avg_all;0.000
data;compare;headless;2000;cpu_max_all;0.000
data;compare;map only;2000;avg_ms;2.730
data;compare;map only;2000;worst_ms;7.540
data;compare;map only;2000;memory_mb;180.400
data;compare;map only;2000;cpu_avg_core;25.200
data;compare;map only;2000;cpu_max_core;35.900
data;compare;map only;2000;cpu_avg_all;2.100
data;compare;map only;2000;cpu_max_all;2.992
data;compare;with panels;2000;avg_ms;3.290
data;compare;with panels;2000;worst_ms;8.590
data;compare;with panels;2000;memory_mb;201.200
data;compare;with panels;2000;cpu_avg_core;25.800
data;compare;with panels;2000;cpu_max_core;33.900
data;compare;with panels;2000;cpu_avg_all;2.150
data;compare;with panels;2000;cpu_max_all;2.825
```

## 0.50, 2027-01-02 14:50, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 4 ms, worst tick 1.91 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 37 ms, worst tick 20.00 ms (budget 33.3), worst skip 65 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1137 ms, worst tick 3.25 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1687 ms, worst tick 6.52 ms (budget 33.3), worst skip 56 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1688 ms, worst tick 3.65 ms (budget 33.3), worst skip 28 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2606 ms, worst tick 7.36 ms (budget 33.3), worst skip 58 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 102 ms, worst tick 2.07 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 118 ms, worst tick 0.37 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 126 ms, worst tick 0.87 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.06 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 2 ms, worst tick 0.04 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 7 ms, worst tick 0.02 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 152 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 1000, Level A - Crossroads with a crowd: build 372 ms, worst tick 4.02 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 431 ms, worst tick 2.60 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 419 ms, worst tick 3.09 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 605 ms, worst tick 2.09 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 654 ms, worst tick 3.63 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 2000, Level A - Crossroads with a crowd: build 703 ms, worst tick 8.24 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 811 ms, worst tick 5.24 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 860 ms, worst tick 4.13 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1251 ms, worst tick 4.43 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 1002 ms, worst tick 7.03 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 252 ms, worst tick 2.12 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 306 ms, worst tick 1.14 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 252 ms, worst tick 0.80 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.18 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 2 ms, worst tick 0.05 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 10 ms, worst tick 0.04 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 276 ms, worst tick 0.49 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 1000, Level A - Crossroads with a crowd, 3 days: build 1042 ms, worst tick 4.05 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1190 ms, worst tick 2.57 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1192 ms, worst tick 3.17 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1808 ms, worst tick 2.09 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1263 ms, worst tick 3.81 ms (budget 33.3), worst skip 18 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 2000, Level A - Crossroads with a crowd, 3 days: build 2012 ms, worst tick 8.50 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2322 ms, worst tick 4.58 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2477 ms, worst tick 4.40 ms (budget 33.3), worst skip 32 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3465 ms, worst tick 4.27 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2150 ms, worst tick 7.43 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;201.397
data;pathfinding;obstacle course;100;worst_ms;8.275
data;pathfinding;obstacle course;1000;total_ms;1631.266
data;pathfinding;obstacle course;1000;worst_ms;8.789
data;pathfinding;random layout;100;total_ms;222.001
data;pathfinding;random layout;100;worst_ms;7.863
data;pathfinding;random layout;1000;total_ms;1773.197
data;pathfinding;random layout;1000;worst_ms;9.355
data;pathfinding;cabin;100;total_ms;220.391
data;pathfinding;cabin;100;worst_ms;7.921
data;pathfinding;cabin;1000;total_ms;2093.413
data;pathfinding;cabin;1000;worst_ms;11.354
data;cascade;open ground;1000;blast_ms;0.400
data;cascade;open ground;1000;worst_ms;0.400
data;cascade;open ground;1000;total_ms;15.105
data;replanning;open ground;1000;worst_ms;0.170
data;replanning;open ground;1000;total_ms;17.417
data;cascade;open ground;10000;blast_ms;4.404
data;cascade;open ground;10000;worst_ms;4.404
data;cascade;open ground;10000;total_ms;183.233
data;replanning;open ground;10000;worst_ms;1.594
data;replanning;open ground;10000;total_ms;239.130
data;cascade with paths;obstacle course;1000;blast_ms;0.629
data;cascade with paths;obstacle course;1000;worst_ms;8.142
data;cascade with paths;obstacle course;1000;total_ms;126.339
data;replanning;obstacle course;1000;worst_ms;6.457
data;replanning;obstacle course;1000;total_ms;132.679
data;cascade with paths;obstacle course;2000;blast_ms;1.482
data;cascade with paths;obstacle course;2000;worst_ms;8.352
data;cascade with paths;obstacle course;2000;total_ms;251.633
data;replanning;obstacle course;2000;worst_ms;8.269
data;replanning;obstacle course;2000;total_ms;256.955
data;cascade with paths;random layout;1000;blast_ms;0.628
data;cascade with paths;random layout;1000;worst_ms;14.081
data;cascade with paths;random layout;1000;total_ms;181.150
data;replanning;random layout;1000;worst_ms;7.936
data;replanning;random layout;1000;total_ms;139.622
data;cascade with paths;random layout;2000;blast_ms;1.306
data;cascade with paths;random layout;2000;worst_ms;13.920
data;cascade with paths;random layout;2000;total_ms;294.155
data;replanning;random layout;2000;worst_ms;9.004
data;replanning;random layout;2000;total_ms;285.119
data;cascade with paths;cabin;1000;blast_ms;1.880
data;cascade with paths;cabin;1000;worst_ms;7.299
data;cascade with paths;cabin;1000;total_ms;38.611
data;replanning;cabin;1000;worst_ms;6.930
data;replanning;cabin;1000;total_ms;33.883
data;cascade with paths;cabin;2000;blast_ms;4.160
data;cascade with paths;cabin;2000;worst_ms;7.750
data;cascade with paths;cabin;2000;total_ms;80.507
data;replanning;cabin;2000;worst_ms;7.490
data;replanning;cabin;2000;total_ms;66.335
data;route cap;obstacle course;4;worst_ms;6.257
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;8.176
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;7.683
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;15.031
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;30.287
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;30.515
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;52.728
data;rift check;obstacle course;1000;loop_10min_ms;454.726
data;rocks;obstacle course;1000;worst_ms;10.358
data;rocks;obstacle course;1000;total_ms;1255.177
data;route cap;random layout;4;worst_ms;11.789
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;12.040
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;13.363
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;37.720
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;44.587
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;49.033
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;47.122
data;rift check;random layout;1000;loop_10min_ms;461.317
data;rocks;random layout;1000;worst_ms;13.491
data;rocks;random layout;1000;total_ms;1215.461
data;route cap;cabin;4;worst_ms;7.162
data;route cap;cabin;4;last_up_s;6.833
data;route cap;cabin;8;worst_ms;8.263
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;7.942
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;10.071
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;8.438
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;8.648
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;44.947
data;rift check;cabin;1000;loop_10min_ms;461.521
data;rocks;cabin;1000;worst_ms;16.172
data;rocks;cabin;1000;total_ms;1551.285
viewer 1000, open ground: average frame 1.13 ms, 99th percentile 4 ms, worst 5.64 ms, holds
viewer 2000, open ground: average frame 2.02 ms, 99th percentile 3.68 ms, worst 4.64 ms, holds
viewer 1000, obstacle course: average frame 1.42 ms, 99th percentile 5.34 ms, worst 6.14 ms, holds
viewer 1000, random layout: average frame 1.65 ms, 99th percentile 5.78 ms, worst 6.14 ms, holds
viewer 2000, obstacle course: average frame 2.16 ms, 99th percentile 6.22 ms, worst 8.95 ms, holds
viewer 2000, random layout: average frame 2.68 ms, 99th percentile 6.15 ms, worst 6.46 ms, holds
viewer as written, level A: average frame 0.44 ms, 99th percentile 1.9 ms, worst 2.77 ms, holds
viewer as written, level B: average frame 0.39 ms, 99th percentile 1.18 ms, worst 1.89 ms, holds
viewer as written, level C: average frame 0.41 ms, 99th percentile 1.38 ms, worst 2.88 ms, holds
viewer as written, level G: average frame 0.72 ms, 99th percentile 1.6 ms, worst 3.6 ms, holds
data;big bomb;headless;1000;tick_worst_ms;1.826
data;big bomb;headless;1000;cpu_avg_core;0.625
data;big bomb;headless;1000;cpu_max_core;7.784
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.782
data;big bomb;map only;1000;frame_worst_ms;9.520
data;big bomb;map only;1000;cpu_avg_core;32.900
data;big bomb;map only;1000;cpu_max_core;45.300
data;skip;headless;1000;skip_avg_ms;11.101
data;skip;headless;1000;skip_worst_ms;52.594
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.076
data;compare;headless;1000;worst_ms;2.318
data;compare;headless;1000;x_realtime;438.198
data;compare;headless;1000;memory_mb;80.925
data;compare;map only;1000;avg_ms;1.670
data;compare;map only;1000;worst_ms;6.850
data;compare;map only;1000;memory_mb;136.900
data;compare;map only;1000;cpu_avg_core;20.100
data;compare;map only;1000;cpu_max_core;32.800
data;compare;map only;1000;cpu_avg_all;1.675
data;compare;map only;1000;cpu_max_all;2.733
data;compare;with panels;1000;avg_ms;2.070
data;compare;with panels;1000;worst_ms;5.640
data;compare;with panels;1000;memory_mb;154.000
data;compare;with panels;1000;cpu_avg_core;22.000
data;compare;with panels;1000;cpu_max_core;26.600
data;compare;with panels;1000;cpu_avg_all;1.833
data;compare;with panels;1000;cpu_max_all;2.217
data;skip;map view;1000;skip_avg_ms;23.750
data;skip;map view;1000;skip_worst_ms;58.810
data;skip;headless;2000;skip_avg_ms;27.999
data;skip;headless;2000;skip_worst_ms;133.065
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.170
data;compare;headless;2000;worst_ms;2.881
data;compare;headless;2000;x_realtime;196.542
data;compare;headless;2000;memory_mb;128.008
data;compare;map only;2000;avg_ms;2.650
data;compare;map only;2000;worst_ms;6.670
data;compare;map only;2000;memory_mb;180.100
data;compare;map only;2000;cpu_avg_core;26.100
data;compare;map only;2000;cpu_max_core;35.900
data;compare;map only;2000;cpu_avg_all;2.175
data;compare;map only;2000;cpu_max_all;2.992
data;compare;with panels;2000;avg_ms;3.550
data;compare;with panels;2000;worst_ms;8.040
data;compare;with panels;2000;memory_mb;198.300
data;compare;with panels;2000;cpu_avg_core;29.600
data;compare;with panels;2000;cpu_max_core;37.500
data;compare;with panels;2000;cpu_avg_all;2.467
data;compare;with panels;2000;cpu_max_all;3.125
data;skip;map view;2000;skip_avg_ms;56.550
data;skip;map view;2000;skip_worst_ms;138.970
```

## 0.51, 2027-01-02 16:10, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 5 ms, worst tick 1.85 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 38 ms, worst tick 20.50 ms (budget 33.3), worst skip 67 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1145 ms, worst tick 3.05 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1708 ms, worst tick 6.30 ms (budget 33.3), worst skip 56 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1715 ms, worst tick 3.62 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2650 ms, worst tick 7.55 ms (budget 33.3), worst skip 58 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written: build 97 ms, worst tick 2.22 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 119 ms, worst tick 0.40 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 97 ms, worst tick 0.80 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written: build 1 ms, worst tick 0.03 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written: build 1 ms, worst tick 0.04 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written: build 4 ms, worst tick 0.05 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 143 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 1000, Level A - Crossroads with a crowd: build 368 ms, worst tick 4.06 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 415 ms, worst tick 2.53 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 425 ms, worst tick 2.80 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd: build 634 ms, worst tick 2.16 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 756 ms, worst tick 3.65 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 2000, Level A - Crossroads with a crowd: build 705 ms, worst tick 8.35 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 806 ms, worst tick 7.59 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 852 ms, worst tick 4.16 ms (budget 33.3), worst skip 22 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd: build 1210 ms, worst tick 4.27 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 1019 ms, worst tick 7.11 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 256 ms, worst tick 2.08 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 308 ms, worst tick 1.17 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 256 ms, worst tick 0.81 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 1 - Meet yourself as written, 3 days: build 2 ms, worst tick 0.04 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 4, Tutorial 2 - Don't touch as written, 3 days: build 3 ms, worst tick 0.08 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 6, Tutorial 3 - Borrow a body as written, 3 days: build 10 ms, worst tick 0.03 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 273 ms, worst tick 0.49 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 1000, Level A - Crossroads with a crowd, 3 days: build 1036 ms, worst tick 4.05 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1195 ms, worst tick 3.58 ms (budget 33.3), worst skip 10 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1199 ms, worst tick 2.83 ms (budget 33.3), worst skip 17 ms, mismatches 0, skip = play yes, holds
core 1000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 1798 ms, worst tick 2.14 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1282 ms, worst tick 3.66 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - Borrow a body": no one called "Guard"
core 2000, Level A - Crossroads with a crowd, 3 days: build 2051 ms, worst tick 8.27 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2329 ms, worst tick 4.54 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2497 ms, worst tick 4.55 ms (budget 33.3), worst skip 29 ms, mismatches 0, skip = play yes, holds
core 2000, Tutorial 1 - Meet yourself with a crowd, 3 days: build 3507 ms, worst tick 4.53 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2149 ms, worst tick 7.06 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;207.736
data;pathfinding;obstacle course;100;worst_ms;9.039
data;pathfinding;obstacle course;1000;total_ms;1664.719
data;pathfinding;obstacle course;1000;worst_ms;14.358
data;pathfinding;random layout;100;total_ms;225.382
data;pathfinding;random layout;100;worst_ms;8.043
data;pathfinding;random layout;1000;total_ms;1777.566
data;pathfinding;random layout;1000;worst_ms;9.193
data;pathfinding;cabin;100;total_ms;228.605
data;pathfinding;cabin;100;worst_ms;7.254
data;pathfinding;cabin;1000;total_ms;2097.255
data;pathfinding;cabin;1000;worst_ms;11.345
data;cascade;open ground;1000;blast_ms;0.364
data;cascade;open ground;1000;worst_ms;0.364
data;cascade;open ground;1000;total_ms;15.315
data;replanning;open ground;1000;worst_ms;0.217
data;replanning;open ground;1000;total_ms;19.580
data;cascade;open ground;10000;blast_ms;3.893
data;cascade;open ground;10000;worst_ms;3.893
data;cascade;open ground;10000;total_ms;186.978
data;replanning;open ground;10000;worst_ms;1.736
data;replanning;open ground;10000;total_ms;260.194
data;cascade with paths;obstacle course;1000;blast_ms;0.796
data;cascade with paths;obstacle course;1000;worst_ms;8.833
data;cascade with paths;obstacle course;1000;total_ms;133.135
data;replanning;obstacle course;1000;worst_ms;7.070
data;replanning;obstacle course;1000;total_ms;134.225
data;cascade with paths;obstacle course;2000;blast_ms;1.324
data;cascade with paths;obstacle course;2000;worst_ms;7.768
data;cascade with paths;obstacle course;2000;total_ms;245.602
data;replanning;obstacle course;2000;worst_ms;8.303
data;replanning;obstacle course;2000;total_ms;255.983
data;cascade with paths;random layout;1000;blast_ms;0.674
data;cascade with paths;random layout;1000;worst_ms;14.915
data;cascade with paths;random layout;1000;total_ms;182.057
data;replanning;random layout;1000;worst_ms;9.461
data;replanning;random layout;1000;total_ms;150.831
data;cascade with paths;random layout;2000;blast_ms;1.339
data;cascade with paths;random layout;2000;worst_ms;13.820
data;cascade with paths;random layout;2000;total_ms;298.726
data;replanning;random layout;2000;worst_ms;9.149
data;replanning;random layout;2000;total_ms;282.853
data;cascade with paths;cabin;1000;blast_ms;1.926
data;cascade with paths;cabin;1000;worst_ms;7.630
data;cascade with paths;cabin;1000;total_ms;40.348
data;replanning;cabin;1000;worst_ms;6.753
data;replanning;cabin;1000;total_ms;34.196
data;cascade with paths;cabin;2000;blast_ms;4.399
data;cascade with paths;cabin;2000;worst_ms;7.560
data;cascade with paths;cabin;2000;total_ms;81.878
data;replanning;cabin;2000;worst_ms;8.052
data;replanning;cabin;2000;total_ms;69.756
data;route cap;obstacle course;4;worst_ms;6.457
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;7.158
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;8.027
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;15.126
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;32.511
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;30.626
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;45.380
data;rift check;obstacle course;1000;loop_10min_ms;470.612
data;rocks;obstacle course;1000;worst_ms;10.223
data;rocks;obstacle course;1000;total_ms;1236.162
data;route cap;random layout;4;worst_ms;11.894
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;12.067
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;13.524
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;40.452
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;43.730
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;44.259
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;59.889
data;rift check;random layout;1000;loop_10min_ms;487.974
data;rocks;random layout;1000;worst_ms;15.179
data;rocks;random layout;1000;total_ms;1234.236
data;route cap;cabin;4;worst_ms;7.515
data;route cap;cabin;4;last_up_s;6.833
data;route cap;cabin;8;worst_ms;8.504
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;7.862
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;8.764
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;8.535
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;8.748
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;45.871
data;rift check;cabin;1000;loop_10min_ms;503.516
data;rocks;cabin;1000;worst_ms;18.907
data;rocks;cabin;1000;total_ms;1627.152
viewer 1000, open ground: average frame 1.1 ms, 99th percentile 3.03 ms, worst 4.48 ms, holds
viewer 2000, open ground: average frame 1.97 ms, 99th percentile 3.63 ms, worst 7.11 ms, holds
viewer 1000, obstacle course: average frame 1.43 ms, 99th percentile 5.93 ms, worst 7.69 ms, holds
viewer 1000, random layout: average frame 1.71 ms, 99th percentile 6.79 ms, worst 8.97 ms, holds
viewer 2000, obstacle course: average frame 2.29 ms, 99th percentile 6.04 ms, worst 7.36 ms, holds
viewer 2000, random layout: average frame 2.79 ms, 99th percentile 7.37 ms, worst 10.28 ms, holds
viewer as written, level A: average frame 0.43 ms, 99th percentile 1.67 ms, worst 2.52 ms, holds
viewer as written, level B: average frame 0.4 ms, 99th percentile 1.77 ms, worst 2.96 ms, holds
viewer as written, level C: average frame 0.4 ms, 99th percentile 1.34 ms, worst 2.12 ms, holds
viewer as written, level G: average frame 0.68 ms, 99th percentile 1.56 ms, worst 3.28 ms, holds
data;big bomb;headless;1000;tick_worst_ms;8.926
data;big bomb;headless;1000;cpu_avg_core;0.989
data;big bomb;headless;1000;cpu_max_core;7.587
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.783
data;big bomb;map only;1000;frame_worst_ms;12.700
data;big bomb;map only;1000;cpu_avg_core;33.600
data;big bomb;map only;1000;cpu_max_core;42.100
data;skip;headless;1000;skip_avg_ms;12.078
data;skip;headless;1000;skip_worst_ms;57.481
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.083
data;compare;headless;1000;worst_ms;2.595
data;compare;headless;1000;x_realtime;401.304
data;compare;headless;1000;memory_mb;81.043
data;compare;map only;1000;avg_ms;1.660
data;compare;map only;1000;worst_ms;15.220
data;compare;map only;1000;memory_mb;137.100
data;compare;map only;1000;cpu_avg_core;19.100
data;compare;map only;1000;cpu_max_core;26.500
data;compare;map only;1000;cpu_avg_all;1.592
data;compare;map only;1000;cpu_max_all;2.208
data;compare;with panels;1000;avg_ms;2.230
data;compare;with panels;1000;worst_ms;8.910
data;compare;with panels;1000;memory_mb;153.800
data;compare;with panels;1000;cpu_avg_core;23.900
data;compare;with panels;1000;cpu_max_core;35.300
data;compare;with panels;1000;cpu_avg_all;1.992
data;compare;with panels;1000;cpu_max_all;2.942
data;skip;map view;1000;skip_avg_ms;24.230
data;skip;map view;1000;skip_worst_ms;61.670
data;skip;headless;2000;skip_avg_ms;27.951
data;skip;headless;2000;skip_worst_ms;132.533
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.177
data;compare;headless;2000;worst_ms;2.919
data;compare;headless;2000;x_realtime;188.441
data;compare;headless;2000;memory_mb;127.828
data;compare;map only;2000;avg_ms;3.060
data;compare;map only;2000;worst_ms;8.160
data;compare;map only;2000;memory_mb;179.100
data;compare;map only;2000;cpu_avg_core;24.500
data;compare;map only;2000;cpu_max_core;32.300
data;compare;map only;2000;cpu_avg_all;2.042
data;compare;map only;2000;cpu_max_all;2.692
data;compare;with panels;2000;avg_ms;3.530
data;compare;with panels;2000;worst_ms;9.800
data;compare;with panels;2000;memory_mb;198.300
data;compare;with panels;2000;cpu_avg_core;28.700
data;compare;with panels;2000;cpu_max_core;35.400
data;compare;with panels;2000;cpu_avg_all;2.392
data;compare;with panels;2000;cpu_max_all;2.950
data;skip;map view;2000;skip_avg_ms;58.790
data;skip;map view;2000;skip_worst_ms;144.500
```

## 0.52, 2027-01-02 16:24, AMD Ryzen 5 1600 Six-Core Processor
```
data;big bomb;headless;1000;tick_worst_ms;2.234
data;big bomb;headless;1000;cpu_avg_core;1.250
data;big bomb;headless;1000;cpu_max_core;12.493
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.758
data;big bomb;map only;1000;frame_worst_ms;9.910
data;big bomb;map only;1000;cpu_avg_core;32.700
data;big bomb;map only;1000;cpu_max_core;47.700
data;skip;headless;1000;skip_avg_ms;11.203
data;skip;headless;1000;skip_worst_ms;52.928
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.078
data;compare;headless;1000;worst_ms;2.296
data;compare;headless;1000;x_realtime;429.165
data;compare;headless;1000;memory_mb;80.802
data;compare;headless;1000;cpu_avg_core;1.015
data;compare;headless;1000;cpu_max_core;11.982
data;compare;headless;1000;cpu_avg_all;0.085
data;compare;headless;1000;cpu_max_all;0.998
```

## 0.53, 2027-01-02 17:21, AMD Ryzen 5 1600 Six-Core Processor
```
data;big bomb;headless;1000;tick_worst_ms;2.081
data;big bomb;headless;1000;tick_worst_min_ms;1.843
data;big bomb;headless;1000;tick_worst_max_ms;3.938
data;big bomb;headless;1000;cpu_avg_core;0.417
data;big bomb;headless;1000;cpu_max_core;4.589
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.795
data;big bomb;map only;1000;frame_worst_ms;18.970
data;big bomb;map only;1000;cpu_avg_core;33.500
data;big bomb;map only;1000;cpu_max_core;48.400
data;skip;headless;1000;skip_avg_ms;11.025
data;skip;headless;1000;skip_worst_ms;52.245
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.077
data;compare;headless;1000;worst_ms;2.522
data;compare;headless;1000;x_realtime;432.562
data;compare;headless;1000;memory_mb;81.101
data;compare;headless;1000;cpu_avg_core;0.859
data;compare;headless;1000;cpu_max_core;4.636
data;compare;headless;1000;cpu_avg_all;0.072
data;compare;headless;1000;cpu_max_all;0.386
data;build;rebuild;0;seconds;25.2
data;duration;big bomb;0;seconds;151.4
data;duration;headless;0;seconds;76.4
data;duration;total;0;seconds;262.3
```

## 0.54, 2027-01-02 17:44, AMD Ryzen 5 1600 Six-Core Processor
```
data;big bomb;headless;1000;tick_worst_ms;2.092
data;big bomb;headless;1000;tick_worst_min_ms;1.756
data;big bomb;headless;1000;tick_worst_max_ms;5.016
data;big bomb;headless;1000;cpu_avg_core;0.417
data;big bomb;headless;1000;cpu_max_core;6.078
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.876
data;big bomb;map only;1000;frame_worst_ms;36.400
data;big bomb;map only;1000;cpu_avg_core;32.600
data;big bomb;map only;1000;cpu_max_core;49.900
data;skip;headless;1000;skip_avg_ms;24.973
data;skip;headless;1000;skip_worst_ms;119.347
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.087
data;compare;headless;1000;worst_ms;2.594
data;compare;headless;1000;x_realtime;381.547
data;compare;headless;1000;memory_mb;80.843
data;compare;headless;1000;cpu_avg_core;0.859
data;compare;headless;1000;cpu_max_core;6.073
data;compare;headless;1000;cpu_avg_all;0.072
data;compare;headless;1000;cpu_max_all;0.506
data;build;rebuild;0;seconds;24.2
data;duration;big bomb;0;seconds;152.1
data;duration;headless;0;seconds;77.0
data;duration;total;0;seconds;262.9
```

## 0.55, 2027-01-02 18:33, AMD Ryzen 5 1600 Six-Core Processor
```
core 1000, open ground: build 5 ms, worst tick 1.84 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 2000, open ground: build 8 ms, worst tick 3.99 ms (budget 33.3), worst skip 11 ms, mismatches 0, skip = play yes, holds
core 3000, open ground: build 12 ms, worst tick 6.13 ms (budget 33.3), worst skip 17 ms, mismatches 0, skip = play yes, holds
core 5000, open ground: build 20 ms, worst tick 10.33 ms (budget 33.3), worst skip 30 ms, mismatches 0, skip = play yes, holds
core 10000, open ground: build 37 ms, worst tick 19.82 ms (budget 33.3), worst skip 64 ms, mismatches 0, skip = play yes, holds
core 1000, Obstacle course: build 1132 ms, worst tick 3.34 ms (budget 33.3), worst skip 24 ms, mismatches 0, skip = play yes, holds
core 2000, Obstacle course: build 1668 ms, worst tick 6.05 ms (budget 33.3), worst skip 56 ms, mismatches 0, skip = play yes, holds
core 3000, Obstacle course: build 2177 ms, worst tick 9.19 ms (budget 33.3), worst skip 85 ms, mismatches 0, skip = play yes, holds
core 5000, Obstacle course: build 3118 ms, worst tick 14.99 ms (budget 33.3), worst skip 146 ms, mismatches 0, skip = play yes, holds
core 10000, Obstacle course: build 5629 ms, worst tick 31.11 ms (budget 33.3), worst skip 190 ms, mismatches 0, skip = play yes, holds
core 1000, Random layout: build 1666 ms, worst tick 3.82 ms (budget 33.3), worst skip 27 ms, mismatches 0, skip = play yes, holds
core 2000, Random layout: build 2582 ms, worst tick 7.46 ms (budget 33.3), worst skip 62 ms, mismatches 0, skip = play yes, holds
core 3000, Random layout: build 3428 ms, worst tick 11.14 ms (budget 33.3), worst skip 96 ms, mismatches 0, skip = play yes, holds
core 5000, Random layout: build 5075 ms, worst tick 18.99 ms (budget 33.3), worst skip 134 ms, mismatches 0, skip = play yes, holds
core 10000, Random layout: build 9092 ms, worst tick 38.53 ms (budget 33.3), worst skip 178 ms, mismatches 0, skip = play yes, BUCKLES
core 148, Level A - Crossroads as written: build 95 ms, worst tick 2.36 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written: build 112 ms, worst tick 0.35 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written: build 95 ms, worst tick 0.85 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 0, Tutorial 1 - Meet yourself as written: build 0 ms, worst tick 0.03 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1, Tutorial 2 - Borrow a body as written: build 1 ms, worst tick 0.05 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 3 - The rift as written: build 1 ms, worst tick 0.09 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written: build 139 ms, worst tick 0.50 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - The rift": no one called "Guard"
core 1000, Level A - Crossroads with a crowd: build 362 ms, worst tick 4.19 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd: build 407 ms, worst tick 2.65 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd: build 414 ms, worst tick 2.77 ms (budget 33.3), worst skip 12 ms, mismatches 0, skip = play yes, holds
core 0, Tutorial 1 - Meet yourself with a crowd: build 0 ms, worst tick 0.01 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd: build 649 ms, worst tick 3.52 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - The rift": no one called "Guard"
core 2000, Level A - Crossroads with a crowd: build 700 ms, worst tick 8.04 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd: build 805 ms, worst tick 4.26 ms (budget 33.3), worst skip 13 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd: build 844 ms, worst tick 4.08 ms (budget 33.3), worst skip 21 ms, mismatches 0, skip = play yes, holds
core 0, Tutorial 1 - Meet yourself with a crowd: build 0 ms, worst tick 0.04 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd: build 993 ms, worst tick 7.02 ms (budget 33.3), worst skip 14 ms, mismatches 0, skip = play yes, holds
core 148, Level A - Crossroads as written, 3 days: build 250 ms, worst tick 2.07 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 148, Level B - Courtyard as written, 3 days: build 306 ms, worst tick 1.17 ms (budget 33.3), worst skip 6 ms, mismatches 0, skip = play yes, holds
core 155, Level C - River as written, 3 days: build 250 ms, worst tick 0.82 ms (budget 33.3), worst skip 2 ms, mismatches 0, skip = play yes, holds
core 0, Tutorial 1 - Meet yourself as written, 3 days: build 0 ms, worst tick 0.06 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1, Tutorial 2 - Borrow a body as written, 3 days: build 2 ms, worst tick 0.08 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 2, Tutorial 3 - The rift as written, 3 days: build 2 ms, worst tick 0.06 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 95, Cabin in the woods as written, 3 days: build 271 ms, worst tick 0.52 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - The rift": no one called "Guard"
core 1000, Level A - Crossroads with a crowd, 3 days: build 1039 ms, worst tick 3.97 ms (budget 33.3), worst skip 8 ms, mismatches 0, skip = play yes, holds
core 1000, Level B - Courtyard with a crowd, 3 days: build 1180 ms, worst tick 2.61 ms (budget 33.3), worst skip 9 ms, mismatches 0, skip = play yes, holds
core 1000, Level C - River with a crowd, 3 days: build 1192 ms, worst tick 2.92 ms (budget 33.3), worst skip 16 ms, mismatches 0, skip = play yes, holds
core 0, Tutorial 1 - Meet yourself with a crowd, 3 days: build 0 ms, worst tick 0.04 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 1000, Cabin in the woods with a crowd, 3 days: build 1264 ms, worst tick 3.57 ms (budget 33.3), worst skip 7 ms, mismatches 0, skip = play yes, holds
level: map "Tutorial 3 - The rift": no one called "Guard"
core 2000, Level A - Crossroads with a crowd, 3 days: build 2012 ms, worst tick 8.21 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 2000, Level B - Courtyard with a crowd, 3 days: build 2336 ms, worst tick 4.69 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
core 2000, Level C - River with a crowd, 3 days: build 2471 ms, worst tick 4.17 ms (budget 33.3), worst skip 29 ms, mismatches 0, skip = play yes, holds
core 0, Tutorial 1 - Meet yourself with a crowd, 3 days: build 0 ms, worst tick 0.06 ms (budget 33.3), worst skip 1 ms, mismatches 0, skip = play yes, holds
core 2000, Cabin in the woods with a crowd, 3 days: build 2147 ms, worst tick 7.24 ms (budget 33.3), worst skip 15 ms, mismatches 0, skip = play yes, holds
data;pathfinding;obstacle course;100;total_ms;206.727
data;pathfinding;obstacle course;100;worst_ms;8.105
data;pathfinding;obstacle course;1000;total_ms;1692.830
data;pathfinding;obstacle course;1000;worst_ms;16.468
data;pathfinding;random layout;100;total_ms;230.619
data;pathfinding;random layout;100;worst_ms;9.230
data;pathfinding;random layout;1000;total_ms;1776.844
data;pathfinding;random layout;1000;worst_ms;9.491
data;pathfinding;cabin;100;total_ms;224.142
data;pathfinding;cabin;100;worst_ms;7.842
data;pathfinding;cabin;1000;total_ms;2064.815
data;pathfinding;cabin;1000;worst_ms;12.790
data;cascade;open ground;1000;blast_ms;0.468
data;cascade;open ground;1000;worst_ms;0.468
data;cascade;open ground;1000;total_ms;15.404
data;replanning;open ground;1000;worst_ms;0.089
data;replanning;open ground;1000;total_ms;16.959
data;cascade;open ground;10000;blast_ms;4.329
data;cascade;open ground;10000;worst_ms;4.329
data;cascade;open ground;10000;total_ms;179.971
data;replanning;open ground;10000;worst_ms;1.574
data;replanning;open ground;10000;total_ms;265.280
data;cascade with paths;obstacle course;1000;blast_ms;0.834
data;cascade with paths;obstacle course;1000;worst_ms;7.941
data;cascade with paths;obstacle course;1000;total_ms;131.616
data;replanning;obstacle course;1000;worst_ms;6.197
data;replanning;obstacle course;1000;total_ms;132.192
data;cascade with paths;obstacle course;2000;blast_ms;1.360
data;cascade with paths;obstacle course;2000;worst_ms;8.383
data;cascade with paths;obstacle course;2000;total_ms;244.815
data;replanning;obstacle course;2000;worst_ms;8.622
data;replanning;obstacle course;2000;total_ms;258.283
data;cascade with paths;random layout;1000;blast_ms;0.642
data;cascade with paths;random layout;1000;worst_ms;13.378
data;cascade with paths;random layout;1000;total_ms;184.796
data;replanning;random layout;1000;worst_ms;7.934
data;replanning;random layout;1000;total_ms;137.714
data;cascade with paths;random layout;2000;blast_ms;1.408
data;cascade with paths;random layout;2000;worst_ms;14.600
data;cascade with paths;random layout;2000;total_ms;303.672
data;replanning;random layout;2000;worst_ms;9.394
data;replanning;random layout;2000;total_ms;289.022
data;cascade with paths;cabin;1000;blast_ms;2.149
data;cascade with paths;cabin;1000;worst_ms;8.532
data;cascade with paths;cabin;1000;total_ms;41.819
data;replanning;cabin;1000;worst_ms;6.608
data;replanning;cabin;1000;total_ms;33.886
data;cascade with paths;cabin;2000;blast_ms;4.016
data;cascade with paths;cabin;2000;worst_ms;7.357
data;cascade with paths;cabin;2000;total_ms;78.374
data;replanning;cabin;2000;worst_ms;7.672
data;replanning;cabin;2000;total_ms;66.624
data;route cap;obstacle course;4;worst_ms;10.254
data;route cap;obstacle course;4;last_up_s;13.833
data;route cap;obstacle course;8;worst_ms;8.491
data;route cap;obstacle course;8;last_up_s;8.300
data;route cap;obstacle course;12;worst_ms;8.242
data;route cap;obstacle course;12;last_up_s;6.400
data;route cap;obstacle course;24;worst_ms;15.342
data;route cap;obstacle course;24;last_up_s;4.433
data;route cap;obstacle course;48;worst_ms;31.324
data;route cap;obstacle course;48;last_up_s;3.467
data;route cap;obstacle course;10000;worst_ms;29.949
data;route cap;obstacle course;10000;last_up_s;3.467
data;rift check;obstacle course;1000;loop_1min_ms;52.056
data;rift check;obstacle course;1000;loop_10min_ms;465.575
data;rocks;obstacle course;1000;worst_ms;10.777
data;rocks;obstacle course;1000;total_ms;1260.886
data;route cap;random layout;4;worst_ms;11.923
data;route cap;random layout;4;last_up_s;12.833
data;route cap;random layout;8;worst_ms;19.776
data;route cap;random layout;8;last_up_s;7.733
data;route cap;random layout;12;worst_ms;14.849
data;route cap;random layout;12;last_up_s;6.000
data;route cap;random layout;24;worst_ms;37.010
data;route cap;random layout;24;last_up_s;4.267
data;route cap;random layout;48;worst_ms;45.133
data;route cap;random layout;48;last_up_s;3.467
data;route cap;random layout;10000;worst_ms;45.016
data;route cap;random layout;10000;last_up_s;3.467
data;rift check;random layout;1000;loop_1min_ms;55.632
data;rift check;random layout;1000;loop_10min_ms;495.812
data;rocks;random layout;1000;worst_ms;13.663
data;rocks;random layout;1000;total_ms;1248.466
data;route cap;cabin;4;worst_ms;7.385
data;route cap;cabin;4;last_up_s;6.833
data;route cap;cabin;8;worst_ms;8.934
data;route cap;cabin;8;last_up_s;4.667
data;route cap;cabin;12;worst_ms;9.307
data;route cap;cabin;12;last_up_s;3.933
data;route cap;cabin;24;worst_ms;9.242
data;route cap;cabin;24;last_up_s;3.467
data;route cap;cabin;48;worst_ms;8.417
data;route cap;cabin;48;last_up_s;3.467
data;route cap;cabin;10000;worst_ms;9.675
data;route cap;cabin;10000;last_up_s;3.467
data;rift check;cabin;1000;loop_1min_ms;45.529
data;rift check;cabin;1000;loop_10min_ms;477.781
data;rocks;cabin;1000;worst_ms;17.799
data;rocks;cabin;1000;total_ms;1691.034
viewer 2000, open ground: average frame 2.73 ms, 99th percentile 4.89 ms, worst 6.38 ms, holds
viewer 2000, obstacle course: average frame 2.88 ms, 99th percentile 5.8 ms, worst 7.75 ms, holds
viewer 2000, random layout: average frame 2.72 ms, 99th percentile 5.53 ms, worst 9.22 ms, holds
viewer 5000, open ground: average frame 5.39 ms, 99th percentile 8.91 ms, worst 12.71 ms, holds
viewer 5000, obstacle course: average frame 6.4 ms, 99th percentile 14.38 ms, worst 18.72 ms, holds
viewer 5000, random layout: average frame 7.89 ms, 99th percentile 16.08 ms, worst 25.43 ms, holds
data;big bomb;headless;1000;tick_worst_ms;2.215
data;big bomb;headless;1000;tick_worst_min_ms;1.888
data;big bomb;headless;1000;tick_worst_max_ms;2.507
data;big bomb;headless;1000;cpu_avg_core;1.041
data;big bomb;headless;1000;cpu_max_core;6.061
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;2.647
data;big bomb;map only;1000;frame_worst_ms;17.530
data;big bomb;map only;1000;cpu_avg_core;37.000
data;big bomb;map only;1000;cpu_max_core;57.700
data;skip;headless;1000;skip_avg_ms;10.964
data;skip;headless;1000;skip_worst_ms;51.965
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.089
data;compare;headless;1000;worst_ms;2.592
data;compare;headless;1000;x_realtime;376.335
data;compare;headless;1000;memory_mb;80.626
data;compare;headless;1000;cpu_avg_core;0.937
data;compare;headless;1000;cpu_max_core;3.052
data;compare;headless;1000;cpu_avg_all;0.078
data;compare;headless;1000;cpu_max_all;0.254
data;compare;map only;1000;avg_ms;2.160
data;compare;map only;1000;worst_ms;11.190
data;compare;map only;1000;memory_mb;140.300
data;compare;map only;1000;cpu_avg_core;22.300
data;compare;map only;1000;cpu_max_core;30.800
data;compare;map only;1000;cpu_avg_all;1.858
data;compare;map only;1000;cpu_max_all;2.567
data;compare;with panels;1000;avg_ms;2.520
data;compare;with panels;1000;worst_ms;6.950
data;compare;with panels;1000;memory_mb;162.400
data;compare;with panels;1000;cpu_avg_core;25.800
data;compare;with panels;1000;cpu_max_core;30.700
data;compare;with panels;1000;cpu_avg_all;2.150
data;compare;with panels;1000;cpu_max_all;2.558
data;skip;map view;1000;skip_avg_ms;23.580
data;skip;map view;1000;skip_worst_ms;58.980
data;skip;headless;2000;skip_avg_ms;26.622
data;skip;headless;2000;skip_worst_ms;126.498
headless on the map in the settings, 2000 entities
data;compare;headless;2000;avg_ms;0.177
data;compare;headless;2000;worst_ms;3.314
data;compare;headless;2000;x_realtime;188.482
data;compare;headless;2000;memory_mb;127.951
data;compare;headless;2000;cpu_avg_core;0.937
data;compare;headless;2000;cpu_max_core;4.551
data;compare;headless;2000;cpu_avg_all;0.078
data;compare;headless;2000;cpu_max_all;0.379
data;compare;map only;2000;avg_ms;2.850
data;compare;map only;2000;worst_ms;9.780
data;compare;map only;2000;memory_mb;180.100
data;compare;map only;2000;cpu_avg_core;26.600
data;compare;map only;2000;cpu_max_core;41.700
data;compare;map only;2000;cpu_avg_all;2.217
data;compare;map only;2000;cpu_max_all;3.475
data;compare;with panels;2000;avg_ms;3.800
data;compare;with panels;2000;worst_ms;9.650
data;compare;with panels;2000;memory_mb;206.500
data;compare;with panels;2000;cpu_avg_core;32.200
data;compare;with panels;2000;cpu_max_core;43.400
data;compare;with panels;2000;cpu_avg_all;2.683
data;compare;with panels;2000;cpu_max_all;3.617
data;skip;map view;2000;skip_avg_ms;54.160
data;skip;map view;2000;skip_worst_ms;137.370
data;build;clean;0;seconds;89.4
data;build;rebuild;0;seconds;24.0
data;duration;core;0;seconds;29.3
data;duration;maps;0;seconds;62.4
data;duration;random;0;seconds;83.0
data;duration;levels;0;seconds;124.2
data;duration;suite;0;seconds;148.5
data;duration;windows;0;seconds;254.6
data;duration;big bomb;0;seconds;168.6
data;duration;headless;0;seconds;594.8
data;duration;total;0;seconds;1586.9
```

## 0.56, 2027-01-02 18:54, AMD Ryzen 5 1600 Six-Core Processor
```
data;big bomb;headless;1000;tick_worst_ms;2.392
data;big bomb;headless;1000;tick_worst_min_ms;2.002
data;big bomb;headless;1000;tick_worst_max_ms;6.480
data;big bomb;headless;1000;cpu_avg_core;0.937
data;big bomb;headless;1000;cpu_max_core;7.506
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;2.684
data;big bomb;map only;1000;frame_worst_ms;12.480
data;big bomb;map only;1000;cpu_avg_core;31.900
data;big bomb;map only;1000;cpu_max_core;43.700
data;skip;headless;1000;skip_avg_ms;11.975
data;skip;headless;1000;skip_worst_ms;56.952
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.077
data;compare;headless;1000;worst_ms;2.322
data;compare;headless;1000;x_realtime;432.251
data;compare;headless;1000;memory_mb;80.888
data;compare;headless;1000;cpu_avg_core;0.625
data;compare;headless;1000;cpu_max_core;3.116
data;compare;headless;1000;cpu_avg_all;0.052
data;compare;headless;1000;cpu_max_all;0.260
data;build;rebuild;0;seconds;27.6
data;duration;big bomb;0;seconds;154.5
data;duration;headless;0;seconds;80.7
data;duration;total;0;seconds;273.1
```

## 0.57, 2027-01-02 19:11, AMD Ryzen 5 1600 Six-Core Processor
```
data;big bomb;headless;1000;tick_worst_ms;2.283
data;big bomb;headless;1000;tick_worst_min_ms;2.059
data;big bomb;headless;1000;tick_worst_max_ms;2.400
data;big bomb;headless;1000;cpu_avg_core;0.625
data;big bomb;headless;1000;cpu_max_core;3.121
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.812
data;big bomb;map only;1000;frame_worst_ms;19.280
data;big bomb;map only;1000;cpu_avg_core;34.400
data;big bomb;map only;1000;cpu_max_core;47.600
data;rewind;headless;1000;rewind_avg_ms;0.184
data;rewind;headless;1000;rewind_worst_ms;31.849
data;skip;headless;1000;skip_avg_ms;11.445
data;skip;headless;1000;skip_worst_ms;54.365
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.081
data;compare;headless;1000;worst_ms;2.302
data;compare;headless;1000;x_realtime;409.978
data;compare;headless;1000;memory_mb;80.736
data;compare;headless;1000;cpu_avg_core;0.468
data;compare;headless;1000;cpu_max_core;1.561
data;compare;headless;1000;cpu_avg_all;0.039
data;compare;headless;1000;cpu_max_all;0.130
data;build;rebuild;0;seconds;25.4
data;duration;big bomb;0;seconds;152.5
data;duration;headless;0;seconds;78.3
data;duration;total;0;seconds;266.3
```

## 0.58, 2027-01-02 20:02, AMD Ryzen 5 1600 Six-Core Processor
```
data;big bomb;headless;1000;tick_worst_ms;2.097
data;big bomb;headless;1000;tick_worst_min_ms;1.910
data;big bomb;headless;1000;tick_worst_max_ms;4.529
data;big bomb;headless;1000;cpu_avg_core;0.625
data;big bomb;headless;1000;cpu_max_core;9.330
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.771
data;big bomb;map only;1000;frame_worst_ms;11.260
data;big bomb;map only;1000;cpu_avg_core;31.500
data;big bomb;map only;1000;cpu_max_core;46.900
data;rewind;headless;1000;rewind_avg_ms;0.200
data;rewind;headless;1000;rewind_worst_ms;4.929
data;skip;headless;1000;skip_avg_ms;12.624
data;skip;headless;1000;skip_worst_ms;60.242
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.083
data;compare;headless;1000;worst_ms;2.355
data;compare;headless;1000;x_realtime;400.426
data;compare;headless;1000;memory_mb;80.835
data;compare;headless;1000;cpu_avg_core;0.625
data;compare;headless;1000;cpu_max_core;4.593
data;compare;headless;1000;cpu_avg_all;0.052
data;compare;headless;1000;cpu_max_all;0.383
data;build;rebuild;0;seconds;29.1
data;duration;big bomb;0;seconds;154.8
data;duration;headless;0;seconds;79.7
data;duration;total;0;seconds;274.6
```

## 0.59, 2027-01-02 20:41, AMD Ryzen 5 1600 Six-Core Processor
```
data;big bomb;headless;1000;tick_worst_ms;2.288
data;big bomb;headless;1000;tick_worst_min_ms;2.187
data;big bomb;headless;1000;tick_worst_max_ms;2.628
data;big bomb;headless;1000;cpu_avg_core;0.833
data;big bomb;headless;1000;cpu_max_core;4.664
data;big bomb;headless;1000;last_up_s;4.367
data;big bomb;map only;1000;tick_worst_ms;1.822
data;big bomb;map only;1000;frame_worst_ms;12.030
data;big bomb;map only;1000;cpu_avg_core;32.200
data;big bomb;map only;1000;cpu_max_core;50.000
data;rewind;headless;1000;rewind_avg_ms;0.195
data;rewind;headless;1000;rewind_worst_ms;5.308
data;skip;headless;1000;skip_avg_ms;11.773
data;skip;headless;1000;skip_worst_ms;55.999
headless on the map in the settings, 1000 entities
data;compare;headless;1000;avg_ms;0.086
data;compare;headless;1000;worst_ms;2.402
data;compare;headless;1000;x_realtime;389.386
data;compare;headless;1000;memory_mb;80.470
data;compare;headless;1000;cpu_avg_core;0.937
data;compare;headless;1000;cpu_max_core;3.103
data;compare;headless;1000;cpu_avg_all;0.078
data;compare;headless;1000;cpu_max_all;0.259
data;build;rebuild;0;seconds;29.7
data;duration;big bomb;0;seconds;155.5
data;duration;headless;0;seconds;80.2
data;duration;total;0;seconds;275.7
```
