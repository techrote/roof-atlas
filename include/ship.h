#pragma once
#include "atlas.h"
#include <cmath>
#include <initializer_list>

namespace atlas {
// Rebuild a single section in the Tideworks allocation. All coordinates
// are ship-local. Solid navigable shapes live here, independent of detail.
struct Ship {
  World& w;
  bool active;
  void box(int x,int y,int z,int X,int Y,int Z,Material m){
    for(int j=y;j<=Y;++j)for(int k=z;k<=Z;++k)
      for(int i=x;i<=X;++i)w.set(i,j,k,m);
  }
  void at(Use kind,int x,int y,int z,int id=0){
    if(kind==Lift){w.set(x,y-1,z,Power);w.set(x,y+3,z,Air);}
    if(w.triggerCount<24)w.triggers[w.triggerCount++]={kind,{x+.5f,float(y),z+.5f},uint8_t(id)};
  }
};
// Sculpted surfaces, fittings and cables on the solid substructure. RGBA
// textures aren't needed. Pent-up detail can be culled by distance.
using PlateFn=void(*)(void*,Vec,Vec,Vec,Vec,unsigned);
struct Trim {
  const World& w;
  bool active;
  int detail;
  void* context;
  LineFn emit;
  PlateFn plate;
  bool (*inView)(void*,Vec,float)=nullptr;
  // Only the plant copy in the handheld garden pass requests extended range.
  bool extended=false;
  bool broad=false;
  bool thicket=false;
  void (*sprig)(void*,Vec,Vec,float,unsigned)=nullptr;
  bool visible(Vec p,float radius,float maxDistance,float extra=5.f)const{
    // A zero extension marks non-plant spray that shares the same trim.
    const float reach=extended&&extra?2*(maxDistance+radius+extra):maxDistance+radius;
    return near(p,reach)&&(!inView||inView(context,p,radius));
  }
  void line(Vec a,Vec b,Ink ink,int energy=10,int width=1)const{
    if(emit)emit(context,a,b,ink,uint8_t(energy),uint8_t(width));
  }
  void quad(Vec a,Vec b,Vec c,Vec e,unsigned color)const{
    if(plate)plate(context,a,b,c,e,color);
  }
  void tri(Vec a,Vec b,Vec c,unsigned color)const{quad(a,b,c,c,color);}
  float distance2(Vec p)const {
    const float x=w.x-p.x,y=w.feet+1.43f-p.y,z=w.z-p.z;
    return x*x+y*y+z*z;
  }
  bool near(Vec p,float radius)const {
    return distance2(p)<radius*radius;
  }
};
}
