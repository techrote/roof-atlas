#pragma once
#include "sampling/edge.h"
#include "sampling/weave.h"
#include "sampling/stagger.h"
#include "sampling/contour.h"
#include "sampling/current.h"
#include "sampling/ripple.h"
#include <cstring>

namespace atlas {
// One instance per panel. Feed a complete Half frame, in order, starting
// at y=0. Coordinates and dimensions are physical. src begins at y/2 in
// the finished, post-bloom scene. Only carry[] survives a strip boundary.
struct HalfStream {
  RippleMask wet;
  alignas(4) uint16_t carry[320]; // previous two 160-wide source rows at most
  alignas(4) uint16_t pair[640];  // two reconstructed host-order panel rows

  // emit(panelY, pair, sourceRow) runs synchronously. Apply any temporal
  // correction before the HUD, then stage both output rows for transfer.
  template<class Emit>
  void push(int y,int rows,const uint16_t* src,int width,int height,
            int mode,int flip,Emit emit){
    const int w=width/2,first=y&~1,end=(y+rows)&~1;
    if(first==end)return; // wait for the second half of a split sample
    const bool vertical=mode==1||(mode>=3&&mode<=6);
    auto draw=[&](int py,const uint16_t* up,const uint16_t* row,const uint16_t* down){
      if(mode==1){
        edgeRow(pair,up,row,down,w,false);
        edgeRow(pair+width,up,row,down,w,true);
      }else if(mode==2){
        weaveRow(pair,up,row,down,w,false,py);
        weaveRow(pair+width,up,row,down,w,true,py+1);
      }else if(mode==5){
        contourRow(pair,up,row,down,w,py);
        contourRow(pair+width,up,row,down,w,py+1);
      }else if(mode==6){
        currentRow(pair,up,row,down,w,py,flip);
        currentRow(pair+width,up,row,down,w,py+1,flip);
      }else if(mode==7){
        wet.draw(pair,row,w,py/2,flip);
      }else if(mode>=3){
        staggerRow(pair,up,row,down,w,py,height,flip);
        staggerRow(pair+width,up,row,down,w,py+1,height,flip);
      }else{
        for(int x=0;x<w;++x)pair[2*x]=pair[2*x+1]=row[x];
        std::memcpy(pair+width,pair,width*sizeof(uint16_t));
      }
      emit(py,pair,row);
    };
    // Use the next strip's first real sample, never an unlit guard row.
    // The last panel edge clamps here too, so no explicit flush is needed.
    if(vertical&&first)draw(first-2,carry,carry+w,src);
    for(int py=first;py<end;py+=2,src+=w){
      const auto* up=py>first?src-w:first?carry+w:src;
      if(vertical&&py+2==end&&end<height){
        std::memcpy(carry,up,w*sizeof(uint16_t));
        std::memcpy(carry+w,src,w*sizeof(uint16_t));
        break;
      }
      draw(py,up,src,py+2<end?src+w:src);
    }
  }
};
}
