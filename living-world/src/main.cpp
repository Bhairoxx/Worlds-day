#include "raylib.h"
#include "raymath.h"
#include "simulation.h"
#include "world.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

struct AssetCache { std::unordered_map<std::string,Texture2D> textures; std::string root; explicit AssetCache(std::string r):root(std::move(r)){} Texture2D* load(const std::string& rel){auto it=textures.find(rel);if(it!=textures.end())return &it->second;std::string path=root+"/"+rel;if(!FileExists(path.c_str()))return nullptr;Texture2D t=LoadTexture(path.c_str());if(t.id==0)return nullptr;auto p=textures.emplace(rel,t);return &p.first->second;}void unload(){for(auto&p:textures)UnloadTexture(p.second);textures.clear();}};
struct ViewBuilding { Vector2 tile; std::string label,asset; Color wall,roof; float height; int direction; };
static constexpr float TW=44,TH=22;
static Vector2 iso(Vector2 p,Vector2 c,float z){return{c.x+(p.x-p.y)*TW*z,c.y+(p.x+p.y)*TH*z};}
static Color shade(Color c,float f){return{(unsigned char)(c.r*f),(unsigned char)(c.g*f),(unsigned char)(c.b*f),255};}
static const char* facade(int d){static const char*n[]={"NE","NW","SE","SW"};return n[d&3];}
static void tile(Vector2 c,float z,lw::Terrain t){Color col=Color{103,157,91,255};if(t==lw::Terrain::Road)col={77,80,84,255};if(t==lw::Terrain::Pavement)col={147,149,143,255};if(t==lw::Terrain::Forest)col={57,122,69,255};if(t==lw::Terrain::Water)col={62,139,178,255};if(t==lw::Terrain::Field)col={157,183,100,255};if(t==lw::Terrain::Track)col={117,75,71,255};Vector2 q[4]={{c.x,c.y-TH*z},{c.x+TW*z,c.y},{c.x,c.y+TH*z},{c.x-TW*z,c.y}};DrawPoly(c,4,q[0].y-q[1].y,0,col);DrawLineStrip(q,4,shade(col,.7f));}
static void fallbackBuilding(const ViewBuilding&b,Vector2 c,float z){Vector2 base=iso(b.tile,c,z),front=iso({b.tile.x,b.tile.y+3},c,z),side=iso({b.tile.x+3,b.tile.y},c,z);float h=b.height*z;Vector2 A={base.x,base.y-h},F={front.x,front.y-h},S={side.x,side.y-h};DrawTriangle(base,front,F,shade(b.wall,.72f));DrawTriangle(base,F,A,shade(b.wall,.82f));DrawTriangle(base,side,S,shade(b.wall,.6f));DrawTriangle(base,S,A,shade(b.wall,.68f));DrawTriangle(A,S,F,b.roof);DrawTriangle(A,F,base,b.roof);}
static void drawBuilding(const ViewBuilding&b,Vector2 c,float z,AssetCache&a){Vector2 base=iso(b.tile,c,z);Texture2D*t=a.load("buildings/"+b.asset+"_"+facade(b.direction)+".png");if(t){float s=TW*3.8f*z/t->width;DrawTextureEx(*t,{base.x-t->width*s*.5f,base.y-t->height*s},0,s,WHITE);}else fallbackBuilding(b,c,z);DrawText(b.label.c_str(),(int)base.x-34,(int)(base.y-b.height*z-16),10,Color{250,242,215,230});}
static int direction(const lw::Resident&r){float x=r.position.x-r.previousPosition.x,y=r.position.y-r.previousPosition.y;if(std::fabs(x)+std::fabs(y)<.0001f)return 0;if(std::fabs(x)>std::fabs(y))return x>0?2:6;if(x>0&&y>0)return 1;if(x<0&&y>0)return 3;if(x<0&&y<0)return 5;return 7;}
static void drawResident(const lw::Resident&r,Vector2 c,float z,AssetCache&a){Vector2 q=iso(r.position,c,z);static const char*d[]={"S","SE","E","NE","N","NW","W","SW"};std::string path="characters/idle_"+std::string(d[direction(r)])+"_v"+TextFormat("%02d",r.id%12)+"_00.png";Texture2D*t=a.load(path);if(t){float s=18*z/t->width;DrawTextureEx(*t,{q.x-t->width*s*.5f,q.y-t->height*s},0,s,WHITE);}else{DrawCircle((int)q.x,(int)q.y-14*z,5*z,r.shirt);}if(r.selected)DrawCircleLines((int)q.x,(int)q.y-8,(int)(12*z),Color{244,201,84,255});}
static Color sky(float minutes){float h=std::fmod(minutes/60.f,24.f);if(h<5||h>21)return{18,29,53,255};if(h<7){float t=(h-5)/2;return{(unsigned char)(35+90*t),(unsigned char)(49+75*t),(unsigned char)(76+55*t),255};}if(h>18){float t=(h-18)/3;return{(unsigned char)(125-95*t),(unsigned char)(124-85*t),(unsigned char)(120-55*t),255};}return{93,164,202,255};}

