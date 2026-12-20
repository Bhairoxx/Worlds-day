# TODO.md

## Immediate Tasks (integration foundation)
- [x] Integrate `WorldDefinition` into the active renderer in `main.cpp`
- [x] Integrate `PopulationSimulation` into `main.cpp` and remove duplicate legacy resident state
- [x] Replace fixed 40x40 render loop with 80x80 world grid and culling
- [x] Add per-resident cached BFS paths in `Resident`
- [x] Modify `moveResident` to follow BFS path nodes instead of direct movement
- [x] Add proper home, shop, workplace, park, school, clinic destinations in `WorldPlace`
- [ ] Add save/load functionality to `main.cpp`
- [x] Add player entity with WASD movement and collision against `WorldDefinition::isWalkable`
- [x] Add resident selection UI panel showing identity, personality, activity and needs
- [x] `NavigationGrid::build` blocks water and building footprints, keeps entrances reachable
- [x] Road lattice doubles as bridges so every district is path-connected (506/506 routes verified)
- [x] `tools/probe.cpp` headless verification of connectivity and resident movement
- [x] `build.bat` direct MSVC build, verified reproducible from a clean directory

## Mid-Term Tasks
- [ ] Split `main.cpp` into renderer / asset-cache / environment / orchestration modules
- [x] Add camera zoom and follow mechanics
- [ ] Implement environmental lighting, clouds, rain, fog and wind
- [ ] Art-backed terrain (forests, water edges, racing facilities) instead of flat colour tiles
- [ ] Add profiling and performance optimization for the 80x80 draw loop
- [ ] Implement relationship system with friendship/romance/trust
- [ ] Add economy and business systems
- [ ] Implement vehicles and traffic simulation
- [ ] Add police/crime system with investigations
- [ ] Add wildlife species and ecosystem simulation
- [ ] Expand to multiple connected towns with bridge travel
- [ ] Implement phone messaging and old computer systems
- [ ] Add aging, families and generational mechanics
- [ ] Complete save/load and offline progression system
- [ ] Add audio system with ambient sounds and voice events

## Long-Term Vision
- Multiple distinct connected towns with bridge travel
- Full asset-backed terrain, nature, wildlife and racing art
- Complete building interiors and interactions
- Relationships, beliefs, knowledge and consequences
- Economy and businesses
- Vehicles, traffic and player driving
- Racing circuit with events
- Police/crime investigations and legal consequences
- Wildlife ecosystems and species simulation
- Phones, messaging, news and old computer systems
- Aging, families, generations and succession
- Complete save/load and offline progression
- Polished UI, performance and stability