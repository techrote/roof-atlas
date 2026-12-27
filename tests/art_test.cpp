#include "atlas.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
using namespace atlas;
void check(bool ok, int line) {
  if(!ok) {
    std::fprintf(stderr,"landmark check failed at art_test.cpp line %d\n",line);
    std::abort();
  }
}
#define CHECK(condition) check((condition),__LINE__)

struct Trace {
  int count=0;
  uint32_t hash=2166136261u;
  Vec first{},last{};
  void add(uint32_t n){hash=(hash^n)*16777619u;}
  void point(Vec v){
    const float coords[]={v.x,v.y,v.z};
    for(float c:coords){
      CHECK(std::isfinite(c)&&std::fabs(c)<64.f);
      uint32_t bits;
      static_assert(sizeof(c)==sizeof(bits),"float32 replay");
      std::memcpy(&bits,&c,sizeof(bits));
      add(bits);
    }
  }
  static void receive(void* arg,Vec a,Vec b,Ink ink,uint8_t energy,uint8_t width) {
    Trace& t=*static_cast<Trace*>(arg);
    CHECK(ink<=Gold && energy>=1 && energy<=15 && width>=1 && width<=3);
    if(!t.count)t.first=a;
    t.last=b;
    t.point(a);t.point(b);
    t.add(ink);t.add(energy);t.add(width);
    ++t.count;
  }
};
Trace trace(const World& w,int tier,Style style=Hybrid){
  Trace t;
  drawArt(w,tier,style,Trace::receive,&t);
  CHECK(t.count<=(tier<=0?450:tier==1?800:1250));
  return t;
}

void maps(){
  World w;
  for(uint32_t seed=1;seed<=6;++seed){
    w.init(seed);
    for(int room=0;room<Areas;++room){
      w.jump(room);
      CHECK(w.area==room && w.featureCount>0 && w.featureCount<=32 && w.triggerCount<=24);
      for(int d=0;d<3;++d){
        for(int k=0;k<8;++k){
          w.yaw=k*.78539816f;
          w.tick=k==7?0xffffffffu:uint32_t(k)*19873u;
          Style mode=Style((seed+unsigned(k))%3);
          Trace a=trace(w,d,mode);
          CHECK(a.count>0 && a.hash==trace(w,d,mode).hash);
        }
        w.yaw=0;
        w.tick=23;
        uint32_t before=trace(w,d).hash;
        w.restored[room]=room==1?7:1;
        w.discovered[room]=3;
        w.rebuild();
        CHECK(trace(w,d).hash!=before);
        w.restored[room]=w.discovered[room]=0;
        w.rebuild();
        CHECK(trace(w,d).hash==before);
      }
    }
  }
}
void isolated(){
  World w;
  w.area=1;
  w.featureCount=1;
  for(int kind=0;kind<=Lamp;++kind)for(int tier=0;tier<=2;++tier){
    w.features[0]={Object(kind),{0,3,5},1,0};
    w.tick=0;
    Trace base=trace(w,tier);
    CHECK(base.count>0);
    // Translation and look change in the renderer. The emitted world mesh
    // at a frozen tick must stay identical while in front and in the same LOD.
    w.x=.25f;w.yaw=.2f;w.pitch=.1f;
    CHECK(trace(w,tier).hash==base.hash);
    w.x=w.pitch=w.yaw=0;
    w.tick=67;
    Trace later=trace(w,tier);
    CHECK(base.count==later.count);
    bool moving=kind!=Gate && kind!=Bridge && kind!=Lotus;
    CHECK(moving==(base.hash!=later.hash));
    w.tick=0;
    w.features[0].variant=1;
    if(kind==Bridge || kind==Torus)CHECK(trace(w,tier).hash!=base.hash);
    w.yaw=3.14159265f;
    CHECK(!trace(w,tier).count);
    w.yaw=0;
  }
  w.features[0].scale=0;
  CHECK(!trace(w,2).count);
  w.featureCount=32;
  for(auto& f:w.features)f={Torus,{0,3,5},1,0};
  CHECK(trace(w,-1).hash==trace(w,0).hash);
  CHECK(trace(w,3).hash==trace(w,2).hash);
  drawArt(w,0,Stone,nullptr,nullptr);
}
}

int main(){
  isolated();
  maps();
  std::puts("Landmarks passed: variants, drawing bounds, camera independence, animation and replay.");
}
