// Same-pose direct pixel comparison for the handheld Monsoon visibility path.
// Build with -DATLAS_HANDHELD=1 -ffp-contract=off and app/world/art/render.
#include "atlas.h"
#include "city_motion.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

using namespace atlas;
static App app;
alignas(4) static uint16_t depth[App::DepthWords],tables[App::TableWords];
static uint16_t reference[2][320*240],pixels[320*240];
static int frames,expected;
static void check(bool ok,const char* label){
  if(!ok){std::fprintf(stderr,"Monsoon comparison %d failed: %s\n",frames,label);std::exit(1);}
}
static void sink(void*,int y,int rows,const uint16_t* p){
  check(y==expected&&y+rows<=app.height(),"panel extent");
  expected+=rows;
  std::copy_n(p,rows*app.width(),pixels+y*app.width());
}
int main(){
  check(initRenderer(),"init");
  for(int route:{14,15,16})for(bool landscape:{true,false})for(auto quality:{Native,Half})for(bool large:{true,false}){
    releaseFittings();
    app=App{};app.init(Hybrid,1);
    app.pack=1;app.landscape=landscape;app.quality=quality;
    app.sampling=quality==Half?2:0;
    app.service=[](){return false;};
    app.flushBand=[](){};
    if(large&&landscape&&quality==Native){
      app.bandDepth=depth;
      app.nativeTables=prepareNativeTables(tables);
    }
    check(motionStart(app,route),"route");
    auto& w=app.world;
    auto compare=[&]{
      auto render=[&](bool fast){
        app.fastHull=fast;app.fastLamp=fast;
        // Force fresh geometric visibility on both sides. Then repeat
        // at the same pose with the resident masks and advancing water.
        ++w.geometry;
        for(int k=0;k<2;++k){
          app.artTime+=k;
          expected=0;app.render(sink,nullptr);
          app.artTime-=k;
          check(expected==app.height()&&!app.stats.overflow,"draw");
          if(fast)check(std::equal(pixels,pixels+320*240,reference[k]),k?"resident":"moving");
          else std::copy_n(pixels,320*240,reference[k]);
        }
      };
      render(false);render(true);
      frames+=2;
    };
    for(int i=0;i<48;++i){strideFrame(app,i);compare();}
    if(route!=14)continue;
    struct Pose{float x,y,z,yaw,pitch;};
    constexpr Pose poses[]={
      {15.5f,5,15,0,.05f},{8.5f,9,26,1.5f,0},{20,13,30,-2.9f,-.28f},
      {8.5f,9,18,0,.02f},{12.5f,1,19.5f,0,.05f},
      {11.5f,13,28.4f,1.f,-.15f},{23.5f,9,29,-1.8f,.03f}
    };
    for(auto pose:poses){
      w.x=pose.x;w.feet=pose.y;w.z=pose.z;w.pitch=pose.pitch;
      for(int i=0;i<8;++i){
        w.yaw=pose.yaw+.785398163f*i;app.artTime=137*i;
        compare();
      }
    }
  }
  std::printf("Field visits: %d matching RGB565 frames\n",frames);
}
