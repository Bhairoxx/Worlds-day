#include "simulation.h"
#include <algorithm>
#include <cmath>
#include <queue>
#include <random>
namespace lw {
namespace { Destination destinationFor(const std::vector<WorldPlace>& ps, DestinationKind kind, int offset) { std::vector<const WorldPlace*> matches; for (const auto& p : ps) if (p.kind == kind) matches.push_back(&p); if (matches.empty()) return {}; const auto* p = matches[offset % matches.size()]; return {p->id, kind, p->entrance}; } }
// Walkability is seeded from the terrain cells (water and other non-walkable terrain from
// world.cpp), building footprints are punched out, then a small ring around every entrance is
// punched back in so a resident can always stand at the door of the place it is walking to.
void NavigationGrid::build(const WorldDefinition& world, const std::vector<WorldPlace>& places) {
  for (int x=0;x<Width;x++) for(int y=0;y<Height;y++) walkable[x][y]=world.isWalkable(x,y);
  for (const auto& p : places) if (p.blocksMovement)
    for(int x=(int)p.tile.x;x<(int)(p.tile.x+p.size.x);x++)
      for(int y=(int)p.tile.y;y<(int)(p.tile.y+p.size.y);y++)
        if(x>=0&&x<Width&&y>=0&&y<Height) walkable[x][y]=false;
  for(const auto& p:places){
    if(!p.blocksMovement) continue;
    int ex=(int)p.entrance.x, ey=(int)p.entrance.y;
    for(int x=ex-1;x<=ex+1;x++) for(int y=ey-1;y<=ey+1;y++)
      if(x>=0&&x<Width&&y>=0&&y<Height) walkable[x][y]=true;
  }
}
bool NavigationGrid::isWalkable(int x,int y) const { return x>=0&&y>=0&&x<Width&&y<Height&&walkable[x][y]; }
bool NavigationGrid::isWalkable(Vector2 tile) const { return isWalkable((int)std::round(tile.x), (int)std::round(tile.y)); }
Vector2 NavigationGrid::nearestWalkable(Vector2 t) const { int sx=std::clamp((int)std::round(t.x),0,Width-1),sy=std::clamp((int)std::round(t.y),0,Height-1);if(isWalkable(sx,sy))return{(float)sx,(float)sy};for(int r=1;r<Width;r++)for(int x=sx-r;x<=sx+r;x++)for(int y=sy-r;y<=sy+r;y++)if(isWalkable(x,y))return{(float)x,(float)y};return{(float)sx,(float)sy}; }
std::vector<Vector2> NavigationGrid::findPath(Vector2 start,Vector2 goal) const {
  struct Node{int x,y;};
  Node a{(int)std::round(start.x),(int)std::round(start.y)},b{(int)std::round(goal.x),(int)std::round(goal.y)};
  if(!isWalkable(a.x,a.y)){Vector2 p=nearestWalkable(start);a={(int)p.x,(int)p.y};}
  if(!isWalkable(b.x,b.y)){Vector2 p=nearestWalkable(goal);b={(int)p.x,(int)p.y};}
  if(a.x==b.x&&a.y==b.y) return {{(float)b.x,(float)b.y}};
  int parent[Width][Height];
  for(int x=0;x<Width;x++)for(int y=0;y<Height;y++)parent[x][y]=-1;
  std::queue<Node> q; q.push(a); parent[a.x][a.y]=a.y*Width+a.x;
  const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
  while(!q.empty()){Node n=q.front();q.pop();if(n.x==b.x&&n.y==b.y)break;
    for(int i=0;i<4;i++){int x=n.x+dx[i],y=n.y+dy[i];
      if(isWalkable(x,y)&&parent[x][y]<0&&!(x==a.x&&y==a.y)){parent[x][y]=n.y*Width+n.x;q.push({x,y});}}}
  std::vector<Vector2> path;
  if(parent[b.x][b.y]<0) return path;
  for(Node n=b;;){path.push_back({(float)n.x,(float)n.y});int p=parent[n.x][n.y];if(p==n.y*Width+n.x)break;n={p%Width,p/Width};}
  std::reverse(path.begin(),path.end());
  return path;
}
void PopulationSimulation::initialise(std::vector<Resident>& residents,const std::vector<WorldPlace>& places,std::uint32_t seed) {
  std::mt19937 rng(seed);std::uniform_real_distribution<float>u(0,1);
  const char* names[]={"Maya","Arjun","Lena","Omar","Sofia","Kenji","Priya","Tomas","Nia","Luca","Amara","Ravi","Elena","Jonas","Zara","Mateo","Hana","Idris","Clara","Dev","Rosa","Ines","Felix","Anya","Sam","Yusuf","Mira","Theo","Ayesha","Noor"};
  const char* jobs[]={"Baker","Shopkeeper","Office worker","Nurse","Neighbour"};
  const char* bg[]={"grew up near the river","moved here for work","is raising a young family","studied at the local school","returned after years away"};
  residents.clear();residents.reserve(110);
  for(int i=0;i<110;i++){
    Resident r; r.id=i;
    r.name=std::string(names[i%30])+" "+std::to_string(i/30+1);
    r.age=18+(i*17)%57; r.gender=(Gender)(i%3); r.personality=(Personality)(i%6);
    r.background=bg[i%5]; r.occupation=jobs[i%5];
    r.money=80+u(rng)*720; r.hunger=10+u(rng)*30; r.energy=65+u(rng)*35; r.mood=55+u(rng)*35;
    r.home=destinationFor(places,DestinationKind::Home,i);
    r.workplace=destinationFor(places,DestinationKind::Workplace,i);
    Vector2 spawn=r.home.id>=0?r.home.entrance:Vector2{40.0f,40.0f};
    r.position=spawn; r.previousPosition=r.position; r.waypoint=spawn;
    r.shirt={(unsigned char)(110+u(rng)*120),(unsigned char)(80+u(rng)*130),(unsigned char)(90+u(rng)*120),255};
    r.schedule={{0,420,DestinationKind::Home,Activity::Sleeping},
                {420,510,DestinationKind::Shop,Activity::Eating},
                {510,1020,DestinationKind::Workplace,Activity::Working},
                {1020,1140,DestinationKind::Park,Activity::Relaxing},
                {1140,1260,DestinationKind::Home,Activity::AtHome},
                {1260,1439,DestinationKind::Home,Activity::Sleeping}};
    r.activity=Activity::AtHome; r.plannedActivity=Activity::AtHome;
    r.lifeEvents.push_back({"Moved into the neighbourhood",0});
    r.memories.push_back({r.background,0,.2f});
    residents.push_back(std::move(r));
  }
}
void PopulationSimulation::choosePlan(Resident& r,const std::vector<WorldPlace>& places,float worldMinutes) {
  int minute=((int)worldMinutes)%1440;
  ScheduleEntry chosen=r.schedule.back();
  for(const auto& e:r.schedule) if(minute>=e.startMinute&&minute<e.endMinute){chosen=e;break;}
  const bool sameBlock=(r.scheduleIndex==chosen.startMinute);
  r.scheduleIndex=chosen.startMinute;
  r.plannedActivity=chosen.activity;
  if(sameBlock && !r.path.empty()) return;   // already en route to the same place
  r.activity=Activity::Travelling;
  Destination d=chosen.destination==DestinationKind::Workplace?r.workplace
             :(chosen.destination==DestinationKind::Home?r.home
             :destinationFor(places,chosen.destination,r.id));
  if(d.id<0) return;
  r.waypoint=d.entrance;
  r.nextDecisionMinute=worldMinutes+15;
  r.path.clear(); r.pathStep=0;
}
void PopulationSimulation::moveResident(Resident& r,NavigationGrid& navigation,float deltaMinutes) {
  const float speed=(.09f+std::max(0.f,r.energy)/1400.f)*deltaMinutes;
  if(r.path.empty()||r.pathStep>=r.path.size()){
    if(r.activity==Activity::Travelling) r.activity=r.plannedActivity;
    return;
  }
  Vector2 node=r.path[r.pathStep];
  Vector2 delta={node.x-r.position.x,node.y-r.position.y};
  float length=std::sqrt(delta.x*delta.x+delta.y*delta.y);
  if(length<.1f){
    r.pathStep++;
    if(r.pathStep>=r.path.size()){ r.path.clear(); if(r.activity==Activity::Travelling) r.activity=r.plannedActivity; }
    return;
  }
  r.previousPosition=r.position;
  r.position.x+=delta.x/length*std::min(length,speed);
  r.position.y+=delta.y/length*std::min(length,speed);
}
void PopulationSimulation::update(std::vector<Resident>& residents,const std::vector<WorldPlace>& places,NavigationGrid& navigation,float worldMinutes,float deltaMinutes) {
  for(auto& r:residents){
    r.hunger=std::min(100.f,r.hunger+deltaMinutes*.003f);
    const bool asleep=(r.plannedActivity==Activity::Sleeping && r.scheduleIndex>=0);
    r.energy=std::clamp(r.energy+(asleep?-.02f:.0015f)*deltaMinutes,0.f,100.f);
    r.mood=std::clamp(r.mood+(r.hunger>75?-deltaMinutes*.002f:deltaMinutes*.0005f),0.f,100.f);
    if(worldMinutes>=r.nextDecisionMinute || r.path.empty()) choosePlan(r,places,worldMinutes);
    if(r.path.empty()){                                  // compute (or re-compute) the BFS route
      r.path=navigation.findPath(r.position,r.waypoint);
      r.pathStep=r.path.empty()?0:1;
    }
    moveResident(r,navigation,deltaMinutes);
  }
}
const char* PopulationSimulation::activityName(Activity a){static const char* n[]={"sleeping","eating","travelling","working","shopping","relaxing","socialising","at home"};return n[(int)a];}
const char* PopulationSimulation::personalityName(Personality p){static const char* n[]={"introverted","social","ambitious","practical","creative","caregiver"};return n[(int)p];}
bool PopulationSimulation::isAwake(Activity a){return a!=Activity::Sleeping;}
const WorldPlace* PopulationSimulation::findPlace(const std::vector<WorldPlace>& places,const Destination& destination) const {for(const auto& p:places)if(p.id==destination.id)return &p;return nullptr;}
}