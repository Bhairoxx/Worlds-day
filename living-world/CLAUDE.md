# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Repository state

Living World is a Windows desktop native C++17/raylib project. The current implementation is an early procedural isometric neighbourhood prototype, not yet the full simulation described by the project brief. Preserve existing generated assets and source packs; do not replace the native project with a browser, Unity, Unreal, or Python game.

Current tracked project inputs include:

- `CMakeLists.txt`: CMake configuration, C++17 target, and FetchContent raylib 5.5 dependency.
- `build.bat`: direct MSVC build that needs no CMake and no network. This is the primary build path in the current environment.
- `src/main.cpp`: the single-file executable containing the renderer, asset cache, world/simulation wiring, HUD and UI panels.
- `src/world.h`, `src/world.cpp`: the 80x80 `WorldDefinition` — terrain, landmarks, 22 buildings.
- `src/simulation.h`, `src/simulation.cpp`: `PopulationSimulation` (110 residents) and `NavigationGrid` (terrain-aware BFS pathfinding).
- `tools/probe.cpp`: headless verification harness for world connectivity and resident movement.
- `tools/build_assets.py`: Pillow-based asset pipeline. It reads downloaded packs from the sibling `_assets` directory and regenerates `assets/buildings`, `assets/cars`, `assets/characters`, and `assets/manifest.json`.
- `assets/`: generated PNG artwork and manifest. Buildings and characters are loaded at runtime through `AssetCache`; `cars`, `tiles` and `sprites` are present but not yet used.
- `.tools/raylib-src`: vendored shallow clone of raylib 5.5, used by `build.bat`.
- `PROGRESS.md`: project progress dashboard.
- `saves/`: intended runtime save location. Save/load is not implemented.

No repository-specific Cursor rules, `.cursorrules`, Copilot instructions, tests, or lint configuration were present during initialization.

## Commands

Run commands from `D:\Worlds Day\living-world`.

### Build

Preferred (no CMake, no network — raylib is vendored in `.tools/raylib-src`):

```text
build.bat
```

Produces `build/living-world.exe` and `build/probe.exe`. This script compiles raylib 5.5 plus the three game sources with MSVC.

CMake remains available if you install it:

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Expected executable locations then depend on the generator:

- Single-config generators: `build/bin/living-world.exe`
- Visual Studio multi-config generators: commonly `build/Release/living-world.exe`

Check tool availability with:

```text
where cmake
where cl
where g++
where clang++
where ninja
```

Do not repeatedly attempt installation or silently install external software. If tools are missing, report the exact missing tools and continue with work that does not require compilation.

### Run

```text
build\living-world.exe
```

Assets are resolved at compile time via `LW_ASSET_ROOT`, which `build.bat` points at `<repo>/assets`.

### Verify

```text
build\probe.exe
```

`tools/probe.cpp` builds without opening a raylib window and reports walkable tile count, place-to-place reachability, and how many residents actually move over a simulated day. It is the fastest way to catch a pathfinding connectivity regression.

### Asset pipeline

The asset generator requires Python and Pillow and expects the original downloaded packs under the sibling `_assets` directory:

```text
python tools/build_assets.py
```

This command deletes and recreates the generated `assets/buildings`, `assets/cars`, `assets/characters`, `assets/tiles`, and `assets/sprites` subdirectories before rewriting the manifest. Inspect the source-pack paths and output before running it. Never delete or overwrite original packs in `_assets`.

## Architecture

### Current runtime

`src/main.cpp` currently owns nearly all runtime behaviour:

1. Initializes raylib and the window.
2. Generates the world via `WorldDefinition::generate()` (80x80 grid, 8 landmarks, 22 buildings).
3. Derives `WorldPlace` records from `WorldDefinition::buildings`, assigning a `DestinationKind` (Home / Shop / Park / Workplace) from the building label. **Ten of the 22 buildings are `HOMES A`-`HOMES J`**; without them residents have no Home destination.
4. Builds `NavigationGrid` from the world and the places, then creates 110 residents seeded with `std::mt19937` seed `7`, each spawned at its own Home entrance.
5. Processes keyboard/mouse input for pause, camera pan, zoom, WASD player movement, `F` camera-follow, and click-to-select resident.
6. Advances simulation time and updates needs/mood/schedule/paths while unpaused.
7. Renders the terrain grid with screen culling, buildings, residents, the player avatar, sky/sun, HUD and the selected-resident panel.