// A building is a Home if it is in the residential band, a Shop if it sells things,
// otherwise a workplace/public destination.
static lw::DestinationKind kindFor(const std::string& label){
  if(label.rfind("HOMES",0)==0) return lw::DestinationKind::Home;
  if(label=="MARKET"||label=="BAKERY"||label=="CAFE") return lw::DestinationKind::Shop;
  if(label=="TOWN PARK") return lw::DestinationKind::Park;
  return lw::DestinationKind::Workplace;
}
int main(){InitWindow(1280,760,"Living World - connected world");SetTargetFPS(60);AssetCache assets(LW_ASSET_ROOT);lw::WorldDefinition world;world.generate();
// Places are derived from the world's own building list, so residents walk to real doors.
std::vector<lw::WorldPlace>places;int pid=0;for(const auto&b:world.buildings){lw::WorldPlace p;p.id=pid++;p.label=b.label;p.tile=b.tile;p.entrance=b.entrance;p.kind=kindFor(b.label);places.push_back(p);}
std::vector<lw::Resident>residents;lw::PopulationSimulation simulation;simulation.initialise(residents,places);
lw::NavigationGrid navigation;navigation.build(world,places);
std::vector<ViewBuilding>buildings;for(const auto&b:world.buildings)buildings.push_back({b.tile,b.label,b.asset,{220,190,160,255},{90,111,145,255},72.f,b.id%4});
int selected=0;residents[0].selected=true;
float minutes=7*60,zoom=1.f;Vector2 camera={640,270};bool paused=false;
// Player avatar: moves in world space, collides with terrain and building footprints.
Vector2 player={40.0f,54.0f};Vector2 playerPrev=player;bool followPlayer=false;
while(!WindowShouldClose()){
  float dt=GetFrameTime();if(IsKeyPressed(KEY_SPACE))paused=!paused;
  if(IsKeyPressed(KEY_EQUAL)||IsKeyPressed(KEY_KP_ADD))zoom=std::min(1.5f,zoom+.1f);
  if(IsKeyPressed(KEY_MINUS)||IsKeyPressed(KEY_KP_SUBTRACT))zoom=std::max(.55f,zoom-.1f);
  Vector2 move{0,0};
  if(IsKeyDown(KEY_A))move.x-=1;if(IsKeyDown(KEY_D))move.x+=1;if(IsKeyDown(KEY_W))move.y-=1;if(IsKeyDown(KEY_S))move.y+=1;
  if(IsKeyPressed(KEY_F))followPlayer=!followPlayer;
  if(move.x||move.y){float l=std::sqrt(move.x*move.x+move.y*move.y);playerPrev=player;player.x+=move.x/l*7.5f*dt;player.y+=move.y/l*7.5f*dt;
    if(!world.isWalkable((int)player.x,(int)player.y)||!navigation.isWalkable(player)){player=playerPrev;}}
  if(followPlayer){camera.x=640-(player.x-player.y)*TW*zoom;camera.y=270-(player.x+player.y)*TH*zoom;}
  else{ if(IsKeyDown(KEY_LEFT))camera.x+=260*dt;if(IsKeyDown(KEY_RIGHT))camera.x-=260*dt;if(IsKeyDown(KEY_UP))camera.y+=140*dt;if(IsKeyDown(KEY_DOWN))camera.y-=140*dt; }
  if(!paused){minutes+=dt*5;simulation.update(residents,places,navigation,minutes,dt*5);}
  if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){Vector2 m=GetMousePosition();float best=20;
    for(int i=0;i<(int)residents.size();i++){Vector2 q=iso(residents[i].position,camera,zoom);float d=Vector2Distance(m,q);if(d<best){residents[selected].selected=false;selected=i;residents[selected].selected=true;best=d;}}}
  BeginDrawing();ClearBackground(sky(minutes));DrawRectangleGradientV(0,0,1280,760,sky(minutes),Color{35,53,57,255});
  for(int y=0;y<lw::WorldDefinition::Height;y++)for(int x=0;x<lw::WorldDefinition::Width;x++){Vector2 q=iso({(float)x,(float)y},camera,zoom);if(q.x<-TW*zoom||q.x>1280+TW*zoom||q.y<-TH*zoom||q.y>760+TH*zoom)continue;tile(q,zoom,world.cells[x][y].terrain);}
  for(const auto&b:buildings){Vector2 q=iso(b.tile,camera,zoom);if(q.x>-400&&q.x<1680&&q.y>-800&&q.y<1200)drawBuilding(b,camera,zoom,assets);}
  for(const auto&r:residents){Vector2 q=iso(r.position,camera,zoom);if(q.x>-40&&q.x<1320&&q.y>-80&&q.y<780)drawResident(r,camera,zoom,assets);}
  // Player avatar so the world is navigable on foot.
  Vector2 pq=iso(player,camera,zoom);DrawCircle((int)pq.x,(int)pq.y-8,6,Color{240,240,240,255});DrawCircleLines((int)pq.x,(int)pq.y-8,6,Color{30,30,30,255});
  float hour=std::fmod(minutes/60.f,24.f);Vector2 sun={640+std::cos((hour-12)*3.14159f/12)*520,120+std::sin((hour-12)*3.14159f/12)*100};if(hour>5&&hour<21)DrawCircle((int)sun.x,(int)sun.y,28,Color{255,220,125,220});
  DrawRectangle(0,0,1280,74,Color{15,23,30,220});DrawText("LIVING WORLD",24,15,24,Color{244,201,84,255});DrawText("Connected world foundation",25,43,14,Color{175,198,201,255});
  int day=(int)(minutes/1440)+1;DrawText(TextFormat("DAY %02d  %02d:%02d",day,(int)hour,(int)minutes%60),360,22,20,Color{240,240,225,255});
  DrawText(TextFormat("RESIDENTS  %d   WORLD 80x80   ZOOM %.1f",(int)residents.size(),zoom),360,47,13,Color{175,198,201,255});
  auto&r=residents[selected];DrawRectangle(965,90,290,215,Color{14,22,28,230});DrawText("SELECTED RESIDENT",985,106,14,Color{244,201,84,255});
  DrawText(r.name.c_str(),985,130,21,WHITE);
  DrawText(TextFormat("ID %d  Age %d  %s",r.id,r.age,lw::PopulationSimulation::personalityName(r.personality)),985,156,12,Color{200,215,215,255});
  DrawText(TextFormat("Activity: %s",lw::PopulationSimulation::activityName(r.activity)),985,180,13,Color{200,215,215,255});
  DrawText(TextFormat("Mood %d%%  Hunger %d%%  Energy %d%%",(int)r.mood,(int)r.hunger,(int)r.energy),985,204,13,Color{200,215,215,255});
  DrawText(TextFormat("Heading to: %.0f, %.0f",r.waypoint.x,r.waypoint.y),985,228,12,Color{200,215,215,255});
  DrawText("Click resident · WASD+arrows camera",985,262,11,Color{145,170,173,255});
  DrawText("F follow player",985,278,11,Color{145,170,173,255});
  DrawRectangle(20,690,1240,48,Color{14,22,28,220});DrawText((paused?"PAUSED":"SIMULATING"),38,706,15,Color{220,230,220,255});
  EndDrawing();}
assets.unload();CloseWindow();return 0;}