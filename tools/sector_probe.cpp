// Optional local map check. Compile with a generated sector_data.h.
#include "sector_view.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace atlas::sector;
namespace {
alignas(8) uint16_t mem[8960];
std::array<uint16_t,320*240> pixels,reference;
int rows;
void collect(void*,int x,int n,const uint16_t* data){
  const int width=320*240/rows;
  for(int j=0;j<rows;++j)std::memcpy(pixels.data()+width*j+x,data+j*n,n*2);
}
int checks=0;
void capture(State& state,unsigned tick){
  for(int flags:{0,8,16,24}){
    render(state,320*240/rows,rows,collect,nullptr,mem,tick,flags);
    reference=pixels;
    for(int m:{1,2,4,7}){
      render(state,320*240/rows,rows,collect,nullptr,mem,tick,m|flags);
      assert(pixels==reference);++checks;
    }
  }
}
}
int main(){
  State state;
  for(int h:{240,320}){
    rows=h;
    state.reset();
    for(int n=0;n<48;++n){
      state.step(.05f,n<24?.85f:0.f,0,n<24?0.f:n<36?.85f:-.85f,0);
      capture(state,n*3);
    }
    for(int i=0;i<SectorCount;++i){
      const auto& sec=sectors[i];
      if(!sec.count||sec.ceil-sec.floor<56)continue;
      const int ref=edges[sec.first];
      const auto& l=lines[ref<0?~ref:ref];
      const float dir=(ref<0?-1.f:1.f)/std::max(.01f,l.length);
      state.x=.5f*(l.x1+l.x2)+(l.y2-l.y1)*dir;
      state.y=.5f*(l.y1+l.y2)-(l.x2-l.x1)*dir;
      state.sector=i;state.z=sec.floor;
      state.yaw=std::atan2((l.x1-l.x2)*dir,(l.y2-l.y1)*dir);
      state.pitch=float(i%9-4)*.09f;
      capture(state,i*7);
    }
  }
  std::printf("%d matched RGB565 frames, %u scratch bytes incl. band\n",checks,
         unsigned(sizeof(view::Scratch)+view::Band*view::MaxSpan*2));
}
