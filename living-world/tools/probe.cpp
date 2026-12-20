// Headless connectivity probe for the Living World world definition.
// Builds the navigation grid exactly the way the game does, then reports
// how many residents have a reachable route to every scheduled destination.
// This catches "water band severs the map" regressions without launching raylib.
#include "../src/simulation.h"
#include <cstdio>
#include <vector>

int main() {
  lw::WorldDefinition world;
  world.generate();

  std::vector<lw::WorldPlace> places;
  int pid = 0;
  auto kindFor = [](const std::string& label) -> lw::DestinationKind {
    if (label.rfind("HOMES", 0) == 0) return lw::DestinationKind::Home;
    if (label == "MARKET" || label == "BAKERY" || label == "CAFE") return lw::DestinationKind::Shop;
    if (label == "TOWN PARK") return lw::DestinationKind::Park;
    return lw::DestinationKind::Workplace;
  };
  for (const auto& b : world.buildings) {
    lw::WorldPlace p;
    p.id = pid++; p.label = b.label; p.tile = b.tile; p.entrance = b.entrance;
    p.kind = kindFor(b.label);
    places.push_back(p);
  }

  lw::NavigationGrid nav;
  nav.build(world, places);

  int walkable = 0;
  for (int x = 0; x < lw::NavigationGrid::Width; x++)
    for (int y = 0; y < lw::NavigationGrid::Height; y++)
      if (nav.isWalkable(x, y)) walkable++;
  std::printf("places=%d  walkable tiles=%d / %d\n", (int)places.size(), walkable,
              lw::NavigationGrid::Width * lw::NavigationGrid::Height);

  // Every place must be reachable from every other place, or the schedule
  // cannot be fulfilled once a resident leaves home.
  int reachablePairs = 0, totalPairs = 0;
  for (const auto& a : places) {
    for (const auto& b : places) {
      if (a.id == b.id) continue;
      totalPairs++;
      auto path = nav.findPath(a.entrance, b.entrance);
      if (!path.empty()) reachablePairs++;
      else std::printf("  UNREACHABLE: %s (%.0f,%.0f) -> %s (%.0f,%.0f)\n",
                       a.label.c_str(), a.entrance.x, a.entrance.y,
                       b.label.c_str(), b.entrance.x, b.entrance.y);
    }
  }
  std::printf("place-to-place reachable: %d / %d\n", reachablePairs, totalPairs);

  std::vector<lw::Resident> residents;
  lw::PopulationSimulation sim;
  sim.initialise(residents, places);

  // Walk a simulated day and confirm residents actually change tile and
  // end up somewhere other than where they started.
  const int steps = 240;                 // 240 sim steps of 5 world-minutes = 1200 minutes
  int moved = 0, stuck = 0;
  std::vector<Vector2> start;
  start.reserve(residents.size());
  for (const auto& r : residents) start.push_back(r.position);

  for (int s = 0; s < steps; s++) {
    float minutes = 7 * 60 + s * 5;
    sim.update(residents, places, nav, minutes, 5);
  }
  for (std::size_t i = 0; i < residents.size(); i++) {
    float dx = residents[i].position.x - start[i].x;
    float dy = residents[i].position.y - start[i].y;
    if (dx * dx + dy * dy > 0.25f) moved++;
    else stuck++;
  }
  std::printf("residents=%d  moved during simulated day: %d  stayed put: %d\n",
              (int)residents.size(), moved, stuck);

  std::printf("\nsample resident states after the day:\n");
  for (int i = 0; i < 6; i++) {
    const auto& r = residents[i];
    std::printf("  %-12s %-11s pos(%.0f,%.0f) path=%zu mood=%.0f energy=%.0f\n",
                r.name.c_str(), lw::PopulationSimulation::activityName(r.activity),
                r.position.x, r.position.y, r.path.size(), r.mood, r.energy);
  }
  return 0;
}