#include "atlas.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <queue>

using namespace atlas;
namespace {
using Save=std::array<uint8_t,SaveSize>;
Save snapshot(const World& w){
  Save data;
  w.save(data.data());
  return data;
}

// Count the connected walking surface, excluding isolated awnings, lamp
// tops and lintels. The roof lift is the only gated vertical connection.
void connectivity(const World& w){
  struct Cell { int x,y,z; };
  bool seen[4][56][32]{};
  int count[4]{};
  std::queue<Cell> pending;
  auto visit=[&](int x,int y,int z){
    if(!w.stand(x+.5f,float(y),z+.5f))return;
    int floor=(y-1)/4;
    if(seen[floor][z][x])return;
    seen[floor][z][x]=true;
    ++count[floor];
    pending.push({x,y,z});
  };
  visit(int(w.x),int(w.feet),int(w.z));
  while(!pending.empty()){
    auto [x,y,z]=pending.front();
    pending.pop();
    for(int d:{-1,1}){
      visit(x+d,y,z);
      visit(x,y,z+d);
    }
    for(int i=0;i<w.triggerCount;++i){
      const auto& t=w.triggers[i];
      if(t.kind!=Lift||int(t.pos.x)!=x||int(t.pos.z)!=z)continue;
      if(t.id==3&&!w.cityPower)continue;
      if(t.pos.y==y)visit(x,y+4,z);
      if(t.pos.y+4==y)visit(x,y-4,z);
    }
  }
  assert(count[0]>=500&&count[1]>=950&&count[2]>=125);
  assert(w.cityPower?count[3]>=250:count[3]==0);
  std::printf("Connected cells (power %d): %d / %d / %d / %d\n",
              int(w.cityPower),count[0],count[1],count[2],count[3]);
}

// Each leg follows a single street or corridor. Turn until the strafe
// axis points at its far end. At 60 Hz, 29 ticks per cell keeps the
// commanded speed under the 2.1 cells/s limit and stops on release.
void walk(World& w,int x,int z){
  assert((x==int(w.x))!=(z==int(w.z)));
  const float dx=x+.5f-w.x,dz=z+.5f-w.z;
  const float heading=std::atan2(-dz,dx);
  for(int i=0;i<120;++i){
    float error=std::remainder(heading-w.yaw,6.283185307f);
    if(std::abs(error)<1e-5f)break;
    Input turn;
    turn.turn=std::clamp(error*60.f/1.65f,-1.f,1.f);
    w.step(turn);
  }
  int ticks=29*(std::abs(x-int(w.x))+std::abs(z-int(w.z)));
  Input move;
  move.strafe=std::hypot(dx,dz)*60.f/(2.1f*ticks);
  assert(move.strafe>0&&move.strafe<=1);
  for(int i=0;i<ticks;++i)w.step(move);
  assert(std::abs(x+.5f-w.x)<.01f&&std::abs(z+.5f-w.z)<.01f);
  assert(!w.contacts);
}

void use(World& w){
  Input input;
  input.action=true;
  w.step(input);
}

void lift(World& w,int destination,bool reverse=false){
  const float start=w.feet;
  assert(w.nearby()==Lift&&!w.lockedLift());
  use(w);
  assert(w.climbing);
  if(reverse){
    for(int i=0;i<50;++i)w.step({});
    assert(w.climbing&&w.feet!=start);
    use(w);
    assert(w.climbTo==start);
  }
  for(int i=0;i<160&&w.climbing;++i){
    w.step({});
    assert(w.stand(w.x,w.feet,w.z,false));
  }
  assert(!w.climbing&&w.feet==destination&&w.stand(w.x,w.feet,w.z));
}
}

int main(){
  World w;
  w.init(73);
  w.jump(2);
  // Leave the expedition away from its checkpoint. Returning should
  // restore both the live pose and the independently saved checkpoint.
  walk(w,17,12);
  const World before=w;
  const auto saved=snapshot(w);
  const bool entered=w.cityTrip();
  assert(entered&&w.city&&!w.cityPower&&!w.cityNotes);
  assert(w.extent(0)==32&&w.extent(1)==20&&w.extent(2)==56);
  assert(w.feet==5&&!w.stand(22.5f,1,29.5f));
  connectivity(w);

  // From the street, cross the viaduct to the locked roof hoist.
  walk(w,15,23);walk(w,6,23);walk(w,6,24);
  lift(w,5,true);lift(w,9);
  walk(w,6,23);walk(w,25,23);
  assert(w.cityNotes==4&&w.lockedLift());
  use(w);
  assert(!w.climbing&&w.feet==9&&!w.cityPower);
  walk(w,6,23);walk(w,6,24);lift(w,5);

  // Descend west and follow the service passages around the bulkhead.
  walk(w,6,23);walk(w,15,23);walk(w,15,13);walk(w,6,13);
  lift(w,1);
  walk(w,6,21);walk(w,16,21);walk(w,16,25);walk(w,20,25);
  walk(w,20,29);walk(w,5,29);walk(w,5,37);
  assert(w.cityNotes==5);
  walk(w,5,29);walk(w,16,29);
  assert(w.nearby()==Switch);
  use(w);
  assert(w.cityPower&&w.stand(22.5f,1,29.5f)&&w.nearby()!=Switch);
  connectivity(w);
  assert(snapshot(w)==saved&&w.revision==before.revision);

  // Take the newly opened shortcut east. Return via the upper span
  // and ride the same roof hoist that refused the first request.
  walk(w,25,29);walk(w,25,36);lift(w,5);
  walk(w,15,36);walk(w,15,23);walk(w,6,23);walk(w,6,24);lift(w,9);
  walk(w,6,23);walk(w,25,23);lift(w,13);
  walk(w,23,23);walk(w,23,35);walk(w,16,35);
  assert(w.cityNotes==7&&snapshot(w)==saved);

  walk(w,23,35);walk(w,23,23);walk(w,25,23);lift(w,9);
  walk(w,6,23);walk(w,6,24);lift(w,5);
  walk(w,6,23);walk(w,15,23);walk(w,15,2);
  assert(w.nearby()==Exit);
  use(w);
  assert(!w.city&&!w.contacts&&w.area==before.area);
  assert(w.x==before.x&&w.z==before.z&&w.feet==before.feet);
  assert(w.yaw==before.yaw&&w.pitch==before.pitch);
  assert(std::memcmp(w.seen,before.seen,sizeof w.seen)==0);
  assert(snapshot(w)==saved&&w.revision==before.revision);
  std::printf("Tideworks round trip: %u ticks, zero contacts\n",unsigned(w.tick-before.tick));
}
