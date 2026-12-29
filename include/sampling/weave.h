#pragma once
#include <cstdint>
namespace atlas {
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
