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

inline void directWire(uint16_t* dst,int width,int y,int rows,const uint16_t* src,int div){
  // The classic panel has even width and an aligned DMA source. Convert
  // a pair of RGB565 words once, then store complete repeated rows.
  if((uintptr_t(dst)&3u)||(width!=320&&width!=240)||(div==2&&((y|rows)&1))){
    expandWire(dst,width,y,rows,src,div);return;
  }
  // AB becomes BABA. Each aligned 32-bit store writes two panel pixels.
  auto twice=[](uint32_t v){return (v<<8)|(v>>8)|(v<<24);};
  auto put=[](uint16_t* p,uint32_t pair){
#if defined(__GNUC__) || defined(__clang__)
    p=static_cast<uint16_t*>(__builtin_assume_aligned(p,4));
#endif
    std::memcpy(p,&pair,4);
  };
  if(div==2){
    for(int row=0;row<rows;row+=2,dst+=2*width){
      const int pairs=width/4;
      for(int i=0;i<pairs;++i){
        const int x=i*4;
        const uint32_t left=twice(src[i*2]),right=twice(src[i*2+1]);
        put(dst+x,left);put(dst+x+2,right);
        put(dst+x+width,left);put(dst+x+width+2,right);
      }
      src+=width/2;
    }
    return;
  }
  int copies=3-y%3;
  while(rows>0){
    if(copies>rows)copies=rows;
    const int pairs=width/6;
    for(int p=0;p<pairs;++p,src+=2){
      const uint32_t left=twice(src[0]),right=twice(src[1]);
      put(dst+p*6,left);
      put(dst+p*6+2,(left>>16)|(right<<16));
      put(dst+p*6+4,right);
    }
    if(width%6){
      put(dst+pairs*6,twice(*src++)); // 320 columns crop the last triplet to two
    }
    for(int k=1;k<copies;++k)std::memcpy(dst+width*k,dst,width*sizeof(uint16_t));
    rows-=copies;
    dst+=width*copies;
    copies=3;
  }
}
}
