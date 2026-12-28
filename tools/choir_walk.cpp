// Pipe unmodified native RGB565 frames to FFmpeg via choir_walk.py.
// CSV poses are assertions only. Every camera move comes from World::step.
#include "atlas.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

using namespace atlas;
namespace {
void check(bool ok,const char* error){
  if(!ok)throw std::runtime_error(error);
}
struct Film {
  App app;
  std::array<uint16_t,320*240> pixels{};
  int rows=0,frames=0,phase=0;
  static void capture(void* context,int y,int n,const uint16_t* strip){
    auto& f=*static_cast<Film*>(context);
    check(f.rows==y && n>0 && y+n<=240,"out-of-order strip");
    std::copy_n(strip,320*n,f.pixels.data()+320*y);
    f.rows+=n;
  }
  void show(int copies=1){
    rows=0;
    app.render(capture,this);
    check(rows==240 && !app.stats.overflow && app.stats.divisor==1,"incomplete native frame");
    for(int i=0;i<copies;++i)
      check(std::fwrite(pixels.data(),sizeof(uint16_t),pixels.size(),stdout)==pixels.size(),"pipe closed");
    frames+=copies;
  }
  void replay(std::string line){
    std::replace(line.begin(),line.end(),',',' ');
    std::istringstream row(line);
    int ticks,wing,systems;
    float x,y,z,yaw,pitch;
    Input controls;
    std::string event;
    check(bool(row>>ticks>>controls.drive>>controls.turn>>controls.strafe>>controls.look>>controls.action
                  >>wing>>x>>y>>z>>yaw>>pitch>>systems>>event),"malformed route");
    check(ticks>0 && ticks<=3000 && (!controls.action||ticks==1),"invalid run length");
    World& w=app.world;
    const bool pause=controls.action && event!="lift";
    if(pause)show(5);
    for(int i=0;i<ticks;++i){
      w.step(controls);
      ++app.artTime;
      check(!w.contacts && w.stand(w.x,w.feet,w.z,!w.climbing),"collision during replay");
      // At 30 frames/s, sixteen ticks per frame is 8x. Carry the sampling
      // phase between CSV rows, doubling the cadence on turns and lifts.
      phase+=controls.turn!=0||event=="ride"?2:1;
      if(phase>=16){phase-=16;show();}
    }
    check(w.wing==wing && w.systems==systems && std::abs(w.x-x)<.0001f && std::abs(w.z-z)<.0001f
          && std::abs(w.feet-y)<.0001f && std::abs(w.yaw-yaw)<.0001f && std::abs(w.pitch-pitch)<.0001f,
          "diverged from the integration test");
    if(pause)show(event=="exit"?30:event=="switch"?24:event=="locked"?16:10);
  }
};
}

int main(int argc,char** argv)try{
  check(argc==2,"expected a choir_test CSV");
#if defined(_WIN32)
  check(_setmode(_fileno(stdout),_O_BINARY)!=-1,"failed to set binary mode");
#endif
  std::ifstream csv(argv[1]);
  std::string line;
  check(bool(std::getline(csv,line)) && line.find("ticks,drive,turn,strafe,look,action,")==0,
        "missing route header");
  Film film;
  film.app.init(Hybrid,1);
  film.app.pack=1;
  film.app.quality=Native;
  World& w=film.app.world;
  check(w.cityTrip(),"cannot enter Tideworks");
  film.show(15);
  while(std::getline(csv,line))film.replay(line);
  check(csv.eof() && !w.city && w.systems==7 && !w.contacts,"unfinished tour");
  check(!std::fflush(stdout),"failed to flush frames");
  std::fprintf(stderr,"%u ticks, %d native frames, zero contacts\n",unsigned(w.tick),film.frames);
  return 0;
}catch(const std::exception& e){
  std::fprintf(stderr,"Walk replay failed: %s\n",e.what());
  return 1;
}
