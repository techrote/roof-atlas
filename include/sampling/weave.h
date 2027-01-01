#pragma once
#include <cstdint>
namespace atlas {
// Expand one logical row directly into two byte-swapped panel rows. Both
// roundings use the same midpoint. They differ by one channel unit only
// when a and b have the same parity and the midpoint has the opposite one.
inline void weaveWire(uint16_t* out,const uint16_t* row,int width){
  if(width<=0)return;
  auto swap=[](unsigned v){return uint16_t((v>>8)|(v<<8));};
  auto* odd=out+width*2;
  unsigned a=*row;
  *odd++=*out++=swap(a);
  for(int x=1;x<width;++x){
    const unsigned b=row[x],sum=a+b;
    const unsigned bit=(a^b)&0x0821u,mid=(sum-bit)>>1;
    const unsigned low=(a^mid)&0x0821u;
    const unsigned hi=(a+mid+low)>>1,lo=hi-(low&~bit);
    *out++=swap(hi);*out++=swap(sum-hi);
    *odd++=swap(lo);*odd++=swap(sum-lo);
    a=b;
  }
  *odd=*out=swap(a);
}

// Two complementary RGB565 quarter steps across each horizontal seam.
// Vertical guards may not carry final bloom. Avoid cross-band reads.
// Alternate rounding on physical rows, never with the frame clock.
inline void weaveRow(uint16_t* out,const uint16_t*,const uint16_t* row,
                     const uint16_t*,int width,bool odd,int){
  if(width<=0)return;
  unsigned a=row[0];
  *out++=uint16_t(a);
  auto seams=[&](auto upper){
    for(int x=1;x<width;++x){
      const unsigned b=row[x],sum=a+b;
      // Make each component even before shifting. Adjacent packed
      // channels cannot leak. Step toward b by a quarter, and give
      // the other pixel exactly the remainder of each channel.
      const unsigned bit=(a^b)&0x0821u;
      const unsigned mid=(upper?sum+bit:sum-bit)>>1;
      const unsigned low=(a^mid)&0x0821u;
      const unsigned nearA=(upper?a+mid-low:a+mid+low)>>1;
      *out++=uint16_t(nearA);
      *out++=uint16_t(sum-nearA);
      a=b;
    }
  };
  if(odd)seams(true);else seams(false);
  *out=uint16_t(a);
}
}
