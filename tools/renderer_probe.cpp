// Host-only input matrix for renderer_008.py. Keep image I/O outside timings.
#include "atlas.h"
#ifdef PROBE_ORRERY
#include "preview.h"
#endif
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace {
using namespace atlas;
using Clock = std::chrono::steady_clock;
struct Frame {
  int width, next;
  std::array<uint16_t,320*240> pixels{};
  static void put(void* ptr,int y,int rows,const uint16_t* p){
    auto& f=*static_cast<Frame*>(ptr);
    if(y!=f.next || rows<=0 || rows>8 || (y+rows)*f.width>int(f.pixels.size()))
      throw std::runtime_error("invalid strip");
    std::copy_n(p,rows*f.width,f.pixels.data()+y*f.width);
    f.next+=rows;
  }
  long long draw(App& app){
    next=0;
    width=app.width();
    auto start=Clock::now();
    app.render(put,this);
    auto elapsed=Clock::now()-start;
    if(next!=app.height() || app.stats.overflow)
      throw std::runtime_error("renderer failure");
    return std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
  }
};
}

int main(int argc,char** argv){
  if(argc!=3)return 2;
  const int repeats=std::atoi(argv[1]);
  FILE* output=repeats==0?std::fopen(argv[2],"wb"):nullptr;
  if(repeats<0 || (!repeats && !output))return 2;
  App a;
  a.init();
  Frame f;
  unsigned rows=0;
  long long warm[3][3]{},cold[3][3]{};
  constexpr int views=Areas
#ifdef PROBE_ORRERY
    +3
#endif
    ;
  for(int i=0;i<views;i++){
    auto& w=a.world;
    if(i<Areas)w.jump(i);
#ifdef PROBE_ORRERY
    else if(!previewOrrery(a,std::array<int,3>{1,8,9}[i-Areas]))
      throw std::runtime_error("invalid Orrery pose");
#endif
    w.messageTicks=0;
    const float startYaw=w.yaw;
    const float startPitch=w.pitch;
    for(int camera=0;camera<4;++camera){
      w.yaw=startYaw+std::array<float,4>{0,.73f,-1.65f,3.14159f}[camera];
      w.pitch=std::array<float,4>{i<Areas?0.f:startPitch,.19f,-.47f,.56f}[camera];
      a.artTime=unsigned(237*camera);
      for(int j=0;j<3;j++){
        a.style=Style(j);
        for(int q=0;q<4;q++)for(bool landscape:{true,false}){
          a.quality=Quality(q);
          a.landscape=landscape;
          // Include all automatic tiers, with each forced tier as a control.
          a.turnIdle=camera==1?0:240;
          a.idle=camera==2?70:240;
          ++w.geometry;
          const auto ns=f.draw(a);
          if(output){
            if(std::fwrite(f.pixels.data(),sizeof(uint16_t),f.pixels.size(),output)!=f.pixels.size())
              return 2;
          }else{
            const int tier=a.stats.divisor-1;
            cold[j][tier]+=ns;
            for(int r=0;r<repeats;r++)warm[j][tier]+=f.draw(a);
          }
          ++rows;
        }
      }
    }
  }
  if(output && std::fclose(output))return 2;
  std::printf("%u %zu ",rows,rendererBytes());
  for(auto& style:warm)for(auto n:style)std::printf("%lld ",n);
  for(auto& style:cold)for(auto n:style)std::printf("%lld ",n);
  std::puts("");
}
