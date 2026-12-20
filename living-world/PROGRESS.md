# Living World Progress

## Overall status
- **Estimated completion:** 18% of the complete simulation vision.
- **Current stage:** Connected, playable world foundation — the game builds, links, launches and runs.
- **This session:** Integrated the 80x80 world and the 110-resident simulation into the active renderer, replaced the legacy 40x40 setup, wired the navigation grid to real terrain and building footprints, and made every resident follow a BFS path to its scheduled destination. All of this was compiled, linked and verified by a headless probe.

## Completed
- [x] C++17/raylib 5.5 project scaffold.
- [x] Native isometric renderer with terrain-specific tiles, screen culling, buildings and 8-direction characters.
- [x] 110-resident population data model (identity, personality, schedule, needs, relationships, memories, life events).
- [x] `src/simulation.h` / `.cpp` — resident data, needs ticking, schedule decisions, world-aware navigation grid.
- [x] `src/world.h` / `.cpp` — 80x80 grid, terrain, landmarks and 22 buildings.
- [x] `NavigationGrid::build(const WorldDefinition&, places)` seeds walkability from terrain cells, blocks building footprints, then punches entrances back in so residents can always stand at the door they are heading for.
- [x] `NavigationGrid::findPath` BFS over the real terrain/building grid; residents cache and follow the resulting node list.
- [x] Road lattice drawn after water in `world.cpp`, so road tiles act as bridges and no district is severed — **all 506 place-to-place routes are reachable** (verified by `tools/probe.cpp`).
- [x] 10 residential "HOMES A-J" buildings so residents have real Home destinations and spawn at them.
- [x] Player avatar with WASD movement, terrain + building collision, and F-to-follow.
- [x] Resident selection (click) with an identity/personality/activity/needs panel.
- [x] `build.bat` — direct MSVC build, no CMake needed. Verified reproducible from a clean `build/` directory.

## Current work
- [ ] Rendering of the remaining districts (forest interior, fields, track) with proper art rather than flat colour tiles.
- [ ] Sun/sky transitions, night lighting, weather and environmental effects.
- [ ] Performance profiling of the 80x80 draw loop.

## Not started
- [ ] Three distinct connected towns and bridge travel.
- [ ] Full asset-backed terrain, nature, wildlife and racing art.
- [ ] Complete building interiors and interactions.
- [ ] Relationships, beliefs, knowledge, consequences and crime systems.
- [ ] Economy, businesses, phones, news and social media.
- [ ] Wildlife species simulation and unique black panther.
- [ ] Vehicles, racing events and traffic.
- [ ] Audio, complete persistence, offline progression and packaging.

## Assets and gaps
- **Integrated:** buildings (`buildings/{asset}_{NE,NW,SE,SW}.png`) and 8-direction characters (`characters/idle_{dir}_v{00..11}_00.png`). Both load through `AssetCache` and fall back to procedural shapes when a file is absent.
- **Available on disk, not yet used:** `assets/cars/` (8-direction PNGs), `assets/tiles/`, `assets/sprites/`.
- **Not yet sourced:** terrain tiles, bridge pieces, coherent forest/water-edge art, racing facilities, service vehicles, wildlife sprites, audio.
- Original source packs remain preserved.

## Build and test status
- **Toolchain:** MSVC 14.44.35207 (Visual Studio 2022 Community) via `vcvars64.bat`. CMake was not available and is not required.
- **raylib source:** vendored shallow clone at `.tools/raylib-src` (raylib 5.5). `rcore.c` already pulls in rlgl + glad through `rcore_desktop_glfw.c`, so no separate rlgl translation unit is linked — adding one causes duplicate-symbol errors.
- **Build:** `build.bat` from the project root. Verified: a clean build (deleted `build/`) produces `build/living-world.exe` (964 KB) and `build/probe.exe` with exit code 0 and no compiler warnings.
- **Run:** the executable launches and exits cleanly (exit code 0).
- **Test:** `tools/probe.cpp` is a headless verification harness (no raylib window) that reports:
  - `places=23  walkable tiles=6000 / 6400`
  - `place-to-place reachable: 506 / 506`
  - `residents=110  moved during simulated day: 110  stayed put: 0`

## Known issues
- `main.cpp` remains one dense file holding rendering, asset caching, simulation driving and application orchestration. Splitting it is the next architectural step.
- Terrain is flat colour, not art-backed. There is no weather, no night lighting beyond the sky tint, and no audio.
- Save/load is not implemented.
- `build.bat` hardcodes the Visual Studio 2022 Community `vcvars64.bat` path; other installations need an edit.

## Next task
- Split `main.cpp` into renderer, asset-cache and environment modules, keeping `main.cpp` as orchestration.
- Then art-backed terrain, culling/profiling of the 80x80 loop, and day-night lighting.