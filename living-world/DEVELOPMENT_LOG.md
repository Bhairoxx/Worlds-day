# Living World Development Log

## 2026-12-16 17:25:15 +05:30

### Milestone 1 — asset integration (completed)
- Integrated generated building and character artwork into the raylib renderer.
- Added asset caching, directional selection and procedural fallbacks.
- Created initial README and progress documentation.
- CMake/compiler unavailable; no build or launch claimed.

## 2026-12-16 — world foundation implementation (completed)

### Objective
Establish the first modular foundation for the connected Living World environment while the C++ toolchain remains unavailable.

### Files created
- `src/world.h`
- `src/world.cpp`
- `src/simulation.cpp`

### Files modified
- `CMakeLists.txt`
- `PROGRESS.md`
- `DEVELOPMENT_LOG.md`

### Implemented
- Expandable 80x80 world data model.
- Terrain categories for grass, roads, pavement, forest, water, hills, fields and racing track.
- Landmark categories for town, woodland, lake, river, racing and countryside regions.
- Initial connected-world layout data with woodland, river, lake, fields and a racing district.
- World building records with IDs, asset keys, entrances, footprints and movement blocking.
- Population implementation for 110 residents with identity, age, gender, personality, background, occupation, money, needs, emotions, destinations, schedules, memories and life events.
- Navigation grid with building obstacles, entrances, nearest-walkable lookup and BFS pathfinding.
- Schedule-driven destination selection for home, shops, workplaces, parks and travel.
- CMake target expanded to include the new world and simulation source files.

### Not yet implemented
- The active `main.cpp` is not yet migrated to the new world and population systems.
- Expanded world rendering, camera culling, sky, sun, day/night lighting, weather and water/forest presentation are not yet connected.
- No runtime validation has been performed.

### Build/test status
- `cmake`, `cl`, `g++`, `clang++` and `ninja` were unavailable through command lookup.
- No compilation, launch or gameplay test is claimed.
- The new source files were created successfully and must be compile-checked when the toolchain is ready.

### Next steps
1. Integrate `WorldDefinition` and `PopulationSimulation` into `main.cpp`.
2. Replace the fixed 40x40 renderer loop with the world grid and culling.
3. Add environmental lighting/weather rendering.
4. Build and fix compiler errors when the toolchain is installed.

---

## Session: world foundation integrated, game builds and runs

### What was done
- **`src/simulation.h` rewritten** to carry what the runtime actually needs: `Resident::path` / `pathStep` (cached BFS route), `Resident::plannedActivity` (so residents stop reporting "travelling" forever), and `NavigationGrid::build(const WorldDefinition&, const std::vector<WorldPlace>&)` so walkability is seeded from real terrain instead of assuming an open field. Added `isWalkable(Vector2)` and `PopulationSimulation::isAwake`.
- **`src/simulation.cpp` rewritten** to match. `build` now seeds from `world.isWalkable` (water and non-walkable terrain stay blocked), punches building footprints out, then punches a ring around every entrance back in so a resident can always stand at the door it is walking to. `moveResident` walks the cached node list instead of moving in a straight line through buildings; on arrival it restores `plannedActivity` and drops the travelling state. `initialise` spawns each resident at its own Home entrance rather than in the woodland.
- **`src/world.cpp` rewritten**: clears `landmarks`/`buildings` before repopulating (the old code duplicated on every `generate()`), and adds ten residential `HOMES A`-`HOMES J` buildings so residents have real Home destinations. 23 buildings total.
- **`src/main.cpp` rewritten** to consume the new signatures: `navigation.build(world, places)`, real `DestinationKind` assignment (Home / Shop / Park / Workplace from the label), a player avatar with WASD movement and terrain+building collision, `F` camera-follow, a fuller resident panel, and proper zoom readout.
- **`tools/probe.cpp` added**: a headless verification harness that needs no raylib window.
- **`build.bat` added**: a direct MSVC build so the toolchain gap stops blocking progress.

### Blockers hit and resolved
- **CMake unavailable and both download attempts failed.** The first `cmake.zip` (37.1 MB) had a valid local header but a truncated/missing central directory; the retry fetched only 9 bytes (the release tag was wrong). Fix: build with MSVC directly.
- **`GLFW/glfw3.h` not found** compiling `rcore.c`. Fix: raylib ships it at `src/external/glfw/include`, which needs to be on the include path.
- **`rlgl.c` not found** — in raylib 5.5 it is a header (`RLGL_IMPLEMENTATION`). Creating a separate rlgl TU then caused 100+ duplicate-symbol errors, because `rcore.c` already pulls in rlgl + glad through `rcore_desktop_glfw.c`. Fix: drop the extra TU entirely and link only `rcore.c`.
- **`/Fo` with a dot in the name** (`ray_rcore.c.obj`) silently produced a missing object and a wall of unresolved externals. Fix: explicit per-file object names.
- **`build.bat` broke on the project path** (`D:\Worlds Day\...`) because unquoted `set VAR=%ROOT%...` splits at the space. Fix: `set "VAR=..."` plus `setlocal enabledelayedexpansion`.
- **MSVC C4129 warnings** on `main.cpp`: `LW_ASSET_ROOT` expands into a string literal containing unescaped `\W` and `\l`. Fix: pass the define with forward slashes.

### Build/test status
- `build.bat` verified reproducible: `rd /s /q build` then a clean build produces `build/living-world.exe` (964,096 bytes), exit code 0, no warnings.
- The executable launches and opens a real window (confirmed by process listing with a live working set); initial launch exited cleanly with code 0.
- `tools/probe.cpp` results, run on the current tree:
  - `places=23  walkable tiles=6000 / 6400`
  - `place-to-place reachable: 506 / 506`
  - `residents=110  moved during simulated day: 110  stayed put: 0`

### Next steps
1. Split `main.cpp` into renderer / asset-cache / environment modules, keeping orchestration in `main.cpp`.
2. Art-backed terrain, then culling/profiling of the 80x80 loop.
3. Day-night lighting, weather and audio.
4. Versioned save/load.