Resident movement is path-based, not line-of-sight: `choosePlan` picks the scheduled destination, `findPath` computes a BFS route once, and `moveResident` walks the cached node list and restores the planned activity on arrival.

Two ordering rules in `world.cpp` are load-bearing and easy to break:

- **Roads are drawn after water.** Water fills first, then the road lattice overwrites water tiles so roads act as bridges. Drawing water last severs the map into disconnected regions and `findPath` fails across them.
- **Residential buildings must exist.** No `Home` places means no valid spawn and no returning home.

### Asset pipeline

`tools/build_assets.py` generates the artwork that the renderer loads. It quantizes and crops Cozy-style source artwork, generates directional building and car sprites, and recolours character animations into variants. It writes metadata to `assets/manifest.json`. The manifest stores dimensions, crop offsets, directions, and character frame lists.

Runtime naming is `buildings/{asset}_{NE,NW,SE,SW}.png` and `characters/idle_{S,SE,E,NE,N,NW,W,SW}_v{00..11}_00.png`. `AssetCache` probes the filesystem on first use and returns `nullptr` when a file is missing, and the renderer falls back to procedural shapes — so a partial asset set still renders, but always check `tools/build_assets.py` output before assuming an asset exists.

### Intended evolution

As the game grows, split the current monolithic `main.cpp` into maintainable modules rather than adding every system to that file. Keep simulation independent from rendering so the same world state can be advanced at normal speed or through an offline catch-up path. Likely boundaries are world/time, residents and needs, schedules/jobs, navigation, relationships/memories/knowledge, economy/businesses, assets/rendering, UI, persistence, and audio. Add each boundary only when implementation requires it; do not create empty speculative modules.

For performance at 100–500 residents, use different simulation frequencies, spatial lookup/pathfinding, cached textures/metadata, and event-driven updates. Avoid full-frequency per-frame work for every resident when a lower-rate simulation tick is sufficient.

### Persistence

Save/load is not implemented. There is no `saveGame` function in the current runtime and no save file is written. When adding persistence, version the format *before* writing anything, and retain safe handling for missing, malformed, and incompatible saves. Offline progression should advance the world clock and needs without simulating every frame that elapsed while the application was closed.

### Linking raylib manually (gotchas)

If you build raylib by hand rather than through `build.bat` or CMake, these will cost you an hour:

- `rcore.c` needs `-I .tools/raylib-src/src/external/glfw/include` or it fails on `GLFW/glfw3.h`.
- There is no `rlgl.c` to compile in raylib 5.5. `rlgl.h` is the implementation (`RLGL_IMPLEMENTATION`), and `rcore.c` already pulls it in through `rcore_desktop_glfw.c`. Adding a separate rlgl translation unit causes duplicate-symbol errors.
- Do not use an object filename containing a dot (`/Fo:ray_rcore.c.obj`) — the object goes missing and you get a wall of unresolved externals.

## Working constraints specific to this project

- Use native C++17 or newer with raylib for the game.
- Keep the game playable offline; optional AI/LLM features must not be required for core simulation.
- Use existing artwork where it matches one coherent visual style. Do not permanently replace detailed artwork with coloured rectangles or mix incompatible asset packs without documenting the decision.
- Do not claim a feature is complete merely because code exists: update `PROGRESS.md` only after implementation and meaningful testing.
- Update `PROGRESS.md` after meaningful milestones with honest completion status, current build/test results, integrated and missing assets, blockers, and next task.
- Append a chronological entry to `DEVELOPMENT_LOG.md` after each work session. Include date/time, changed files, implemented features, tests, build/launch results, remaining issues, and next steps.
- Keep `README.md` current with requirements, build/run commands, controls, asset structure, save location, and limitations once it exists.
- Preserve the original HTML prototype if it is found elsewhere in the project tree, and preserve original source asset packs.
