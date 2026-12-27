#include "atlas.h"
#include "preview.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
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
static void tap(App& a,int x,int y){
  a.pointer(true,x,y);a.pointer(false,x,y);
}
static void expedition(App& a,Frame& first,Frame& second){
  for(bool landscape:{false,true}){
    a.init();a.landscape=landscape;
    const int W=a.width(),H=a.height();
    auto& w=a.world;
    // The thin text sits within a full-height touch row.
    tap(a,W/2,H/2);assert(a.menu);
    tap(a,W/4,H-9);assert(a.journal&&a.page==0&&!a.menu);
    a.advance(120000);assert(!w.tick);
    first.draw(a);assert(!a.stats.faces&&!a.stats.segments);
    tap(a,W/6,H-20);assert(a.page==-1);
    second.draw(a);assert(second.pixels!=first.pixels);
    for(int d=0;d<Areas;d++){
      tap(a,(d%2*2+1)*W/4,32+(2*(d/2)+1)*(H-76)/8);
      assert(a.page==d&&a.journal&&std::strlen(a.hint(d))<=37);
      first.draw(a);
      tap(a,W/6,H-20);
    }
    tap(a,W-30,H-60);assert(a.page==7);
    a.pointer(true,W/2,H-35);a.pointer(true,W/2+20,H-36);a.pointer(false,W/2,H-35);
    assert(a.journal&&w.area==0); // a drag must never trigger travel
    tap(a,W/2,H-35);assert(!a.journal&&w.area==7);
    a.read(7);tap(a,W-10,H-27);assert(!a.journal&&w.area==7);
    assert(!previewOrrery(a,0)&&!previewOrrery(a,10));
    for(int stage=1;stage<=9;stage++){
      assert(previewOrrery(a,stage));
      assert(w.harmonies()==std::min(stage,8)&&w.finale==(stage==9));
      assert(w.feet==9&&w.nearby()==(stage==9?None:Conduct));
      a.map=true;first.draw(a);assert(!a.stats.segments);
      tap(a,50,50);assert(!a.map);
      a.artTime=170;
      for(int style=0;style<3;style++)for(int quality=0;quality<4;quality++){
        a.style=Style(style);a.quality=Quality(quality);
        first.draw(a);assert(a.stats.segments>0&&a.stats.faces>0);
        const float yaw=w.yaw;w.yaw=1.57f;second.draw(a);
        assert(first.pixels!=second.pixels);
        w.yaw=yaw;second.draw(a);assert(first.pixels==second.pixels);
      }
      if(stage==8){tap(a,W/2,H/2);assert(w.finale);}
    }
  }
}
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
  expedition(a,before,after);
  // Serial visits must not replace or advance the expedition, even when the
  // visitor conducts, rotates and travels to a different district.
  a.init(Neon,77);a.rotate();a.quality=Half;a.world.jump(4);
  uint8_t original[SaveSize],restored[SaveSize];
  a.world.save(original);
  App* active=&a;
  RoofVisit visit;
  assert(!visit.end(active)&&!visit.start(active,0,false)&&!visit.start(active,8,true));
  before.draw(a);
  for(int stage:{8,9,1,8}){
    assert(visit.start(active,stage,false)&&active!=&a&&visit.stage==stage);
    assert(active->world.seed==77&&active->style==Neon&&!active->landscape&&active->quality==Half);
    assert(!visit.start(active,8,false));
    after.draw(*active);assert(before.pixels!=after.pixels);
    if(stage==8){tap(*active,120,160);assert(active->world.finale);}
    active->rotate();active->world.jump(5);
    assert(visit.end(active)&&active==&a&&!visit.player&&!visit.stage);
    a.world.save(restored);
    assert(std::memcmp(original,restored,SaveSize)==0);
    after.draw(a);assert(before.pixels==after.pixels);
  }
  return 0;
}
