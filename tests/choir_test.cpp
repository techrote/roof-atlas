#include "atlas.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <queue>
#include <vector>

using namespace atlas;
namespace {
using Save=std::array<uint8_t,SaveSize>;
Save save(const World& w){
  Save s;
  w.save(s.data());
  return s;
}

// Find a path on this deck's collision cells. Plan again after every
// hatch or switch. The walker below executes it using only World::step.
struct Cell {
  int x,y,z;
  int index()const{
    assert(unsigned(x)<32 && unsigned(z)<56 && y>=1 && y<=13 && y%4==1);
    return ((y-1)/4*56+z)*32+x;
  }
  static Cell from(int i){return {i%32,1+4*(i/(32*56)),i/32%56};}
};
std::vector<Cell> path(const World& w,Cell to){
  const Cell start{int(w.x),int(w.feet),int(w.z)};
  std::array<int,4*56*32> parent;
  parent.fill(-1);
  std::queue<Cell> visit;
  parent[start.index()]=start.index();
  visit.push(start);
  while(!visit.empty()&&parent[to.index()]<0){
    Cell p=visit.front();
    visit.pop();
    auto enqueue=[&](Cell q){
      if(!w.stand(q.x+.5f,float(q.y),q.z+.5f)||parent[q.index()]>=0)return;
      parent[q.index()]=p.index();
      visit.push(q);
    };
    for(int d:{1,-1}){
      enqueue({p.x,p.y,p.z+d});
      enqueue({p.x+d,p.y,p.z});
    }
    for(int i=0;i<w.triggerCount;++i){
      const auto& t=w.triggers[i];
      if(t.kind!=Lift||int(t.pos.x)!=p.x||int(t.pos.z)!=p.z)continue;
      if(!w.wing&&t.id==3&&!w.cityPower)continue;
      if(p.y==t.pos.y)enqueue({p.x,p.y+4,p.z});
      if(p.y==t.pos.y+4)enqueue({p.x,p.y-4,p.z});
    }
  }
  if(parent[to.index()]<0)
    std::fprintf(stderr,"%s: no path from (%d,%d,%d) to (%d,%d,%d)\n",
      w.deck(),start.x,start.y,start.z,to.x,to.y,to.z);
  assert(parent[to.index()]>=0);
  std::vector<Cell> result;
  for(int i=to.index();i!=start.index();i=parent[i])result.push_back(Cell::from(i));
  std::reverse(result.begin(),result.end());
  return result;
}

struct Tour {
  World w;
  std::FILE* csv=nullptr;
  int lifts=0,hatches=0;
  // Export runs of identical 60 Hz inputs and the pose *after* each run.
  // Nine significant digits round-trip every binary32 control value.
  void run(Input in,int ticks,const char* event){
    assert(ticks>0 && (!in.action||ticks==1));
    for(int i=0;i<ticks;i++){
      w.step(in);
      assert(!w.contacts && w.stand(w.x,w.feet,w.z,!w.climbing));
    }
    if(csv)std::fprintf(csv,"%d,%.9g,%.9g,%.9g,%.9g,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%s\n",
      ticks,in.drive,in.turn,in.strafe,in.look,int(in.action),int(w.wing),
      w.x,w.feet,w.z,w.yaw,w.pitch,int(w.systems),event);
  }
  void use(const char* event){
    Input press;press.action=true;
    run(press,1,event);
  }
  void walk(Cell q){
    const float dx=q.x+.5f-w.x,dz=q.z+.5f-w.z;
    const float heading=std::atan2(dx,dz);
    const float angle=std::remainder(heading-w.yaw,6.283185307f);
    if(std::abs(angle)>1e-5f){
      const int ticks=int(std::ceil(std::abs(angle)*60.f/1.65f));
      Input turn;
      turn.turn=angle*60.f/(1.65f*ticks);
      run(turn,ticks,"turn");
    }
    // The acceleration ramp on press and deceleration on release are
    // complementary. Leave enough space for both before the next turn.
    const float distance=std::hypot(dx,dz);
    const int ticks=int(std::ceil(distance*60.f/2.1f));
    Input move;
    move.drive=distance*60.f/(ticks*2.1f);
    run(move,ticks,"walk");
    run({},19,"brake");
    assert(w.speed==0 && std::abs(w.x-q.x-.5f)<.015f && std::abs(w.z-q.z-.5f)<.015f);
  }
  void go(Cell target){
    auto steps=path(w,target);
    for(size_t i=0;i<steps.size();++i){
      if(steps[i].y!=w.feet){
        assert(w.nearby()==Lift && !w.lockedLift());
        use("lift");
        assert(w.climbing && w.climbTo==steps[i].y);
        run({},151,"ride");
        assert(!w.climbing && w.feet==steps[i].y);
        ++lifts;
      }else{
        const int delta=steps[i].index()-Cell{int(w.x),int(w.feet),int(w.z)}.index();
        while(i+1<steps.size()&&steps[i+1].index()-steps[i].index()==delta)++i;
        walk(steps[i]);
      }
    }
  }
  void find(Use kind,int id=0){
    for(int i=0;i<w.triggerCount;++i){
      Trigger t=w.triggers[i];
      if(t.kind!=kind||t.id!=id)continue;
      go({int(t.pos.x),int(t.pos.y),int(t.pos.z)});
      assert(w.nearby()==kind);
      return;
    }
    assert(false && "missing trigger");
  }
  void hatch(int id,int dest){
    find(Hatch,id);
    assert(w.hatch()==id);
    const auto geometry=w.geometry;
    const auto start=w.wing;
    if(dest==start){
      use("locked");
      assert(w.wing==start && w.geometry==geometry && w.hatch()==id);
    }else{
      use(id==2?"shortcut":"hatch");
      assert(w.wing==dest && w.geometry!=geometry && w.hatch()==(id==2?2:1-id));
      ++hatches;
    }
  }
  void activate(Cell opened){
    find(Switch);
    auto clear=[&](){return w.stand(opened.x+.5f,float(opened.y),opened.z+.5f);};
    assert(!w.shipActive() && !clear());
    const auto before=w.systems;
    const auto version=w.geometry;
    use("switch");
    assert(w.shipActive() && w.systems==(before|(1u<<(w.wing-1))));
    assert(w.geometry!=version && clear() && w.nearby()!=Switch);
    go(opened);
  }
};
}

