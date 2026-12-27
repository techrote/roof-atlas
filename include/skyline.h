#pragma once
#include "atlas.h"
#include <cmath>

namespace atlas::tide {
// Tideworks' distant quays are three nested perimeters around the walkable
// map. Intersect the actual perspective ray with each facade. Moving the eye
// therefore reveals gaps, changes apparent height and separates the layers.
// Nothing here writes to the depth buffer, mesh, collision or feature lists.
constexpr uint16_t dye(int r,int g,int b) {
  return uint16_t((r>>3)<<11 | (g>>2)<<5 | (b>>3));
}
constexpr uint16_t silhouette[]={dye(36,49,64),dye(69,81,96),dye(123,126,135)};
constexpr uint16_t shadow[]={dye(26,39,53),dye(56,70,86),dye(108,117,131)};
constexpr uint16_t edge[]={dye(60,74,84),dye(88,99,110),dye(141,142,144)};

// Integer coordinates in quarter-cells. Return zero for a gap in this quay.
inline uint16_t quay(int layer,int x,int y) {
  const unsigned plot=unsigned(x)>>5;
  const unsigned code=(plot+31*layer)*2654435761u;
  const unsigned key=(code>>10)^(code>>21);
  const int u=x&31;
  const int roof=layer==0?28+int(key&31):layer==1?64+int(key&127):145+int(key&127);
  const int dy=y-roof;
  if(!layer) {
    // Shipyard jib, counterweight, stay cables, pendant and red mast light.
    // The gantry spans three plots, set above the lower waterfront sheds.
    const int side=x/352;
    const int p=side==2?x-352*side-131:239-(x-352*side);
    const int h=y+(side==2?0:30);
    if(side>=2 && p>=-20 && p<=72 && h<=148) {
      const int d=std::abs(p);
      if(d<=1 && h>=145)return dye(255,102,62);
      if((d<=2 && h<=146) || (h>=124 && h<=128) ||
         (p<=-10 && h>=119 && h<=124) || (p>=-4 && p<=8 && h>=121 && h<=129) ||
         (p>=60 && p<=61 && h<=126 && h>=97) || (p>=58 && p<=63 && h>=94 && h<=97) ||
         (h>=128 && (p<0?std::abs(h+p-145)<=1:std::abs(4*(h-145)+p)<=4)))
        return shadow[0];
    }
  }
  if(dy>0) {
    if(dy>40)return 0;
    const int d=std::abs(u-15);
    if((key&128) && d<=8 && dy<=5)return silhouette[layer];
    if((key&256) && d<=1 && dy<=20)
      return layer==1 && (key&512) && dy>=18?dye(218,126,81):silhouette[layer];
    if(!layer && (key&512) && u>=3 && u<=6 && dy<32)
      return dy>=27?dye(132,76,64):shadow[0];
    return 0;
  }
  // Staggered roofline, corner returns and a few inhabited floors. Keep
  // foreground beacons much brighter than any background windows.
  if(u<3 && dy>-17)return 0;
  if(!dy || dy==-2)return edge[layer];
  if(u<7 || ((key&2048) && u>26))return shadow[layer];
  if(layer<2 && (u&3)<2 && (y&7)<2) {
    const unsigned h=((key+unsigned(y>>3)*317u+unsigned(u>>2)*117u)*426733u)>>16;
    if(!(h&7))return (h&128)?dye(205,162,108):dye(104,159,163);
  }
  if((key&4096) && (y&31)<2)return shadow[layer];
  return silhouette[layer];
}

struct Skyline {
  float x,y,z;
  explicit Skyline(Vec eye):x(eye.x-16),y(eye.y),z(eye.z-28) {}
  uint16_t sample(float dx,float dy,float dz,int dither)const {
    constexpr int radius[]={44,72,124};
    for(int i=0;i<3;i++) {
      const int r=radius[i];
      const float a=(dx<0?-r:r)-x,b=(dz<0?-r:r)-z;
      const bool eastWest=std::abs(a*dz)<std::abs(b*dx);
      const float t=eastWest?a/dx:b/dz;
      const int v=int(4*(y+dy*t));
      if(v>(i==0?148:i==1?211:292))continue;
      const int u=int(4*(eastWest?(dx>0?r-z-dz*t:3*r+z+dz*t):
                                  (dz>0?5*r+x+dx*t:7*r-x-dx*t)));
      const uint16_t ink=quay(i,u,v);
      if(ink)return ink;
    }
    // Amber haze below a cool, blue-grey cloud ceiling. A diffuse sun
    // behind the district stays fixed relative to the city, even on turns.
    const float inv=1.f/(dx*dx+dy*dy+dz*dz);
    float s=1.f-1.98f*dy*dy*inv;
    if(s<0)s=0;
    const float du=dx-.10f*dz,dv=dy-.525f*dz;
    const float rad=(du*du+dv*dv)*inv;
    if(dz>0 && rad<.0013f)return dye(255,236,178);
    float sun=1.f-8.f*rad;
    if(dz<0 || sun<0)sun=0;
    return dye(int(44+146*s+55*sun)+2*dither,int(65+96*s+30*sun)+dither,
               int(93+52*s+6*sun)+2*dither);
  }
};
}
