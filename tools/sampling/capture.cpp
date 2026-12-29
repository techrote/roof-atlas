// Emit little-endian RGB565 captures of the handheld scene before the overlay.
#include "atlas.h"
#include "city_motion.h"
#include "edge.h"
#include "weave.h"
#include "stagger.h"
#include "history.h"
#include <array>
#include <cstdio>
#include <cassert>
#include <algorithm>
using namespace atlas;

namespace {
constexpr int W=320,H=240;
std::array<uint16_t,W*H> frame;
std::array<uint16_t,W*H/4> source;
int received;
History history;
void full(void*,int y,int n,const uint16_t* p){
  assert(y==received&&y+n<=H);received+=n;
  std::copy_n(p,n*W,frame.data()+y*W);
}
void half(void*,int y,int n,const uint16_t* p,int div){
  assert(y==received&&y+n<=H&&div==2&&!(y%2)&&!(n%2));received+=n;
  std::copy_n(p,n*W/4,source.data()+y*W/4);
}
void capture(App& app,int mode){
  app.faceMode=mode;
  app.quality=mode==0?Native:Half;
  if(mode==0)app.faceMode=15;
  app.scaledPrompt=true;app.submitScaled=half;
  static uint16_t scratch[App::DepthWords];
  app.bandDepth=scratch;
  received=0;
  app.render(full,nullptr);
  assert(received==H&&!app.stats.overflow&&!app.stats.dropped&&!app.world.contacts);
}
void output(FILE* file,const App& a,int method){
  if(method!=4){
    constexpr int w=W/2;
    for(int y=0;y<H;y++){
      const uint16_t* row=source.data()+w*(y/2);
      const auto* up=y>=2?row-w:row;
      const auto* down=y<H-2?row+w:row;
      auto* dst=frame.data()+y*W;
      if(method==1)edgeRow(dst,up,row,down,w,y&1);
      else if(method==2)weaveRow(dst,up,row,down,w,y&1,y);
      else if(method==3||method==5){
        const int phase=a.faceMode&1;
        staggerRow(dst,up,row,down,w,y,H,phase);
        if(method==5)history.resolve(a.world,dst,row,phase,y);
      }
      else for(int x=0;x<W;x++)dst[x]=row[x/2];
    }
    for(int y=0;y<H;y+=8)a.overlay(y,8,frame.data()+y*W);
  }
  assert(std::fwrite(frame.data(),2,W*H,file)==W*H);
}
}
int main(int argc,char** argv){
  if(argc!=2)return 1;
  FILE* file=std::fopen(argv[1],"wb");
  assert(file);
  for(bool canopy:{false,true}){
    history.ready=false;
    App a;a.init(Hybrid);a.pack=1;assert(motionStart(a,5));
    if(canopy){
      auto& w=a.world;w.x=15.5f;w.feet=5;w.z=6.5f;
      w.yaw=-.77f;w.pitch=.16f;w.messageTicks=0;
      w.systems=1;w.rebuild();assert(w.stand(w.x,w.feet,w.z));
    }
    for(int i=0;i<24;i++){
      if(canopy){
        Input pan;pan.turn=.31f;pan.look=i<12?.26f:-.18f;
        a.advance(100000,pan);
      }else motionFrame(a,5,i);
      capture(a,15);
      for(int j=0;j<3;j++)output(file,a,j);
      capture(a,16);output(file,a,3);
      capture(a,0);output(file,a,4);
      capture(a,16+(i&1));output(file,a,5);
      history.record(a.world,source.data());
    }
    releaseFittings();
  }
  return std::fclose(file);
}
