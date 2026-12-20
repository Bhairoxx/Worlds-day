# Living World

Native C++17/raylib Windows isometric world simulation.

## Current status

The game builds, links, launches and runs. The 80×80 world and the 110-resident simulation are wired into the active renderer: terrain tiles, 22 buildings with facade art, 110 residents following BFS paths to their scheduled destinations, a walkable player avatar, and click-to-select resident inspection. No CMake is required.

## Build

Requirements: Windows, Visual Studio 2022 Community with "Desktop development with C++". raylib 5.5 source is vendored at `.tools/raylib-src`, so no network access is needed.

```text
build.bat
```

This compiles raylib 5.5 from the vendored source plus the three game sources, and links two executables: `build/living-world.exe` (the game) and `build/probe.exe` (headless verification).

The CMake path is still valid if you install CMake 3.20+:

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Check tools with `where cmake`, `where cl`, `where g++`, `where clang++`, and `where ninja`.

## Run

```text
build\living-world.exe
```

Assets are resolved at compile time through `LW_ASSET_ROOT`, which `build.bat` points at `<repo>/assets`.

## Current controls

| Input | Action |
|---|---|
| `Space` | pause/resume simulation |
| `WASD` or arrows | pan camera (player also moves with WASD; `F` toggles camera-follow) |
| `+` / `-` | zoom in / out |
| Left click | select the nearest resident |
| `F` | toggle camera-follow on the player avatar |

## Architecture

- `src/main.cpp`: isometric renderer, asset cache, world/simulation wiring, HUD and UI panels. Still one dense file; splitting it is the next step.
- `src/world.h/.cpp`: 80×80 world model — terrain, landmarks, 22 buildings. Road lattice is drawn **after** water so road tiles act as bridges and keep every district path-connected.
- `src/simulation.h/.cpp`: resident identity, schedules, needs, memories, relationships; `NavigationGrid` builds walkability from terrain + building footprints and punches entrances back in; residents cache and walk BFS paths.
- `CMakeLists.txt`: raylib dependency and native executable sources.
- `tools/probe.cpp`: headless verification harness (no window).

## Verification

`build.bat` also builds `build\probe.exe`, a headless harness that opens no raylib window and reports connectivity plus real movement:

```text
build\probe.exe
```

Current results on the tree:

```
places=23  walkable tiles=6000 / 6400
place-to-place reachable: 506 / 506
residents=110  moved during simulated day: 110  stayed put: 0
```

`506 / 506` reachable is the check that matters: water bands in world generation could sever the map into isolated regions, which would make pathfinding silently fail. `build\probe.exe` catches that regression without launching the game.

## World foundation

The generated world contains a town centre with paving, a residential band (`HOMES A`–`J` and the riverside cluster), a market/bakery/cafe/park/school/clinic/offices town quarter, a north-east racing region with grandstands, paddock and pit garages, a west woodland belt, east and south farmland, a vertical river and a lake. All of it is reachable by the pathfinder.

## Assets

- `assets/buildings`: generated Cozy-style building facades (`{asset}_{NE,NW,SE,SW}.png`), loaded by the renderer.
- `assets/characters`: generated directional character artwork (`idle_{dir}_v{00..11}_00.png`), loaded by the renderer.
- `assets/cars`, `assets/tiles`, `assets/sprites`: present on disk, not yet integrated.
- `assets/manifest.json`: generated metadata.
- `tools/build_assets.py`: asset conversion pipeline from sibling `_assets` source packs.

Missing textures fall back to procedural shapes at runtime, so a partial asset set still renders.

Original source packs must be preserved. New assets must match the existing isometric perspective, scale, palette and pixel density. 3D models cannot be used directly by the 2D raylib renderer; they require a deliberate sprite-rendering/conversion pipeline.

## Saves

Not implemented. Save/load and offline progression are future work, and the save format should be versioned before it is written.

## Documentation

- `PROGRESS.md`: milestone dashboard with verified build/run/test status.
- `DEVELOPMENT_LOG.md`: chronological changes and test status.
- `ARCHITECTURE.md`: module responsibilities and the build/link constraints that matter.
- `ASSET_REQUIREMENTS.md`: asset gaps.
- `TODO.md`: task breakdown.
- `CLAUDE.md`: repository guidance.

## Known limitations

- `main.cpp` still concentrates rendering, asset caching, simulation driving and orchestration.
- Terrain is flat colour rather than art-backed; no night lighting, weather or audio.
- No save/load.
- `build.bat` hardcodes the Visual Studio 2022 Community `vcvars64.bat` path; other installations need an edit.
- Three connected towns, bridge travel, wildlife, economy, crime, phones, racing simulation and complete persistence remain future work.