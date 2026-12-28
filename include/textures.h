#pragma once
#include "atlas.h"
#include "generated/tiles.h"
#include <cstring>
#include <limits>

namespace atlas::skin {
static_assert(sizeof(tiles[0])==680, "Expected 32/16/8/4 mip chain at 4 bpp");

// Selection is independent of the renderer. The menu can show the selected
// pack while Neon deliberately uses the original untextured palette.
inline int resolve(const App& app) {
  if(app.pack==1) {
    if(app.world.wing==1 && Rootbound>=0)return Rootbound;
    if(app.world.wing)return PackCount>=7?6:-1;
    if(app.world.city)return PackCount>=6?5:-1;
    if(app.world.area>=Areas)return -1;
    const bool roof=app.world.area==0 && app.world.feet>7.f;
    const int i=districts[roof?Areas:app.world.area];
    return i<PackCount?i:-1;
  }
  return app.pack>=2 && app.pack<2+PackCount ? app.pack-2 : -1;
}

// The same 64 units per world cell apply on every face, independent of how
// greedy meshing joins its neighbours. A two-cell tile doubles the UV period.
inline int nibble(const uint8_t* tile,unsigned index) {
  return (tile[index>>1]>>((index&1)*4))&15;
}
inline int texel(const uint8_t* tile,int u,int v,int level,int repeat) {
  constexpr int start[]={0,512,640,672};
  const unsigned x=(unsigned(u)>>repeat)&31, y=(unsigned(v)>>repeat)&31;
  return nibble(tile+start[level],((y>>level)<<(5-level))+(x>>level));
}

// Approximate screen-pixel coverage in full-resolution texels. Forward
// distance divided by eye-to-plane separation increases the footprint on
// grazing surfaces. Both factors below are constant over a whole face.
struct Footprint {
  float scale, slope;
  Footprint(float invFocal,float separation,int repeat)
    :scale(invFocal*(repeat==2?16.f:32.f)),
     slope(scale/(separation<.125f?.125f:separation)) {}
  float at(float distance)const {
    const float oblique=distance*slope;
    return distance*(scale>oblique?scale:oblique);
  }
};

// Blend consecutive mip levels with eight fractional steps, then fade the
// last level to neutral. Negative and positive relief round symmetrically.
inline int lod(float footprint) {
  // For positive binary32, the exponent is the mip octave, and the first
  // three mantissa bits select its eighth. memcpy avoids type punning.
  static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559);
  uint32_t bits;
  std::memcpy(&bits,&footprint,sizeof bits);
  const int index=int(bits>>20)-127*8;
  return index<0?0:index>32?32:index;
}
inline int biasAt(const uint8_t* tile,int u,int v,int repeat,int contrast,int step) {
  if(step>=32)return 0;
  const unsigned x=(unsigned(u)>>repeat)&31, y=(unsigned(v)>>repeat)&31;
  if(!step){
    const int near=(nibble(tile,(y<<5)+x)-8)*contrast;
    // Bias signed division into the nonnegative range. The extra unit for
    // negative values makes exact half steps round away from zero.
    return ((near+8*8+4-(near<0))>>3)-8;
  }
  const int mix=step&7;
  int a,b;
  // Constant shifts and offsets avoid a dynamic divide or two independent
  // UV calculations. Level zero magnification needs only a single read.
  if(step<8){
    a=nibble(tile,(y<<5)+x);
    b=nibble(tile+512,((y>>1)<<4)+(x>>1));
  }else if(step<16){
    a=nibble(tile+512,((y>>1)<<4)+(x>>1));
    b=nibble(tile+640,((y>>2)<<3)+(x>>2));
  }else if(step<24){
    a=nibble(tile+640,((y>>2)<<3)+(x>>2));
    b=nibble(tile+672,((y>>3)<<2)+(x>>3));
  }else{
    a=nibble(tile+672,((y>>3)<<2)+(x>>3));
    b=8;
  }
  const int value=((a-8)*8+mix*(b-a))*contrast;
  return ((value+8*64+32-(value<0))>>6)-8;
}
inline int bias(const uint8_t* tile,int u,int v,int repeat,int contrast,float footprint) {
  return biasAt(tile,u,v,repeat,contrast,lod(footprint));
}
}
