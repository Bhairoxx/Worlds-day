#pragma once
#include "raylib.h"
#include <string>
#include <vector>
namespace lw {
enum class Terrain { Grass, Road, Pavement, Forest, Water, Hill, Field, Track };
enum class LandmarkKind { Town, Residential, Commercial, Industrial, Public, Forest, Lake, River, Racing, Countryside };
struct WorldCell { Terrain terrain=Terrain::Grass; bool walkable=true; bool vehicleRoad=false; float elevation=0.0f; };
struct Landmark { int id=-1; std::string name; LandmarkKind kind=LandmarkKind::Town; Vector2 tile{}; Vector2 size{1,1}; Color tint{}; };
struct WorldBuilding { int id=-1; std::string label, asset; Vector2 tile{}, entrance{}; Vector2 size{3,3}; bool blocksMovement=true; };
struct WorldDefinition { static constexpr int Width=80, Height=80; WorldCell cells[Width][Height]{}; std::vector<Landmark> landmarks; std::vector<WorldBuilding> buildings; void generate(unsigned seed=7); bool inBounds(int x,int y) const; bool isWalkable(int x,int y) const; };
}
