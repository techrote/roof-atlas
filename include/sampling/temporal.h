#pragma once
#include "atlas.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>

namespace atlas {
// Exactly one previous RGB565 half frame, plus one spare row. Submit each
// physical row to resolve() after staggerRow, before the HUD or byte swap.
// Single owner. Reset on leaving the mode or breaking the frame sequence.
class Temporal {
  // Each page holds six landscape or eight portrait scanlines, so a
  // source row never straddles allocations on a fragmented classic CYD.
  struct Page { uint16_t words[960]; };
  Page* pages[20]{};
  uint16_t* borrowed=nullptr;
  uint16_t spare[160];
  uint8_t lookup[2][320];
  int width=160,height=120,origin=0,nextOrigin=0,phase=0,expected=-1;
  float x=0,z=0,feet=0,yaw=0,pitch=0,tilt=0;
  uint32_t geometry=0,seed=0;
  uint8_t wing=0,area=0;
  bool city=false,ready=false,blend=false;

  int wrap(int slot)const{return slot>height?slot-height-1:slot;}
  uint16_t* line(int slot){
    if(slot==height)return spare;
    const int offset=slot*width;
    if(borrowed)return borrowed+offset;
    return pages[offset/960]->words+offset%960;
  }
  int projected(int y)const{
    const float v=(height-.5f-y)/183;
    const float t=(y+.5f-tilt*(1+v*v))*.5f;
    return t<0?-1:int(t);
  }
  void mapColumns(float pan){
    // Keep the reference's binary32 operation order, even beside a
    // half-pixel boundary. Reuse these two maps for all projected rows.
    for(int col=0;col<2*width;col++){
      const float u=(col-(width-.5f))/183;
      const float shift=pan*(1+u*u);
      for(int p=0;p<2;p++){
        const float t=(col-p+1+shift)*.5f;
        lookup[p][col]=t>=0&&t<width?uint8_t(t):255;
      }
    }
  }
  void filter(uint16_t* panel,const uint16_t* row,int y) {
    const int py=projected(y);
    if(unsigned(py)>=unsigned(height))return;
    const auto* previous=line(wrap(origin+py));
    const auto* map=lookup[(py&1)^phase^1];
    const int parity=((y>>1)&1)^phase;
    for(int j=parity;j<width-1+parity;j++){
      const int col=2*j+1-parity,px=map[col];
      if(px==255)continue;
      const unsigned old=previous[px],a=row[j],b=row[j+1-2*parity],now=panel[col];
      if(a==b&&now==a)continue;
      auto lane=[&](int shift,unsigned mask,unsigned tolerance){
        const unsigned c=(now>>shift)&mask,p=(old>>shift)&mask;
        if(p+tolerance<c||c+tolerance<p)return c;
        const auto lo=std::min((a>>shift)&mask,(b>>shift)&mask);
        const auto hi=std::max((a>>shift)&mask,(b>>shift)&mask);
        return (c*2+std::clamp(p,lo,hi)+1)/3;
      };
      panel[col]=uint16_t((lane(11,31,7)<<11)|(lane(5,63,14)<<5)|lane(0,31,7));
    }
  }
public:
  Temporal()=default;
  Temporal(const Temporal&)=delete;
  Temporal& operator=(const Temporal&)=delete;
  ~Temporal(){release();}
  static constexpr int Words=160*120;
  bool usingTail()const{return borrowed!=nullptr;}
  bool reserve(uint16_t* tail=nullptr){
    // The adapter fences these last Words out of every display write
    // until release. The caller retains ownership of the allocation.
    if(tail!=borrowed){
      release();
      borrowed=tail;
    }
    if(borrowed)return true;
    if(pages[19])return true;
    for(auto& p:pages){
      p=new(std::nothrow) Page;
      if(!p){release();return false;}
    }
    return true;
  }
  void reset(){expected=-1;origin=phase=0;ready=blend=false;}
  void release(){
    reset();
    borrowed=nullptr;
    if(pages[0])for(auto& p:pages){delete p;p=nullptr;}
  }
  int begin(const World& w,bool landscape=true){
    if(!borrowed&&!pages[19])return 0;
    if(expected>=0||width!=(landscape?160:120)||geometry!=w.geometry||
       area!=w.area||city!=w.city||wing!=w.wing||seed!=w.seed||
       std::abs(w.x-x)>1||std::abs(w.z-z)>1||std::abs(w.feet-feet)>1)reset();
    width=landscape?160:120;height=landscape?120:160;
    const float dy=w.yaw-yaw,dp=w.pitch-pitch;
    blend=ready&&std::abs(dy)<=.16f&&std::abs(dp)<=.1f;
    phase=ready?phase^1:0;
    tilt=dp*183;
    nextOrigin=origin;
    if(blend){
      mapColumns(dy*183);
      // With positive pitch the old scanline can lag the newly drawn
      // one. Shift the new lattice backwards into the unused far rows
      // and the spare. The pitch projection is increasing in this range.
      // Maximum backward displacement is at a rim. After writing row r
      // (panel 2r+1), row r-lag is strictly below every future read.
      if(tilt>0){
        const int lag=height-projected(2*height-1);
        nextOrigin=wrap(origin+height+1-lag);
      }
    }
    x=w.x;feet=w.feet;z=w.z;yaw=w.yaw;pitch=w.pitch;
    geometry=w.geometry;seed=w.seed;city=w.city;wing=w.wing;area=w.area;
    expected=0;ready=false;
    return phase;
  }
  void resolve(uint16_t* panel,const uint16_t* row,int y){
    if(y!=expected||y<0){reset();return;}
    if(blend)filter(panel,row,y);
    if(y&1)std::memcpy(line(wrap(nextOrigin+y/2)),row,width*sizeof(uint16_t));
    if(++expected==height*2){
      origin=nextOrigin;ready=true;expected=-1;
    }
  }
};
}
