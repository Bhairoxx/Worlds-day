# Architecture Overview

## Core Modules

### World (src/world.h/.cpp)
- `WorldDefinition`: 80x80 terrain grid with `generate()`, `inBounds()`, `isWalkable()`
- `WorldCell`: terrain enum (Grass, Road, Pavement, Forest, Water, Hill, Field, Track), walkability, vehicle flag, elevation
- `Landmark`: named locations with kind, tile, size and tint (8 landmarks in the generated world)
- `WorldBuilding`: structures with asset reference, tile, entrance and movement blocking (22 buildings)
- Responsible for world generation, terrain state and building placement

**Generation order matters.** The road lattice is applied *after* the water bands in `generate()`, so road tiles overwrite water and act as bridges. Drawing water last would sever the map into disconnected regions and break pathfinding.

**Residential supply.** Ten of the 22 buildings are `HOMES A`–`HOMES J`. Without them residents have no `Home` destination and the simulation cannot place them at a door.

### Population (src/simulation.h/.cpp)
- `PopulationSimulation`: manages 110 residents — identity, needs, schedules, destinations
- `Resident`: position, previous position, waypoint, activity, planned activity, needs, relationships, memories, life events, cached `path` + `pathStep`
- `NavigationGrid`: 80x80 walkable grid with BFS pathfinding
- Handles time progression, needs updates and movement logic

### Renderer (src/main.cpp)
- `AssetCache`: texture cache keyed by relative path, `nullptr` when the file is absent
- `ViewBuilding`: building rendering with directional facade selection
- `drawResident`: character rendering with 8-direction sprite selection
- `drawBuilding`: building rendering with procedural fallbacks for missing assets
- Main loop: world culling, building rendering, resident rendering, UI, sky/sun, player avatar

## Integration Points
- `WorldDefinition::generate()` called once during initialization
- `PopulationSimulation::initialise()` spawns each resident at its own Home entrance
- `NavigationGrid::build(world, places)` seeds walkability from terrain cells, blocks building footprints, then punches a ring around every entrance back to walkable
- `PopulationSimulation::update()` calls `choosePlan()` (schedule -> destination), computes a BFS path once, then `moveResident()` walks the cached node list
- Rendering reads `WorldCell` terrain and `WorldBuilding` assets; simulation never draws

## Movement flow
```
choosePlan()  -> schedule entry -> Destination (home / workplace / shop / park)
             -> waypoint = entrance, path cleared
update()      -> path empty?  findPath(position, waypoint)  -> cache nodes
moveResident()-> walk node[i]; on arrival restore planned activity, drop "travelling"
```

## Current Limitations
- `main.cpp` still holds rendering, asset caching, simulation driving and orchestration in one dense file
- No save/load
- Terrain is flat colour, not art-backed
- Environment is sky colour + sun disc only; no night lighting, weather or audio
- `AssetCache` probes the filesystem on first use and silently falls back to shapes

## Build
- `build.bat` compiles raylib 5.5 from the vendored `.tools/raylib-src` clone plus the three game sources, and links `build/living-world.exe`. No CMake required.
- `rcore.c` already includes rlgl and glad through `rcore_desktop_glfw.c`. Do **not** add a separate rlgl translation unit — it causes duplicate-symbol link errors. `rcore.c` also needs `-I .tools/raylib-src/src/external/glfw/include`.

## Verification
- `tools/probe.cpp` builds without a raylib window and reports walkable tile count, place-to-place reachability, and how many residents actually move over a simulated day.

## Future Expansion
- Modular renderer separate from simulation
- Save/load with versioned format
- Additional asset types (terrain, wildlife, vehicles)
- Weather system (clouds, rain, fog, wind)
- Multiple connected towns with bridge travel
- Economy and business systems