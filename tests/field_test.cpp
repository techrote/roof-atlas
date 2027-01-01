#include "atlas.h"
#include "field.h"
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
int rows=0,frames=0;
unsigned faces=0,segments=0;

auto save(){
  std::array<uint8_t,SaveSize> bytes{};
  w.save(bytes.data());return bytes;
}
void scan(void*,int y,int h,const uint16_t* pixels){
  assert(pixels&&y==rows&&h>0&&h<=8);
  rows+=h;
}
void draw(){
  rows=0;app.render(scan,nullptr);
  if(app.stats.overflow)std::fprintf(stderr,"Overflow at %s %.2f %.2f %.2f %.2f\n",
    w.deck(),w.x,w.feet,w.z,w.yaw);
  assert(rows==app.height()&&!app.stats.overflow&&!app.stats.dropped);
  if(!app.journal){
    assert(app.stats.faces&&app.stats.divisor==app.divisor());
    faces=std::max(faces,unsigned(app.stats.faces));
    segments=std::max(segments,unsigned(app.stats.segments));
  }
  ++frames;
}
void press(int x,int y,bool hold=false){
  app.pointer(true,x,y);
  if(hold)app.advance(600000);
  app.pointer(false,x,y);
}
// Enter through the same two-column controls as the device. A normal
// Level tap must still centre the camera instead of opening the picker.
void pick(int index){
  const int W=app.width(),H=app.height();
  const int level=30+5*((H-34)/6)/2;
  press(W/2,H/2);assert(app.menu);
  press(3*W/4,level,true);
  assert(!app.menu&&app.journal&&app.page==-2);
  draw();
  press(W/2,36+(2*index+1)*((H-36)/(FieldCount+1))/2);
  assert(!app.menu&&!app.journal&&!app.paused);
}
void run(Input input,int ticks){
  for(int i=0;i<ticks;i++){
    w.step(input);
    if(w.contacts)std::fprintf(stderr,"Contact at %s %.2f %.2f %.2f\n",w.deck(),w.x,w.feet,w.z);
    assert(!w.contacts&&w.stand(w.x,w.feet,w.z,!w.climbing));
  }
}
// Cell-centre waypoints. Only forward, turn and brake inputs move the
// player, so a missing tile, bad landing or narrow corner breaks the test.
void walk(int x,int z){
  float dx=x+.5f-w.x,dz=z+.5f-w.z;
  float delta=std::remainder(std::atan2(dx,dz)-w.yaw,6.283185307f);
  int turns=std::max(1,int(std::ceil(std::abs(delta)*60/1.65f)));
  run({0,delta*60/(1.65f*turns)},turns);
  float ticks=std::hypot(dx,dz)*60/2.1f;
  int n=int(std::ceil(ticks));assert(n>0);
  run({ticks/n},n);run({},19);
  assert(w.speed==0&&std::abs(w.x-x-.5f)<.02f&&std::abs(w.z-z-.5f)<.02f);
  draw();
}
void use(Use kind){
  assert(w.nearby()==kind);
  press(app.width()/2,app.height()/2);
  assert(!app.menu);
}
void lift(int level){
  use(Lift);
  assert(w.climbing&&w.climbTo==level&&!w.visitField(FieldBase+(w.wing==FieldBase)));
  run({},75);draw();run({},76);
  assert(!w.climbing&&w.feet==level);
  draw();
}
void power(){
  auto before=save();auto geometry=w.geometry;
  assert(!w.shipActive());
  use(Switch);
  assert(w.shipActive()&&w.geometry!=geometry&&w.nearby()!=Switch);
  assert(!std::strcmp(app.hint(0),field(w.wing).after)&&save()==before);
  draw();
}
void monsoon(){
  walk(15,17);walk(12,17);walk(12,19);lift(1);
  walk(12,25);walk(10,25);walk(10,36);walk(18,36);
  walk(10,36);walk(10,25);walk(12,25);walk(12,19);lift(5);
  walk(12,18);walk(8,18);lift(9);
  walk(8,31);assert(!w.stand(15.5f,9,26.5f));
  power();assert(w.stand(15.5f,9,26.5f));
  walk(8,26);walk(23,26);walk(23,29);lift(13);
  walk(23,37);walk(10,37);walk(10,28);
  walk(10,37);walk(23,37);walk(23,29);lift(9);
  walk(23,26);walk(8,26);walk(8,18);lift(5);
  walk(15,18);walk(15,2);use(Exit);
}
void mangrove(){
  walk(15,18);walk(6,18);lift(5);walk(6,34);
  assert(!w.stand(11.5f,5,32.5f));
  power();assert(w.stand(11.5f,5,32.5f));
  walk(6,32);walk(25,32);walk(25,29);lift(1);
  walk(25,42);walk(13,42);walk(13,45);lift(5);
  walk(15,45);walk(15,46);use(Exit);
}
void heliograph(){
  walk(15,17);walk(7,17);lift(9);
  walk(7,33);assert(!w.stand(15.5f,9,25.5f));
  power();assert(w.stand(15.5f,9,25.5f));
  walk(15,33);walk(15,25);walk(15,17);walk(24,17);lift(5);
  walk(15,17);walk(15,2);use(Exit);
}
void visit(int index,void (*route)()){
  const World home=w;
  const auto bytes=save();
  pick(index);
  const auto& f=fields[index];
  assert(w.wing==index+FieldBase&&w.city&&!w.shipActive()&&w.nearby()==None);
  assert(!std::strcmp(w.deck(),f.name)&&!std::strcmp(app.hint(0),f.before));
  assert(w.x==f.start.x&&w.feet==f.start.y&&w.z==f.start.z);
  draw();
  route();
  assert(!w.wing&&!w.city&&w.x==home.x&&w.feet==home.feet&&w.z==home.z);
  assert(w.yaw==home.yaw&&w.pitch==home.pitch&&w.revision==home.revision);
  assert(!std::memcmp(w.seen,home.seen,sizeof w.seen));
  assert(w.systems==home.systems&&w.cityPower==home.cityPower&&save()==bytes);
  // Re-entry must restore a closed crossing, even after an active exit.
  assert(w.visitField(index+FieldBase)&&!w.shipActive()&&w.nearby()==None);
  assert(w.cityTrip()&&save()==bytes);
}
}

int main(){
  app.init(Hybrid,7);app.pack=1;app.quality=Native;
  w.jump(3);w.systems=5;
  run({.5f,.2f,0,.25f},15);run({},19);
  assert(w.z!=w.safe.z&&w.pitch!=0);
  press(app.width()/2,app.height()/2);assert(app.menu);
  press(3*app.width()/4,30+5*((app.height()-34)/6)/2);
  assert(w.pitch==0&&!app.menu&&!app.journal);
  assert(!w.visitField(FieldBase-1)&&!w.visitField(FieldBase+FieldCount));
  pick(FieldCount);assert(!w.city&&!w.wing);
  for(int pass=0;pass<2;++pass){
    visit(0,monsoon);
    visit(1,mangrove);
    visit(2,heliograph);
    app.rotate();app.quality=Half;app.sampling=2;
  }
  std::printf("Field visits passed with %d frames, peak %u faces, %u lines\n",frames,faces,segments);
}
