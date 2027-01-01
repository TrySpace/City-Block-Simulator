# C++ rules
- C++20. The simulation core is a static library with no SDL, ImGui or Unreal dependencies.
- No floating point in simulation state or logic. Positions are int32 millimetres; use int64 for intermediate maths.
- Fixed tick. The core never reads the wall clock.
- Randomness only through the project's own seeded generator (not `std::rand` or `std::*_distribution`).
- Iterate entities in a fixed order. No results that depend on hash-map order or thread timing.
- Comments explain what a function does and how, so it can be understood without reading the code.
