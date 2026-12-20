#include "world.h"
namespace lw {
bool WorldDefinition::inBounds(int x,int y) const{return x>=0&&y>=0&&x<Width&&y<Height;}
bool WorldDefinition::isWalkable(int x,int y) const{return inBounds(x,y)&&cells[x][y].walkable;}
void WorldDefinition::generate(unsigned seed) {
  (void)seed;
  landmarks.clear();
  buildings.clear();

  // --- base terrain -------------------------------------------------------
  for(int x=0;x<Width;x++) for(int y=0;y<Height;y++) cells[x][y]={Terrain::Grass,true,false,float((x+y)%7)*.04f};

  auto fill=[&](int x0,int y0,int x1,int y1,Terrain t,bool walk){
    for(int x=x0;x<x1;x++) for(int y=y0;y<y1;y++) if(inBounds(x,y)){cells[x][y].terrain=t;cells[x][y].walkable=walk;}
  };

  // West woodland belt, east farmland belt, southern farmland.
  fill(0,0,12,80,Terrain::Forest,true);
  fill(62,0,80,80,Terrain::Field,true);
  fill(0,62,80,80,Terrain::Field,true);

  // River (vertical, north-south) and the lake in the town's south-east.
  fill(36,0,42,80,Terrain::Water,false);
  fill(33,36,42,46,Terrain::Water,false);

  // Road lattice. Drawn after water so road crossings act as bridges/causeways,
  // which keeps every district reachable for pathfinding.
  for(int x=0;x<Width;x++) for(int y=0;y<Height;y++) if(x%10<2||y%10<2){
    cells[x][y].terrain=Terrain::Road; cells[x][y].vehicleRoad=true; cells[x][y].walkable=true;
  }

  // Town square paving inside the road ring.
  fill(22,22,30,24,Terrain::Pavement,true);
  fill(22,24,24,30,Terrain::Pavement,true);

  // Racing circuit in the north-east.
  fill(46,4,59,23,Terrain::Track,true);

  // --- landmarks ----------------------------------------------------------
  landmarks.push_back({0,"Town centre",LandmarkKind::Town,{19,19},{14,14},{215,190,145,255}});
  landmarks.push_back({1,"Riverside homes",LandmarkKind::Residential,{12,44},{20,14},{208,178,142,255}});
  landmarks.push_back({2,"North racetrack",LandmarkKind::Racing,{46,4},{13,19},{195,89,65,255}});
  landmarks.push_back({3,"River valley",LandmarkKind::River,{36,0},{6,80},{76,156,190,255}});
  landmarks.push_back({4,"Lake district",LandmarkKind::Lake,{33,36},{10,10},{76,156,190,255}});
  landmarks.push_back({5,"West woodland",LandmarkKind::Forest,{0,0},{12,80},{68,132,76,255}});
  landmarks.push_back({6,"East fields",LandmarkKind::Countryside,{62,0},{18,80},{153,184,102,255}});
  landmarks.push_back({7,"South fields",LandmarkKind::Countryside,{0,62},{80,18},{153,184,102,255}});

  // --- buildings ----------------------------------------------------------
  int id=0;
  auto add=[&](const char* label,const char* asset,int x,int y){
    WorldBuilding b; b.id=id++; b.label=label; b.asset=asset;
    b.tile={(float)x,(float)y}; b.entrance={(float)x+1.5f,(float)y+3.5f};
    buildings.push_back(b);
  };

  add("COTTAGES","cottage-house",22,22);
  add("MARKET","market-stall",26,22);
  add("BAKERY","bakery",22,26);
  add("CAFE","flower-shop",26,26);
  add("SCHOOL","timber-frame-house",14,24);
  add("CLINIC","cottage-house",14,28);
  add("OFFICES","stone-house",25,34);
  add("TOWN PARK","fountain",32,25);

  add("HOMES A","cottage-house",13,44);
  add("HOMES B","thatched-cottage",16,44);
  add("HOMES C","timber-frame-house",14,48);
  add("HOMES D","stone-house",13,53);
  add("HOMES E","garden-shed",16,53);
  add("HOMES F","cottage-house",22,44);
  add("HOMES G","thatched-cottage",25,44);
  add("HOMES H","timber-frame-house",22,48);
  add("HOMES I","stone-house",25,53);
  add("HOMES J","cottage-house",25,48);

  add("GRANDSTANDS","park-bench",46,6);
  add("RACE PADDOCK","stone-house",46,14);
  add("PIT GARAGES","garden-shed",46,20);
  add("WINDMILL","windmill",56,44);
  add("RIVER BRIDGE","stone-bridge",43,28);
}
}