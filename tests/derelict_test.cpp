#include "atlas.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace atlas;
namespace {
App app;
World& w=app.world;
int row=0,frames=0;
unsigned peakFaces=0,peakLines=0;

auto saved(){
  std::array<uint8_t,SaveSize> data;
  w.save(data.data());
  return data;
}
void panel(void*,int y,int rows,const uint16_t* pixels){
  assert(pixels&&row==y&&rows>0&&rows<=8&&y+rows<=app.height());
  row+=rows;
}
void draw(){
  row=0;app.render(panel,nullptr);
  if(app.stats.overflow)std::fprintf(stderr,"%s overflow at %.2f %.2f %.2f yaw %.2f (%u faces, %u lines)\n",
    w.deck(),w.x,w.feet,w.z,w.yaw,unsigned(app.stats.faces),unsigned(app.stats.segments));
  assert(row==app.height()&&!app.stats.overflow&&!app.stats.dropped);
  peakFaces=std::max(peakFaces,unsigned(app.stats.faces));
  peakLines=std::max(peakLines,unsigned(app.stats.segments));
  ++frames;
}
void run(Input in,int ticks){
  for(int i=0;i<ticks;++i){
    w.step(in);
    if(w.contacts)std::fprintf(stderr,"contact at %.2f %.2f %.2f\n",w.x,w.feet,w.z);
    assert(!w.contacts&&w.stand(w.x,w.feet,w.z,!w.climbing));
  }
}
// Reach each waypoint using normal acceleration, steering and braking.
// Explicit routes exercise both bypasses even if a shorter path appears.
void walk(float x,float z){
  const float dx=x-w.x,dz=z-w.z;
  const float turn=std::remainder(std::atan2(dx,dz)-w.yaw,6.283185307f);
  int ticks=std::max(1,int(std::ceil(std::abs(turn)*60/1.65f)));
  run({0,turn*60/(1.65f*ticks)},ticks);
  const float distance=std::hypot(dx,dz);
  ticks=int(std::ceil(distance*60/2.1f));
  assert(ticks>0);
  run({distance*60/(2.1f*ticks)},ticks);
  run({},19);
  assert(w.speed==0&&std::abs(w.x-x)<.015f&&std::abs(w.z-z)<.015f);
  draw();
}
void use(Use expected){
  assert(w.nearby()==expected);
  Input tap;tap.action=true;run(tap,1);
}
void lift(int floor){
  use(Lift);
  assert(w.climbing&&w.climbTo==floor);
  run({},75);draw();run({},76);
  assert(!w.climbing&&w.feet==floor);
  draw();
}
void exterior(){
  walk(25.5f,47.5f);walk(29.5f,47.5f);walk(29.5f,52.5f);
  assert(w.hatch()==3);
  use(Hatch);
  assert(w.wing==6&&w.feet==9&&w.driveOnline&&w.nearby()==None);
  // Open space, solid mast and the unsupported centre of the upper loop.
  assert(!w.stand(13.5f,9,23.5f)&&!w.stand(13.5f,9,38.5f));
  assert(!w.stand(13.5f,13,33.5f)&&w.stand(13.5f,9,33.5f));
  draw();
  walk(26.5f,27.5f);walk(13.5f,27.5f);walk(13.5f,37.5f);
  lift(13);
  walk(6.5f,37.5f);walk(6.5f,30.5f);walk(20.5f,30.5f);walk(20.5f,37.5f);walk(13.5f,37.5f);
  lift(9);
  walk(13.5f,27.5f);walk(4.5f,27.5f);walk(4.5f,18.5f);walk(26.5f,18.5f);walk(26.5f,16.5f);
  assert(w.hatch()==3);
  use(Hatch);
  assert(w.wing==5&&w.feet==9&&w.shipActive());
  draw();
  walk(29.5f,47.5f);walk(25.5f,47.5f);
}
void tour(bool east){
  const World original=w;
  const auto before=saved();
  assert(w.lastWatch()&&w.wing==5&&w.city&&!w.shipActive()&&w.nearby()==None);
  // The cart blocks passage, the broken catwalk lacks support and the
  // central door and both bridge seals start closed.
  assert(!w.stand(12.5f,5,17.5f)&&!w.stand(15.5f,5,36.5f));
  assert(w.cell(15,5,24)==Copper&&!w.stand(15.5f,5,24.5f));
  for(float x:{6.5f,25.5f})assert(!w.stand(x,5,43.5f));
  draw();
  const float duct=east?26.5f:5.5f,shaft=east?23.5f:8.5f;
  const float bypass=east?18.5f:13.5f,bridge=east?25.5f:6.5f;
  walk(15.5f,12.5f);walk(15.5f,20.5f);
  walk(duct,20.5f);walk(duct,30.5f);walk(shaft,30.5f);
  lift(1);
  walk(bypass,30.5f);walk(bypass,35.5f);walk(15.5f,35.5f);walk(15.5f,37.5f);
  const auto locked=w.geometry;
  use(Switch);
  assert(w.shipActive()&&w.geometry!=locked&&w.nearby()!=Switch&&w.cell(15,1,38)==Power);
  assert(w.systems==original.systems&&saved()==before);
  for(float x:{6.5f,25.5f})assert(w.stand(x,5,43.5f));
  draw();
  walk(15.5f,35.5f);walk(bypass,35.5f);walk(bypass,30.5f);walk(shaft,30.5f);
  lift(5);
  // Cross the now-open central pressure door in both directions.
  walk(15.5f,30.5f);walk(15.5f,21.5f);walk(15.5f,35.5f);
  walk(15.5f,30.5f);walk(bridge,30.5f);walk(bridge,45.5f);lift(9);
  if(!east)walk(25.5f,45.5f);
  exterior();
  walk(25.5f,49.5f);walk(15.5f,49.5f);walk(15.5f,52.5f);
  assert(saved()==before&&w.systems==original.systems);
  use(Exit);
  assert(!w.city&&!w.wing&&w.x==original.x&&w.feet==original.feet&&w.z==original.z);
  assert(w.yaw==original.yaw&&w.pitch==original.pitch&&w.revision==original.revision);
  assert(!std::memcmp(w.seen,original.seen,sizeof w.seen));
  assert(w.systems==original.systems&&w.cityPower==original.cityPower&&saved()==before);
}
}

int main(){
  app.init(Hybrid,19);app.pack=1;app.quality=Native;
  w.jump(3);w.systems=5;
  // Deliberately leave the camera away from the serialized checkpoint.
  run({.5f,.25f},15);run({},19);
  assert(w.z!=w.safe.z);
  tour(false);
  app.rotate();
  tour(true);
  std::printf("Last Watch: both ducts, %d frames, peak %u faces and %u lines\n",frames,peakFaces,peakLines);
}
