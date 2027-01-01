#include "blackwater.h"
#include <array>
#include <cassert>
#include <cstring>
#include <cstdio>

using namespace atlas;
namespace {
App a;
std::array<uint16_t,320*240> pixels;
int row=0;
void sink(void*,int y,int rows,const uint16_t* p){
  assert(row==y&&rows>0&&rows<=8&&y+rows<=a.height());
  std::copy_n(p,rows*a.width(),pixels.data()+y*a.width());row+=rows;
}
void draw(){
  row=0;a.render(sink,nullptr);
  if(a.stats.overflow)std::fprintf(stderr,"overflow %d/%d at %.2f\n",a.stats.faces,a.stats.segments,a.world.z);
  assert(row==a.height()&&!a.stats.overflow);
}
void shot(int index){
  char s[32];std::snprintf(s,sizeof s,"view%03d.ppm",index);
  auto* out=std::fopen(s,"wb");assert(out);
  std::fprintf(out,"P6\n320 240\n255\n");
  for(int c:pixels){
    std::fputc((c>>11)*255/31,out);std::fputc(((c>>5)&63)*255/63,out);std::fputc((c&31)*255/31,out);
  }
  std::fclose(out);
}
}
int main(int argc,char** argv){
  bool continuous=argc>1&&!std::strcmp(argv[1],"--full");
  bool gallery=argc>1&&!std::strcmp(argv[1],"--gallery");
  a.init(Hybrid,19);a.quality=Native;a.pack=1;
  auto& w=a.world;
  w.jump(3);
  const Vec pose{w.x,w.feet,w.z};
  std::array<uint8_t,SaveSize> original,after;
  w.save(original.data());
  assert(w.blackwater()&&w.city&&w.wing==4);
  int count=0,views=0;
  uint32_t signature=2166136261u;
  unsigned tris=0,plants=0;
  while(w.z<grotto::Length-2){
    assert(++count<2700);
    grotto::follow(a);
    assert(w.stand(w.x,w.feet,w.z));
    if(continuous||(gallery&&count%12==1)||count%25==1){
      draw();
      for(uint16_t c:pixels)signature=(signature^c)*16777619u;
      tris=std::max(tris,a.stats.faces);plants=std::max(plants,a.stats.segments);
      if(gallery&&count%12==1){
        std::printf("%d %.2f %.2f %.2f\n",views,w.x,w.feet,w.z);shot(views++);
      }
    }
  }
  std::printf("Survey RGB565 %08x\\n",signature);
  assert(w.nearby()==Exit&&!w.contacts&&!a.stats.dropped);
  w.save(after.data());assert(original==after);
  Input action;action.action=true;w.step(action);
  assert(!w.city&&!w.wing&&w.x==pose.x&&w.feet==pose.y&&w.z==pose.z);
  draw();assert(w.cityTrip()&&w.berth(1)&&w.blackwater());
  for(int i=0;i<160;i+=3){
    grotto::start(w,1+i*3.f);
    w.yaw+=3.1415926f;w.pitch=(i%5-2)*.37f;
    a.quality=Quality(1+i/3%3);a.rotate();draw();
  }
  a.map=true;draw();a.map=false;
  a.journal=true;draw();a.journal=false;
  w.step({0,0,0,0,false,true});assert(w.stand(w.x,w.feet,w.z));
  assert(w.cityTrip());draw();
  w.save(after.data());assert(original==after);
  std::printf("Blackwater: %d steps, peak %u triangles, %u cards\n",count,tris,plants);
}
