#pragma once
#include <cstdint>
#include <cstring>
#include "sampling/weave.h"

namespace atlas {
// Only winning plant and spillway plates can move the reconstruction.
// Thirty-two source rows cover the longest Half strip plus the delayed
// output row. Each worker owns complete rows of this ring.
struct RippleMask {
  uint8_t rows[32][20]{};
  // Exact unlit inks from blade(), cataract(), spillway() and drain().
  // Never infer the water mask from a lit cyan pixel on a door or HUD.
  static bool accepts(unsigned ink){
    switch(ink){
      case 0x0a302a:case 0x457338:case 0x12583e:case 0x98b84a:
      case 0x286139:case 0x71903d:case 0x133e30:case 0x338055:
      case 0x409b93:case 0x97dfc3:case 0x82bdbc:case 0x76cac1:
      case 0xacedcc:case 0xe2ffe3:case 0x234847:case 0x739783:
      case 0x315b59:case 0x376764:case 0x708e7c:case 0x92ab8a:
      case 0x163536:case 0x183a37:return true;
      default:return false;
    }
  }
  uint8_t* beginRow(int y){
    auto* p=rows[y&31];
    std::memset(p,0,sizeof rows[0]);
    return p;
  }
  void draw(uint16_t* pair,const uint16_t* row,int w,int y,unsigned phase)const{
    // The static bank is exactly Weave. Redistribute a small part of
    // its quarter step within each marked 2x2 footprint. The second
    // row gives back the first row's exact per-channel adjustment.
    weaveRow(pair,nullptr,row,nullptr,w,false,2*y);
    weaveRow(pair+2*w,nullptr,row,nullptr,w,true,2*y+1);
    const uint8_t* bits=rows[y&31];
    auto spread=[](unsigned c){return (c|(c<<16))&0x07e0f81fu;};
    auto pack=[](unsigned a){a&=0x07e0f81fu;return uint16_t(a|(a>>16));};
    auto average=[&](unsigned a,unsigned b){return ((a+b-((a^b)&0x00200801u))>>1)&0x07e0f81fu;};
    for(int base=0;base<w;base+=8){
      unsigned mask=bits[base>>3];
      for(int x=base;mask&&x<w;mask>>=1,++x){
        if(!(mask&1))continue;
        const unsigned c=row[x],g=(c>>5)&63;
        if(g<10)continue;
        const bool water=(c&31)*2+7>=g;
        const unsigned sweep=unsigned(x*3+y*5)+(phase>>(water?0:1));
        const int j=2*x+int((sweep>>2)&1);
        // A sample may touch black steel or a white glint. Skip any
        // redistribution that would overflow or underflow a channel.
        const unsigned a=spread(pair[j]),b=spread(pair[2*w+j]),s=spread(c);
        if(a==s&&b==s)continue;
        const unsigned first=(sweep&2)?a:b,second=(sweep&2)?b:a;
        const unsigned lifted=average(first,s);
        const unsigned other=first+second-lifted;
        const unsigned ok=0x07e0f81fu;
        if(other&~ok)continue;
        pair[j]=pack((sweep&2)?lifted:other);
        pair[2*w+j]=pack((sweep&2)?other:lifted);
      }
    }
  }
};
}
