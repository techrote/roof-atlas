#include "atlas.h"
#include "preview.h"
#include "generated/tiles.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

using namespace atlas;
namespace {
struct Capture {
  int width;
  std::array<uint16_t,76800> image{};
  static void strip(void* ctx,int y,int rows,const uint16_t* data){
    auto& c=*static_cast<Capture*>(ctx);
    std::copy_n(data,c.width*rows,c.image.data()+y*c.width);
  }
  void save(const std::string& file)const{
    std::ofstream f(file,std::ios::binary);
    f<<"P6\n"<<width<<" "<<76800/width<<"\n255\n";
    for(auto p:image){
      f.put(char((p>>11)*255/31));f.put(char(((p>>5)&63)*255/63));f.put(char((p&31)*255/31));
    }
    if(!f)throw std::runtime_error("cannot write "+file);
  }
};
void capture(App& a,const std::string& name){
  Capture c{a.width()};
  a.render(Capture::strip,&c);
  if(a.stats.overflow||!a.stats.frames)throw std::runtime_error("render capacity exceeded");
  c.save(name);
  auto& w=a.world;
  std::cout<<name<<","<<w.tick<<","<<w.x<<","<<w.feet<<","<<w.z<<","<<w.yaw<<","<<w.pitch
    <<","<<a.stats.faces<<","<<a.stats.segments<<","<<a.stats.divisor<<","<<w.contacts<<"\n";
}
int number(const char* s,int upper){
  char* end=nullptr;long value=std::strtol(s,&end,10);
  if(!*s||*end||value<0||value>upper)throw std::runtime_error("invalid numeric argument");
  return int(value);
}
}
int main(int argc,char** argv)try{
  if(argc<4){
    std::cerr<<"atlas_host OUTPUT AREA STYLE [--portrait] [--seed N] [--ticks N] [--quality 0..3] [--pack N] [--pose X FEET Z YAW PITCH] [--replay FILE] [--plan] [--orrery 1..9 | --tideworks | --wing 1..3 [--powered] [--fx 0..2] [--mask 0..15]] [--journal | --atlas | --map | --chart]\n";
    return 2;
  }
  App a;World& w=a.world;
  uint32_t seed=1;int ticks=0;
  std::string replay;
  int wing=0,fx=1,mask=15;
  bool portrait=false,plan=false,pose=false,city=false,power=false;
  int stage=0,pack=0;
  std::string panel;
  float p[5]={};Quality quality=Native;
  for(int i=4;i<argc;i++){
    std::string flag=argv[i];
    if(flag=="--portrait")portrait=true;
    else if(flag=="--wing"&&i+1<argc){city=true;wing=number(argv[++i],3);}
    else if(flag=="--fx"&&i+1<argc)fx=number(argv[++i],2);
    else if(flag=="--mask"&&i+1<argc)mask=number(argv[++i],15);
    else if(flag=="--tideworks")city=true;
    else if(flag=="--powered")power=true;
    else if(flag=="--orrery"&&i+1<argc){
      stage=number(argv[++i],Areas+1);
      if(!stage)throw std::runtime_error("Orrery needs 1 to 8 moons or 9 for the finale");
    }
    else if(flag=="--journal"||flag=="--atlas"||flag=="--map"||flag=="--chart")panel=flag;
    else if(flag=="--seed"&&i+1<argc)seed=number(argv[++i],2147483647);
    else if(flag=="--ticks"&&i+1<argc)ticks=number(argv[++i],1000000);
    else if(flag=="--quality"&&i+1<argc)quality=Quality(number(argv[++i],3));
    else if(flag=="--pack"&&i+1<argc)pack=number(argv[++i],skin::PackCount+1);
    else if(flag=="--plan")plan=true;
    else if(flag=="--pose"&&i+5<argc){pose=true;for(float& value:p)value=std::stof(argv[++i]);}
    else if(flag=="--replay"&&i+1<argc)replay=argv[++i];
    else throw std::runtime_error("bad flag or missing arguments: "+flag);
  }
  a.init(Style(number(argv[3],2)),seed);w.jump(number(argv[2],7));w.messageTicks=0;
  a.quality=quality;a.landscape=!portrait;a.pack=uint8_t(pack);
  if((city&&stage)||(!city&&power))throw std::runtime_error("invalid district flags");
  if(city){w.cityPower=power;w.cityTrip();}
  a.fx=uint8_t(fx);a.fxMask=uint8_t(mask);
  if(wing){w.systems=power?7:0;if(!w.berth(wing))throw std::runtime_error("missing berth");w.messageTicks=0;}
  if(stage&&(w.area!=0||!previewOrrery(a,stage)))
    throw std::runtime_error("Orrery requires a valid landing in area 0");
  if(pose){
    if(!w.stand(p[0],p[1],p[2])||!(std::abs(p[3])<=3.142f&&std::abs(p[4])<=.75f))
      throw std::runtime_error("pose outside walkable space");
    w.x=p[0];w.feet=p[1];w.z=p[2];w.yaw=p[3];w.pitch=p[4];
    if(panel=="--map"){
      std::memset(w.seen,0,sizeof w.seen);w.checkpoint();
      Input reset;reset.recover=true;w.step(reset);w.tick=w.messageTicks=0;
    }
  }
  if(plan){
    std::ofstream out(argv[1]);
    for(int y=1;y<=(city?13:stage?9:5);y+=4)for(int z=w.extent(2)-1;z>=0;z--){
      for(int x=0;x<32;x++)out<<(w.cell(x,y,z)?'#':w.stand(x+.5f,float(y),z+.5f)?'.':' ');
      out<<'\n';
    }
    return !out;
  }
  for(int t=0;t<ticks;t++)w.step({});
  a.artTime=w.tick;
  if(panel=="--chart")std::memset(w.seen,0xff,sizeof w.seen);
  if(panel=="--map"||panel=="--chart")a.map=true;
  if(panel=="--journal"||panel=="--atlas")a.read(panel=="--atlas"?-1:w.area);
  std::cout<<"file,tick,x,feet,z,yaw,pitch,faces,segments,divisor,contacts\n";
  if(replay.empty())capture(a,argv[1]);
  else{
    std::ifstream file(replay);if(!file)throw std::runtime_error("cannot open replay");
    std::string line;int frames=0;
    while(std::getline(file,line)){
      if(line.empty()||line[0]=='#')continue;
      std::istringstream stream(line);Input k;int repeat;
      if(!(stream>>repeat>>k.drive>>k.turn>>k.strafe>>k.look>>k.action)||repeat<1||repeat>10000)
        throw std::runtime_error("invalid replay row");
      for(int i=0;i<repeat;i++){
        a.advance(50000,k);k.action=false;
        char suffix[32];std::snprintf(suffix,sizeof suffix,"%04d.ppm",frames++);
        capture(a,std::string(argv[1])+suffix);
      }
    }
    if(!frames)throw std::runtime_error("empty replay");
  }
  std::cerr<<"renderer bytes: "<<rendererBytes()<<", app bytes: "<<sizeof a<<"\n";
  return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
