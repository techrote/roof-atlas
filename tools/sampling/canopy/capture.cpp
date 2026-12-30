// CYD landscape output, with a host RGB565 sink in place of the display.
#include "atlas.h"
#include "city_motion.h"
#include "sampling/stream.h"
#include "sampling/temporal.h"
#include "transfer.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace atlas;
namespace {
constexpr int W=320,H=240;
HalfStream stream;
Temporal history;
App a;
alignas(4) uint16_t scratch[App::DepthWords],frame[H*W];
int expected;
void check(bool ok,const char* reason){
  if(!ok){std::fprintf(stderr,"Capture failed at %s\n",reason);std::exit(1);}
}
void panel(void*,int y,int rows,const uint16_t* p){
  check(y==expected&&y+rows<=H,"panel row");
  expected+=rows;
  std::copy_n(p,rows*W,frame+y*W);
}
// Mirror scaledStrip in cyd.cpp. Overlay only after reconstruction.
void scaled(void*,int y,int rows,const uint16_t* src,int div){
  check(div==2&&rows<=8,"Half strip");
  if(a.sampling){
    stream.push(y,rows,src,W,H,a.sampling,a.samplePhase,[](int py,uint16_t* pair,const uint16_t* row){
      if(a.sampling==4){
        history.resolve(pair,row,py);
        history.resolve(pair+W,row,py+1);
      }
      if(py+2>H-29)a.overlay(py,2,pair);
      panel(nullptr,py,2,pair);
    });
  }else{
    alignas(4) uint16_t wire[W*8];
    directWire(wire,W,y,rows,src,div);
    if(y+rows>H-29)a.overlay(y,rows,wire,true);
    for(int i=0;i<W*rows;++i)wire[i]=uint16_t((wire[i]<<8)|(wire[i]>>8));
    panel(nullptr,y,rows,wire);
  }
}
}

int main(int argc,char** argv){
  bool plants=argc>=2&&!std::strcmp(argv[1],"plants");
  if(plants){--argc;++argv;}
  const bool fixed=argc==2&&!std::strcmp(argv[1],"fixed");
  check(argc==1||fixed||(argc==2&&!std::strcmp(argv[1],"walk")),"usage: canopy [plants] [walk|fixed]");
  const int route=argc==2&&!fixed?5:6;
  check(initRenderer(),"renderer initialization");
  auto* poses=std::fopen("poses.csv","w");
  check(poses,"poses.csv");
  std::fprintf(poses,"method,frame,tick,x,feet,z,yaw,pitch,phase,facets,replay\n");
  constexpr const char* methods[]={"half","edge","weave","stagger","temporal","contour","current","ripple","native"};
  constexpr const char* growth[]={"full","broad","sprig"};
  for(int pass=0;pass<(plants?3:9);++pass){
    int m=plants?2:pass;
    const char* label=plants?growth[pass]:methods[pass];
    releaseFittings();
    history.release();
    a=App{};
    a.init(Hybrid);a.flora=plants?pass:0;
    a.adaptiveTurns=false;a.fx=1;a.fxMask=63;a.stableGrowth=true;a.pack=1;
    a.faceMode=15;a.handheld=true;a.quality=m==8?Native:Half;
    a.service=[](){return false;};a.submitScaled=scaled;a.scaledPrompt=true;
    a.flushBand=[](){};a.bandDepth=scratch;a.sampling=uint8_t(m==8?0:m);
    check(motionStart(a,route),"route");
    // Isolate reconstruction from actual water animation. Freeze both the
    // world and artwork clocks and advance only the sampling phase.
    if(fixed){a.world.yaw=.02f;a.world.z=10.05f;a.world.pitch=.06f;
      check(a.world.stand(a.world.x,a.world.feet,a.world.z),"fixed pose");}
    a.world.geometry=100+pass;
    a.ripple=m==7?&stream.wet:nullptr;
    if(m==4)check(history.reserve(),"Temporal allocation");
    char name[32];
    std::snprintf(name,sizeof name,"%s.rgb565",label);
    auto* file=std::fopen(name,"wb");
    check(file,name);
    // Prime history with the stationary frame used in the CYD motion test.
    for(int i=-1;i<24;++i){
      if(!fixed&&i>=0)motionFrame(a,route,i);
      auto& w=a.world;
      a.samplePhase=uint8_t(m==4?history.begin(w,true):m==6||m==7?(fixed?i+1:a.artTime/6):0);
      expected=0;
      a.render(panel,nullptr);
      check(expected==H&&!a.stats.overflow&&!a.stats.dropped&&!w.contacts,"render");
      check(a.stats.divisor==(m==8?1:2)&&a.assisted,"sampling rate");
      if(i<0)continue;
      check(std::fwrite(frame,sizeof(uint16_t),H*W,file)==H*W,name);
      std::fprintf(poses,"%s,%d,%u,%.4f,%.4f,%.4f,%.8f,%.8f,%u,%d,%d\n",label,
        i+1,unsigned(w.tick),w.x,w.feet,w.z,w.yaw,w.pitch,unsigned(a.samplePhase),
        int(a.cachedFacets),int(a.replayed));
    }
    check(std::fclose(file)==0,name);
  }
  releaseFittings();
  check(std::fclose(poses)==0,"poses.csv");
}
