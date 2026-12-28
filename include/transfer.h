#pragma once
#include <cstdint>
#include <cstring>

namespace atlas {
// src starts at logical row y/div. Expand directly to panel byte order in
// the DMA buffer, restarting on the same logical row if a strip splits it.
inline void expandWire(uint16_t* dst,int width,int y,int rows,const uint16_t* src,int div){
  auto swap=[](uint16_t c){return uint16_t((c<<8)|(c>>8));};
  int copies=div-y%div;
  while(rows>0){
    if(div==2){
      for(int x=0;x<width;x+=2)dst[x]=dst[x+1]=swap(*src++);
    }else{
      int x=0;
      for(;x+2<width;x+=3)dst[x]=dst[x+1]=dst[x+2]=swap(*src++);
      if(x<width){
        const auto tail=swap(*src++); // 107 logical pixels cover 320 columns
        for(;x<width;++x)dst[x]=tail;
      }
    }
    if(copies>rows)copies=rows;
    for(int k=1;k<copies;++k)std::memcpy(dst+width*k,dst,width*sizeof(uint16_t));
    rows-=copies;
    dst+=width*copies;
    copies=div;
  }
}
}
