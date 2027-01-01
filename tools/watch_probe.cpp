// Handheld RGB565 and pose stream for watch_parity.py.
#include "atlas.h"
#include "city_motion.h"
#include "sampling/weave.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
using namespace atlas;
static App a;
alignas(4) static uint16_t depth[App::DepthWords],frame[320*240];
static int expected,n;
static void check(bool ok,const char* msg){
 if(!ok){std::fprintf(stderr,"frame %d failed at %s\n",n,msg);std::exit(2);}
}
static void panel(void*,int y,int rows,const uint16_t* p){
 check(y==expected&&rows+y<=a.height(),"panel row");expected+=rows;
 std::copy_n(p,rows*a.width(),frame+y*a.width());
}
static void scaled(void*,int y,int rows,const uint16_t* src,int div){
 int W=a.width(),H=a.height();
 check(div==2&&rows<=8&&!((y|rows)&1),"Half strip");
 alignas(4) uint16_t wire[2*320];
 for(int py=y;py<y+rows;py+=2,src+=W/2){
  weaveWire(wire,src,W/2);
  if(py+2>H-29)a.overlay(py,2,wire,true);
  for(int j=0;j<2*W;j++)wire[j]=uint16_t((wire[j]<<8)|(wire[j]>>8));
  panel(nullptr,py,2,wire);
 }
}
struct Shot{float x,y,z,yaw,pitch,dx,dz,turn;int mode;};
int main(){
  Shot shots[]={
    {15.5,5,4,0,0,.42,5.4,.04,0},
    {15.5,5,12.4,-.49,.12,-.92,3.65,-.44,0},
    {6,5,21.3,0,.01,0,5.65,0,0},
    {6,5,29.6,.6,.1,6.2,1,.05,0},
    {16,5,30,.0,.12,0,4,0,0},
    {15.5,1,33.5,0,.15,0,3.05,0,0},
    {16,5,32.2,0,.12,0,2.72,0,1},
    {9.4,9,49.2,1.08,.09,5.9,0,-.96,1},
    {29.5,9,47.6,0,.08,0,4.3,0,1},
    {26.5,9,18.5,0,.21,0,6.8,-.46,2},
    {13.5,9,28.1,0,-.03,0,7.5,0,2},
    {13.5,13,30.6,2.62,-.21,0,0,1.11,2},
    {20.5,13,30.5,0,.34,0,3.5,-.47,2}
  };
 check(initRenderer(),"renderer init");
 auto* file=std::fopen("rgb565.bin","wb");
 auto* poses=std::fopen("poses.csv","w");
 check(file&&poses,"file");
 std::fprintf(poses,"n,width,quality,fx,route,shot,index,wing,drive,x,feet,z,yaw,pitch,artTime\n");
 int revision=0;
 for(bool landscape:{true,false})for(auto quality:{Native,Half})for(int fx:{0,1,2})for(int route:{11,12,13,0,-1}){
   const bool walk=route<0;
   if(walk&&(!landscape||fx!=1))continue;
   releaseFittings();a=App{};a.init(Hybrid,1);a.flora=3;
   a.adaptiveTurns=false;a.fx=fx;a.fxMask=63;a.stableGrowth=true;a.pack=1;
   a.faceMode=15;a.handheld=true;a.quality=quality;a.landscape=landscape;
   a.service=[](){return false;};a.submitScaled=scaled;a.scaledPrompt=true;
   a.flushBand=[](){};a.bandDepth=landscape&&quality==Native?depth:nullptr;a.sampling=quality==Native?0:2;
   auto& w=a.world;
   auto emit=[&](int shot,int i){
     check(w.stand(w.x,w.feet,w.z),"pose");
     expected=0;a.render(panel,nullptr);
     check(expected==a.height()&&a.stats.divisor==a.divisor(),"panel");
     check(!a.stats.overflow&&!a.stats.dropped&&!w.contacts,"render");
     check(std::fwrite(frame,sizeof(frame),1,file)==1,"frame write");
     std::fprintf(poses,"%d,%d,%s,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%u\n",
       n++,a.width(),quality==Native?"Native":"Half Weave",fx,route,shot,i,w.wing,int(w.driveOnline),
       w.x,w.feet,w.z,w.yaw,w.pitch,unsigned(a.artTime));
   };
   if(walk){
     check(motionStart(a,11),"cryo walk");w.geometry=100*(++revision);
     expected=0;a.render(panel,nullptr);
     check(expected==a.height(),"prime");
     for(int i=0;i<240;i++){strideFrame(a,i);emit(-1,i);}
   }else if(route){
     check(motionStart(a,route),"route");w.geometry=100*(++revision);
     emit(-1,-1);
     for(int i=0;i<24;i++){motionFrame(a,route,i);emit(-1,i);}
   } else {
     check(w.lastWatch(),"Last Watch");w.messageTicks=0;
     int shot=0;
     for(auto s:shots){
       w.driveOnline=s.mode!=0;w.wing=s.mode==2?6:5;w.rebuild();w.geometry=100*(++revision);
       for(int j=0;j<4;j++){
         float t=j/3.f;w.x=s.x+t*s.dx;w.z=s.z+t*s.dz;w.feet=s.y;
         w.yaw=s.yaw+t*s.turn;w.pitch=s.pitch;a.artTime=j==0?5:j==1?132:j==2?145:235;
         emit(shot,j);
       }
       shot++;
     }
   }
 }
 check(std::fclose(file)==0&&std::fclose(poses)==0,"close");
}
