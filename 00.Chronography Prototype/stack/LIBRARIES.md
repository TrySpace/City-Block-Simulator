# Libraries and build
Dependencies are fetched by CMake and pinned to a release tag (set in `sim/CMakeLists.txt`). The first configure needs internet.

| Library | Tag | Used by |
|---|---|---|
| SDL3 (static) | `release-3.4.22` | viewer: window, input, 2D drawing |
| Dear ImGui | `v1.93.1` | viewer: panels |
| nlohmann/json | `v3.12.0` | settings files |

## Verified environment
Windows 11, Visual Studio Community 2026 with C++ tools (MSVC 19.52, toolset v145), CMake 4.4.4. No warnings at `/W4` in our code.

## Commands (PowerShell, from the prototype folder)
```powershell
cmake -S sim -B sim/build -G "Visual Studio 18 2026" -A x64
```
```powershell
cmake --build sim/build --config Release
```
```powershell
ctest --test-dir sim/build -C Release --output-on-failure
```
```powershell
.\sim\build\Release\sim_bench.exe 1000 10000
```
```powershell
.\builds\v0.8.1\sim_viewer_v0.8.1.exe
```
Release builds of the viewer go to `builds\v<version>\` (see Versions in `../IMPLEMENTATION.md`).
`-DSIM_BUILD_VIEWER=OFF` builds only the core, tests and benchmark (no SDL or ImGui download).
