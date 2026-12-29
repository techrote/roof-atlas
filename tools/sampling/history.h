#pragma once
#include <cstdint>
#include <algorithm>
#include <cmath>
namespace atlas {
// One prior lattice of RGB565 anchors, without accumulated output.
// Camera rotation gives the previous ray. Local colour bounds reject
// disocclusions and most translation errors. No geometry or flow buffer.
struct History {
  uint16_t samples[120][160]{};
  float yaw=0,pitch=0;
  bool ready=false;
  void resolve(const World& w,uint16_t* panel,const uint16_t* row,int phase,int y)const{
    if(!ready)return;
    const float dy=w.yaw-yaw,dp=w.pitch-pitch;
    if(std::abs(dy)>.16f||std::abs(dp)>.1f)return;
    const float v=(119.5f-y)/183;
    const int py=int(std::floor((y+.5f-dp*183*(1+v*v))*.5f));
    if(py<0||py>=120)return;
    const int lastPhase=(py&1)^phase^1;
    for(int x=0;x<160;x++){
      int parity=((y>>1)&1)^phase;
      int next=x+(parity?-1:1);
      if(next<0||next>=160)continue;
      int col=x*2+1-parity;
      const float u=(col-159.5f)/183;
      int px=int(std::floor((col-lastPhase+1+dy*183*(1+u*u))*.5f));
      if(px<0||px>=160)continue;
      const unsigned old=samples[py][px],a=row[x],b=row[next],now=panel[col];
      auto lane=[&](int shift,unsigned mask,unsigned tolerance){
        const auto c=(now>>shift)&mask,p=(old>>shift)&mask;
        if(p+tolerance<c||c+tolerance<p)return c;
        const auto low=std::min((a>>shift)&mask,(b>>shift)&mask);
        const auto high=std::max((a>>shift)&mask,(b>>shift)&mask);
        return (c*2+std::clamp(p,low,high)+1)/3;
      };
      panel[col]=uint16_t((lane(11,31,7)<<11)|(lane(5,63,14)<<5)|lane(0,31,7));
    }
  }
  void record(const World& w,const uint16_t* source){
    for(int y=0;y<120;y++)std::copy_n(source+160*y,160,samples[y]);
    yaw=w.yaw;pitch=w.pitch;ready=true;
  }
};
}