int main(int argc,char** argv){
  Tour t;
  if(argc!=1){
    if(argc!=3||std::strcmp(argv[1],"--route"))return 2;
#if defined(_MSC_VER)
    if(fopen_s(&t.csv,argv[2],"w"))return 2;
#else
    t.csv=std::fopen(argv[2],"w");
    if(!t.csv)return 2;
#endif
    std::fputs("ticks,drive,turn,strafe,look,action,wing,x,feet,z,yaw,pitch,systems,event\n",t.csv);
  }
  World& w=t.w;
  w.init(1);
  const auto campaign=save(w);
  assert(w.cityTrip() && !w.systems);
  t.hatch(2,0);                     // pressure shortcut locked at the wharf
  t.hatch(1,1);
  // The failed scupper occupies its saddle, with the crossing to the
  // freight lift and the old slow-frame pose beside the water still open.
  assert(!w.stand(18.5f,5,13.5f) && !w.stand(19.5f,5,14.5f));
  for(int x=6;x<=19;++x)assert(w.stand(x+.5f,5,9.5f));
  assert(w.stand(14.71f,5,15.77f));
  t.activate({15,13,38});           // irrigate, then cross the orchard shutter
  t.hatch(1,2);
  t.hatch(2,2);                     // still locked on the laboratory side
  t.activate({15,1,37});            // release the pressure door
  t.hatch(2,0);t.hatch(2,2);
  t.hatch(1,3);
  t.activate({15,9,19});            // extend the instrument bridge
  t.hatch(2,1);t.hatch(2,3);
  t.hatch(1,0);
  assert(w.systems==7 && !w.cityPower && save(w)==campaign);
  t.find(Exit);t.use("exit");
  assert(!w.city && !w.wing && !w.contacts && save(w)==campaign);
  if(t.csv&&std::fclose(t.csv))return 2;
  // The three system flags survive a return trip. A vanilla campaign
  // save reopens the expedition, independent of the adapter's sidecar.
  assert(w.cityTrip() && w.systems==7 && !w.wing);
  World reopened;reopened.init(9);
  assert(reopened.load(campaign.data()) && !reopened.city && !reopened.systems);
  assert(save(reopened)==campaign);
  // A separate, unpowered reverse lap must remain possible. Test the
  // sealed orchard hatch from the far side before opening any shortcuts.
  Tour reverse;reverse.w.init(1);
  assert(reverse.w.cityTrip());
  reverse.hatch(0,3);reverse.hatch(2,3);
  reverse.hatch(0,2);reverse.hatch(0,1);reverse.hatch(0,0);
  assert(!reverse.w.systems && !reverse.w.contacts && reverse.hatches==4);
  std::printf("Salt Choir: %u ticks, %d lifts, %d hatches, all systems, zero contacts\n",
              unsigned(w.tick),t.lifts,t.hatches);
}
