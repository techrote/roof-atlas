#pragma once
#include <cstdint>
namespace atlas {
// Contour reconstructs the scene before the HUD. Preserve both halves of
// smooth texture and straight edges. Only soften a corner when the two
// neighbouring samples are both clearly brighter or both clearly darker.
template<bool odd>
inline void contourPass(uint16_t* out,const uint16_t* side,const uint16_t* row,int width){
  auto green=[](unsigned p){return int((p>>5)&63);};
  // Per-channel quarter steps with complementary rounding on diagonals.
  auto low=[](unsigned a,unsigned b){return (a+b-((a^b)&0x821u))>>1;};
  auto high=[](unsigned a,unsigned b){return (a+b+((a^b)&0x821u))>>1;};
  for(int i=width-2;i>0;--i){
    ++row;++side;out+=2;
    const unsigned c=row[0],v=side[0];
    out[0]=out[1]=uint16_t(c);
    const int l=green(c),d=l-green(v);
    if(d>3){
      const unsigned left=row[-1],right=row[1];
      if(green(left)+3<l)out[0]=uint16_t(odd?high(c,low(left,v)):low(c,high(left,v)));
      if(green(right)+3<l)out[1]=uint16_t(odd?low(c,high(right,v)):high(c,low(right,v)));
    }else if(d< -3){
      const unsigned left=row[-1],right=row[1];
      if(green(left)>l+3)out[0]=uint16_t(odd?high(c,low(left,v)):low(c,high(left,v)));
      if(green(right)>l+3)out[1]=uint16_t(odd?low(c,high(right,v)):high(c,low(right,v)));
    }
  }
}
inline void contourRow(uint16_t* out,const uint16_t* up,const uint16_t* row,
                    const uint16_t* down,int width,int panelY){
  if(width<=0)return;
  out[0]=out[1]=row[0];
  if(width==1)return;
  if(panelY&1)contourPass<true>(out,down,row,width);
  else contourPass<false>(out,up,row,width);
  out[2*width-2]=out[2*width-1]=row[width-1];
}
}
