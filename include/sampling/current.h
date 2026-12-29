#pragma once
#include <cstdint>
namespace atlas {
// Host-order Half samples. Blend into the adjacent row and the nearer
// horizontal neighbour, keeping thin highlights and bright foliage sharp.
// A phase only changes the RGB565 rounding on a supported colour cluster.
// No jittered rays, previous frame or accumulation.
inline void currentRow(uint16_t* out,const uint16_t* up,const uint16_t* row,
                       const uint16_t* down,int width,int panelY,int phase){
  if(width<=0)return;
  // One 32-bit word has room for eight times each component.
  constexpr unsigned unit=0x00200801u;
  auto spread=[](unsigned p){return (p|(p<<16))&0x07e0f81fu;};
  auto pack=[](unsigned p){p&=0x07e0f81fu;return uint16_t(p|(p>>16));};
  const unsigned odd=panelY&1;
  const auto* across=odd?down:up;
  const unsigned wave=unsigned(phase)-unsigned(panelY>>1);
  const unsigned base=(1+odd)*unit,sharp=(3+odd)*unit;
  unsigned c=spread(row[0]),l=c;
  for(int x=0;x<width;x++){
    const unsigned right=spread(row[x+(x+1<width)]);
    const unsigned v=spread(across[x]),g=c>>21,r=(c>>11)&31;
    unsigned ink=2*c+v;
    if(g<22||(g<2*r+5&&g<(l>>21)+(right>>21))){
      *out++=pack((ink+l+base)>>2);
      *out++=pack((ink+right+(3*unit-base))>>2);
    }else{
      // Keep three quarters of an accent. Only a bright cyan or green
      // cluster varying on both axes is eligible for animation.
      ink+=4*c;
      unsigned bias=sharp;
      const unsigned b=c&31;
      const bool spray=g>=34&&r>=8&&g>=2*r+5&&g+3-2*b<=6;
      const bool leaf=g>=25&&r>=4&&g>=2*b+12&&g>=2*r+11;
      if((spray||leaf)&&c!=l&&c!=right&&l!=right&&up[x]!=down[x]){
        const unsigned u=spread(up[x]),d=spread(down[x]);
        const unsigned around=l+right+u+d;
        const unsigned gs=around>>21,rs=(around>>11)&127,bs=around&127;
        if(gs>=2*rs+18&&gs>=3*g&&
           (leaf?gs>=2*bs+24:gs+16-2*bs<=32&&(u>>21)>=21&&(d>>21)>=21)){
          // Glints drift down the spray. Leaves change at half that rate.
          const unsigned t=wave+3*unsigned(x);
          bias=(((t>>(spray?1:2))^odd)&1)?7*unit:0;
        }
      }
      *out++=pack((ink+l+bias)>>3);
      *out++=pack((ink+right+(7*unit-bias))>>3);
    }
    l=c;c=right;
  }
}
}
