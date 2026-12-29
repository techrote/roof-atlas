#pragma once
#include <cstdint>
namespace atlas {
// Source row y is sampled at physical X = 2*x + (y & 1). Preserve
// every measured column. Fill the gap from the bracketing pair and
// the phase-matched sample on the neighbouring source row.
inline void staggerRow(uint16_t* out,const uint16_t* up,const uint16_t* row,
                       const uint16_t* down,int width,int panelY,int height,int flip){
  const int phase=((panelY>>1)^flip)&1;
  const auto* across=panelY&1?down:up;
  const bool rim=panelY==0||panelY+1==height;
  auto mean=[](unsigned a,unsigned b){
    return (a&b)+(((a^b)&0xf7deu)>>1);
  };
  auto luma=[](unsigned c){return int((c>>11)+((c>>5)&63)+(c&31));};
  for(int x=0;x<width;x++){
    const int nx=phase?x-1:x+1;
    const unsigned a=row[x],b=nx>=0&&nx<width?row[nx]:a;
    unsigned fill=mean(a,b);
    if(!rim){
      const unsigned v=across[x];
      // Favour a continuous diagonal over a staircase. Across an
      // unrelated high-contrast edge retain the horizontal estimate.
      const int d=luma(v)-luma(fill),g=luma(a)-luma(b);
      const int cross=luma(up[x])-luma(down[x]);
      if(cross*cross<=g*g/4+4)fill=mean(mean(fill,v),v);
      else if(d*d<=g*g/4+16)fill=mean(mean(fill,v),fill);
    }
    out[2*x+phase]=uint16_t(a);
    out[2*x+1-phase]=uint16_t(fill);
  }
}
}
