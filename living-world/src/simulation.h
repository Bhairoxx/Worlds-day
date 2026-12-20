#pragma once
#include "raylib.h"
#include "world.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace lw {

enum class Gender { Female, Male, NonBinary };
enum class Personality { Introverted, Social, Ambitious, Practical, Creative, Caregiver };
enum class Activity { Sleeping, Eating, Travelling, Working, Shopping, Relaxing, Socialising, AtHome };
enum class DestinationKind { Home, Workplace, Shop, Park, Cafe, School, Clinic };

struct Relationship { int otherId = -1; float friendship = 0.0f; float romance = 0.0f; float trust = 0.0f; };
struct Memory { std::string summary; float worldMinutes = 0.0f; float emotionalWeight = 0.0f; };
struct LifeEvent { std::string summary; float worldMinutes = 0.0f; };
struct Destination { int id = -1; DestinationKind kind = DestinationKind::Home; Vector2 entrance{}; };
struct ScheduleEntry { int startMinute = 0; int endMinute = 0; DestinationKind destination = DestinationKind::Home; Activity activity = Activity::AtHome; };

struct Resident {
  int id = -1;
  std::string name;
  int age = 30;
  Gender gender = Gender::NonBinary;
  Personality personality = Personality::Practical;
  std::string background;
  Destination home;
  Destination workplace;
  std::string occupation;
  float money = 100.0f;
  float hunger = 20.0f;
  float energy = 80.0f;
  float mood = 70.0f;
  Vector2 position{};
  Vector2 previousPosition{};
  Vector2 waypoint{};
  Activity activity = Activity::AtHome;
  Activity plannedActivity = Activity::AtHome;
  int scheduleIndex = -1;
  float nextDecisionMinute = 0.0f;
  bool selected = false;
  Color shirt{};
  std::vector<ScheduleEntry> schedule;
  std::vector<Relationship> relationships;
  std::vector<Memory> memories;
  std::vector<LifeEvent> lifeEvents;
  std::vector<Vector2> path;
  std::size_t pathStep = 0;
};

struct WorldPlace {
  int id = -1;
  std::string label;
  DestinationKind kind = DestinationKind::Home;
  Vector2 tile{};
  Vector2 entrance{};
  Vector2 size{3.0f, 3.0f};
  bool blocksMovement = true;
};

struct NavigationGrid {
  static constexpr int Width = 80;
  static constexpr int Height = 80;
  bool walkable[Width][Height]{};
  void build(const WorldDefinition& world, const std::vector<WorldPlace>& places);
  bool isWalkable(int x, int y) const;
  bool isWalkable(Vector2 tile) const;
  Vector2 nearestWalkable(Vector2 tile) const;
  std::vector<Vector2> findPath(Vector2 start, Vector2 goal) const;
};

class PopulationSimulation {
public:
  void initialise(std::vector<Resident>& residents, const std::vector<WorldPlace>& places, std::uint32_t seed = 7);
  void update(std::vector<Resident>& residents, const std::vector<WorldPlace>& places, NavigationGrid& navigation, float worldMinutes, float deltaMinutes);
  static const char* activityName(Activity activity);
  static const char* personalityName(Personality personality);
  static bool isAwake(Activity activity);

private:
  void choosePlan(Resident& resident, const std::vector<WorldPlace>& places, float worldMinutes);
  void moveResident(Resident& resident, NavigationGrid& navigation, float deltaMinutes);
  const WorldPlace* findPlace(const std::vector<WorldPlace>& places, const Destination& destination) const;
};

} // namespace lw