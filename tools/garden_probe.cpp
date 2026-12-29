#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif
#include "atlas.h"
#include "city_motion.h"
#if defined(PROBE_WIRE)
#include "transfer.h"
#endif
using namespace atlas;

static void check(bool ok,const std::string& what){
  if(!ok)throw std::runtime_error(what);
}
struct Screen {
  std::array<uint16_t,320*240> image{};
  int row=0;
  static void strip(void* p,int y,int n,const uint16_t* src){
    auto& b=*static_cast<Screen*>(p);
    check(y==b.row && n>0 && y+n<=240,"strip order");
    std::copy_n(src,n*320,b.image.data()+320*y);
    b.row+=n;
  }
#if defined(PROBE_WIRE)
#if defined(PROBE_PAIRED)
  const App* paired=nullptr;
#endif
  static void wire(void* p,int y,int n,const uint16_t* src,int div){
    uint16_t dst[320*8];
    check(n>0&&n<=8,"wire rows");
#if defined(PROBE_PAIRED)
    if(auto* app=static_cast<Screen*>(p)->paired){
      directWire(dst,320,y,n,src,div);
      if(y+n>211)app->overlay(y,n,dst,true);
    }else
#endif
    expandWire(dst,320,y,n,src,div);
    for(int i=0;i<n*320;++i)dst[i]=uint16_t((dst[i]>>8)|(dst[i]<<8));
    strip(p,y,n,dst);
  }
#endif
  void render(App& a,bool fast) {
#if defined(PROBE_WIRE)
    a.submitScaled=wire;
#if defined(PROBE_PAIRED)
    a.scaledPrompt=a.faceMode>=10;
    paired=a.scaledPrompt?&a:nullptr;
#endif
#endif
#if defined(PROBE_BAND_DEPTH)
    static uint16_t scratch[App::DepthWords];
    a.bandDepth=fast&&a.faceMode>=15?scratch:nullptr;
#endif
    row=0;a.handheld=fast;
    a.render(strip,this);
    check(row==240&&a.stats.divisor==(a.quality==Half?2:a.quality==Third?3:1),"incomplete render");
  }
};
static Screen firstDraw,repeated;
static int differences(const Screen& a,const Screen& b){
  int n=0;
  for(size_t i=0;i<a.image.size();++i)n+=a.image[i]!=b.image[i];
  return n;
}
static void test(App& app,const std::string& label,std::ofstream& csv){
#if defined(PROBE_BREACH_PLANTS)
  app.stableGrowth=false;
#endif
  const auto& w=app.world;
#if defined(PROBE_FLOWERS) && !defined(PROBE_WORKER)
  app.faceMode=4;
#endif
#if defined(PROBE_WORKER)
  check(app.faceMode>=5&&app.faceMode<=15,"unexpected worker face mode");
#else
  check(app.faceMode==4,"unexpected control face mode");
#endif
  check(w.wing==1 && w.stand(w.x,w.feet,w.z,!w.climbing),"not walkable at "+label);
  check(w.contacts==0,"route contact at "+label);
  struct Setting{const char* name;uint8_t fx,mask;};
  constexpr Setting settings[]={{"auto",1,15},{"fixtures_off",1,14},{"off",0,15},{"full",2,15}};
  for(auto q:{Third,Half,Native}){
    app.quality=q;
    for(auto settingsForPose:settings){
      app.fx=settingsForPose.fx;app.fxMask=settingsForPose.mask;
#if defined(PROBE_FLOWERS)
      app.fxMask|=48;
#endif
      firstDraw.render(app,true);
      const Stats stats=app.stats;
#if defined(PROBE_WORKER)
      const bool assisted=app.assisted;
#else
      constexpr bool assisted=false;
#endif
      check(!stats.overflow,"renderer overflow at "+label);
      repeated.render(app,true);
      check(!app.stats.overflow && !differences(firstDraw,repeated),"unstable redraw at "+label);
      csv<<label<<','<<(q==Third?"third":q==Half?"half":"native")
         <<','<<settingsForPose.name<<','<<int(app.fx)<<','<<int(app.fxMask)
         <<','<<w.tick<<','<<app.artTime<<','<<w.x<<','<<w.feet<<','<<w.z
         <<','<<w.yaw<<','<<w.pitch<<','<<int(w.systems)<<','<<int(w.climbing)
         <<','<<stats.faces<<','<<stats.segments<<','<<int(app.faceMode)<<','<<int(assisted)<<'\n';
      check(std::fwrite(firstDraw.image.data(),2,firstDraw.image.size(),stdout)==firstDraw.image.size(),"write");
    }
  }
  app.fx=1;app.fxMask=15;
}
int main(int argc,char** argv)try {
  check(argc==3,"probe needs route and output CSV");
#if defined(_WIN32)
  check(_setmode(_fileno(stdout),_O_BINARY)!=-1,"stdout");
#endif
  std::ifstream stream(argv[1]);
  std::ofstream csv(argv[2]);
  check(bool(stream)&&bool(csv),"open");
  csv.precision(9);
  csv<<"view,quality,lighting,fx,mask,tick,art_time,x,feet,z,yaw,pitch,systems,climbing,faces,segments,face_mode,assisted\n";
  std::string line;
  std::getline(stream,line);
  int entry=0,action=0;
  std::vector<Input> path;
  while(std::getline(stream,line)){
    std::replace(line.begin(),line.end(),',',' ');
    std::istringstream row(line);
    int ticks,wing,systems;
    Input keys;
    float x,y,z,yaw,pitch;
    std::string event;
    check(bool(row>>ticks>>keys.drive>>keys.turn>>keys.strafe>>keys.look>>keys.action
             >>wing>>x>>y>>z>>yaw>>pitch>>systems>>event),"route CSV");
    check(ticks>0&&ticks<3000&&(!keys.action||ticks==1),"run length");
    path.insert(path.end(),ticks,keys);
    if(wing==1 && !entry)entry=int(path.size());
    if(wing==1 && event=="switch"){action=int(path.size());break;}
  }
  check(entry>0&&action-entry>100,"missing route");
  App a;
  a.init(Hybrid,1);a.pack=1;a.fx=1;a.landscape=true;
  auto& w=a.world;
  check(w.cityTrip(),"city");
  int t=0;
  for(int i=0;i<30;i++){
    // Keep the last two captures immediately before and after USE.
    const int target=i==29?action:entry+(action-1-entry)*i/28;
    for(;t<target;++t){
      w.step(path[t]);++a.artTime;
      check(!w.contacts,"collision on recorded route at tick "+std::to_string(t+1));
    }
    check(w.wing==1 && w.systems==(i==29),"door or irrigation action");
    test(a,"route"+std::to_string(i),csv);
  }
  struct Park { const char* name;float x,y,z,yaw,pitch; };
  constexpr Park views[]={
    {"entrance",15.5f,5,2.5f,0,.12f},{"lift",6.5f,1,10.5f,1.57f,.04f},
    {"spillway",16.86f,5,11.23f,.64f,.04f},{"grating",6.5f,5,10.5f,1.57f,.04f},
    {"canopy",15.5f,5,6.5f,-.7f,.16f},{"orchard",15.5f,13,40,3.14f,.05f},
    {"underpass",14,5,8,.24f,.31f},{"wheel",15.5f,1,23.2f,0,0},{"slow_chute",14.71f,5,15.77f,.27f,.12f},
    {"rotor",10.5f,9,23,.60f,.5f},{"cascade",15.5f,5,4.3f,0,.19f},{"steps",15.5f,5,9.5f,0,.22f}
  };
  for(int on:{0,1}){
    w.systems=uint8_t(on);w.rebuild();a.artTime=w.tick=100;w.messageTicks=0;
    for(const auto& p:views){
      w.x=p.x;w.feet=p.y;w.z=p.z;w.yaw=p.yaw;w.pitch=p.pitch;
      test(a,std::string(p.name)+(on?"_on":"_off"),csv);
    }
  }
  // Reproduce each frame of the arrival in the CYD benchmark's route 4.
  a.init(Hybrid,1);a.pack=1;a.fx=1;a.landscape=true;
  check(motionStart(a,4),"arrival start");
  for(int i=0;i<24;++i){
    motionFrame(a,4,i);
    if(i>=12)test(a,"arrival"+std::to_string(i-12),csv);
  }
  check(!std::fflush(stdout) && bool(csv),"output");
  return 0;
}catch(const std::exception& e){
  std::fprintf(stderr,"%s\n",e.what());
  return 1;
}
