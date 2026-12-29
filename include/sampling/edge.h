#pragma once
#include <cstdint>

namespace atlas {
// Half-scale scene colours, before the HUD. A vertical discontinuity
// is eligible only where it turns onto one side of a horizontal edge.
// Blend a single subpixel into the supported bank. Flat spans, thin
// strokes and isolated specks keep their exact quantised colours.
inline void edgeRow(uint16_t* out,const uint16_t* up,const uint16_t* row,
                    const uint16_t* down,int width,bool odd){
  if(width<=0)return;
  const auto* across=odd?down:up;
  const auto* behind=odd?up:down;
  // Red and green in native 5:6 weights. Skipping blue also keeps
  // highlights along cold water ripples out of the decision.
  auto luma=[](unsigned c){return int((c>>11)+((c>>5)&63));};
  auto mid=[](unsigned a,unsigned b){return (a&b)+(((a^b)&0xf7deu)>>1);};
  out[0]=out[1]=row[0];
  if(width==1)return;
  for(int i=width-2;i>0;--i){
    ++row;++across;++behind;out+=2;
    const unsigned center=row[0],other=across[0];
    const int c=luma(center),v=luma(other);
    out[0]=out[1]=uint16_t(center);
    // Skip sub-threshold variations. At the midtone boundary, the two
    // horizontal neighbours must fall on opposite sides, and the next
    // row inward must still be on the same side as this pixel.
    if(unsigned(c-v+4)>8){
      const int split=((c+v)>>1)+1;
      const int l=luma(row[-1])-split,r=luma(row[1])-split;
      if((l^r)<0&&((c-v)^(luma(behind[0])-split))>=0)
        out[((l^(v-c))>=0?0:1)]=uint16_t(mid(center,other));
    }
  }
  out[2]=out[3]=row[1];
}
}
