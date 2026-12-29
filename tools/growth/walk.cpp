// Host reference. Hold the pose, artwork tick and view frustum fixed.
// Only Trim::near (also the distance term of visible) sees the prior eye.
#include "atlas.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace atlas;
namespace atlas { Vec previousEye{}; bool holdDistance=false; }
namespace {
using Frame=std::array<uint16_t,320*240>;
Frame normal,held;
void sink(void* raw,int y,int rows,const uint16_t* src){
  std::copy_n(src,rows*320,static_cast<Frame*>(raw)->data()+y*320);
}
void save(int mode,int route,int index,const char* state,const Frame& src){
  char path[80];std::snprintf(path,sizeof path,"%d-%d-%d-%s.rgb",mode,route,index,state);
  auto* f=std::fopen(path,"wb");assert(f);
  assert(std::fwrite(src.data(),2,320*210,f)==320*210);
  assert(std::fclose(f)==0);
}
void walk(int mode,int route,Quality quality){
  App a;a.init(Hybrid);
  a.pack=1;a.fx=1;a.handheld=true;a.faceMode=15;
  a.stableGrowth=true;a.extendedGrowth=mode!=0;a.quality=quality;
  static uint16_t scratch[App::DepthWords];
  a.bandDepth=scratch;
  auto& w=a.world;w.cityPower=true;
  assert(w.cityTrip()&&w.berth(1));
  w.messageTicks=0;w.pitch=.12f;
  if(route==1){w.x=15.82f;w.z=10.05f;w.yaw=-.06f;}
  if(route==2){w.x=16.31f;w.z=8.87f;w.yaw=-1.22f;}
  assert(w.stand(w.x,w.feet,w.z));w.checkpoint();
  previousEye={w.x,w.feet+1.43f,w.z};
  for(int i=0;i<115;i++){
    if(i){
      Input input;input.drive=1;
      a.advance(100000,input);
      if(w.contacts)break;
    }
    auto render=[&](bool hold,Frame& image){
      holdDistance=hold;++w.geometry;
      a.render(sink,&image);
    };
    render(false,normal);
    int facets=a.cachedFacets,replay=a.replayed,overflow=a.stats.overflow;
    render(true,held);
    int changed=0,strong=0;
    for(int j=0;j<320*210;j++){
      const int p=normal[j],q=held[j];
      if(p==q)continue;
      ++changed;
      const int d=std::abs((p>>11)-(q>>11))+std::abs(((p>>5)&63)-((q>>5)&63))+std::abs((p&31)-(q&31));
      strong+=d>=12;
    }
    std::printf("%d,%d,%d,%d,%.4f,%.4f,%d,%d,%d,%d,%d\n",mode,route,int(quality),i,w.x,w.z,changed,strong,facets,replay,overflow);
    if(quality==Half&&((route==0&&(i==9||i==45||i==50))||(route==1&&i==13)||(route==2&&i==16))){
      save(mode,route,i,"held",held);save(mode,route,i,"current",normal);
    }
    previousEye={w.x,w.feet+1.43f,w.z};
  }
  releaseFittings();
}
}
int main(){
  std::puts("extended,route,quality,frame,x,z,changed,strong,facets,replay,overflow");
  for(int m:{0,1})for(int route:{0,1,2})for(auto q:{Half,Native})walk(m,route,q);
}
