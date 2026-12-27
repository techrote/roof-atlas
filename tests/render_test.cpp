#include "atlas.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <array>
#include <cmath>
using namespace atlas;

struct Frame {
  int row=0,width=320;
  std::array<uint16_t,76800> pixels{};
  static void receive(void* ctx,int y,int n,const uint16_t* src){
    auto& f=*static_cast<Frame*>(ctx);
    assert(f.row==y&&n>0&&n<=8&&(y+n)*f.width<=76800);
    std::copy_n(src,n*f.width,f.pixels.data()+y*f.width);f.row+=n;
  }
  void draw(App& a){
    width=a.width();row=0;a.render(receive,this);
    assert(row==a.height()&&a.stats.overflow==0);
    assert(std::any_of(pixels.begin(),pixels.end(),[&](uint16_t p){return p!=pixels[0];}));
  }
};
int main(){
  App a;a.init();auto& w=a.world;
  static Frame before,after;
  unsigned peak=0;
  for(int area=0;area<Areas;area++){
    w.jump(area);w.messageTicks=0;
    for(int style=0;style<3;style++){
      a.style=Style(style);
      for(int d=0;d<4;d++)for(bool landscape:{true,false}){
        a.quality=Quality(d);a.landscape=landscape;
        before.draw(a);
        peak=std::max(peak,a.stats.faces);
        float start=w.yaw;w.yaw+=1.7f;after.draw(a);
        assert(before.pixels!=after.pixels);w.yaw=start;
        after.draw(a);assert(before.pixels==after.pixels);
      }
    }
  }
  std::printf("max faces %u, renderer %zu bytes\n",peak,rendererBytes());
  a.init();
  uint32_t clock=0xffff0000u;
  a.sample(clock,0xffff0100u,true,160,130);
  a.sample(clock,0xffff2800u,true,230,80);
  a.sample(clock,0x1000u,false,230,80);
  assert(w.yaw>0&&w.speed==0&&!a.menu&&!a.held);
  a.init();a.pointer(true,180,130);a.pointer(true,230,80);a.advance(100000);
  assert(w.yaw>0&&w.speed>0);
  a.pointer(false,230,80);assert(!a.menu&&w.speed==0);
  a.pointer(true,160,80);a.pointer(false,160,80);assert(a.menu);
  before.draw(a);assert(!a.stats.faces&&!a.stats.segments);
  a.rotate();assert(!a.landscape&&!a.held);
  a.map=true;a.menu=false;after.draw(a);
  a.map=false;a.quality=Auto;a.advance(300000);before.draw(a);assert(a.stats.divisor==1);
  Input input;input.turn=1;a.advance(50000,input);after.draw(a);assert(a.stats.divisor==3);
  a.advance(100000);after.draw(a);assert(a.stats.divisor==2);
  // A closed wall must mask every line behind it.
  a.init();w.featureCount=w.triggerCount=0;w.messageTicks=0;w.yaw=w.pitch=0;
  for(int x=0;x<32;x++)for(int y=0;y<12;y++)w.set(x,y,14,Rock);
  w.geometry++;before.draw(a);
  w.features[w.featureCount++]={Torus,{w.x,3,18},1,0};after.draw(a);
  assert(a.stats.segments&&before.pixels==after.pixels);
  for(int x=0;x<32;x++)for(int y=0;y<12;y++)w.set(x,y,14,Air);
  w.geometry++;after.draw(a);assert(before.pixels!=after.pixels);
  return 0;
}
