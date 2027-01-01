#pragma once
#include "atlas.h"
#include "sector_walk.h"
#include <algorithm>
#include <cmath>
#include <new>

namespace atlas::sector {
namespace view {
constexpr float Pi=3.14159265358979323846f;
constexpr int Band=8, MaxSpan=320;
inline int bound(int x,int lo,int hi){return std::max(lo,std::min(x,hi));}

// Multiply the three 565 channels in separate fixed point lanes.
inline uint16_t shade(uint16_t ink,unsigned gain){
  constexpr uint32_t mask=0x07e0f81fu;
  uint32_t c=uint32_t(ink);
  c=(((c|(c<<16))&mask)*gain>>5)&mask;
  return uint16_t(c|(c>>16));
}
inline uint16_t sample(const Surface& tex,const uint8_t* column,unsigned y){
  return tex.palette[(column[y>>1]>>(4*(y&1)))&15];
}
inline const uint8_t* stripe(const Surface& tex,int x){
  const unsigned u=(unsigned(x)>>tex.scaleU)&tex.maskU;
  return texels+tex.offset+(u<<(tex.shiftV-1));
}

struct Range {int16_t low,high;};
struct Hit {float depth,fraction;int index;};
struct Grate {const Wall* wall;float depth,u;int light,top,bottom;};
struct Scratch {Range span[LineCount];float depthScale[MaxSpan];};

struct Camera {
  State& state;
  const int width,height;
  uint16_t* const buffer;
  const float c,s,horizon,focal,eye;
  const unsigned phase;
  Scratch& work;
  int column=0,stride=Band;
  mutable int skyU=-1;
  float dx=0,dy=0;
  int screenX=0;

  Camera(State& player,int w,int h,uint16_t* scratch,unsigned frame,Scratch& cache)
    :state(player),width(w),height(h),buffer(scratch),
     c(std::cos(player.yaw)),s(std::sin(player.yaw)),
     horizon(h*.5f+.5f*std::max(w,h)*std::tan(player.pitch)),
     focal(.5f*std::max(w,h)),eye(player.z+41.f),phase(frame),work(cache){
    const float middle=.5f*width;
    for(int i=0;i<LineCount;++i){
      const auto& line=lines[i];
      const float x=line.x1-state.x,y=line.y1-state.y;
      const float X=line.x2-state.x,Y=line.y2-state.y;
      const float l=x*c+y*s,r=X*c+Y*s;
      Range extent{0,0};
      // A player standing exactly on a portal sees its opening on
      // every outward ray. Dividing the two endpoints would collapse
      // such a portal to a single column.
      if(x*X+y*Y<=0.f&&std::abs(x*Y-y*X)<.002f)extent.high=int16_t(width);
      else if(l>0||r>0){
        float left=x*s-y*c,right=X*s-Y*c;
        // Only a front endpoint projects directly. For a boundary across
        // the eye plane, the determinant determines which screen edge.
        const float a=l<=0?(left*r<right*l?-1.f:float(width)):middle+focal*left/l;
        const float b=r<=0?(right*l<left*r?-1.f:float(width)):middle+focal*right/r;
        auto clamp=[&](float p){return int16_t(std::max(0.f,std::min(float(width),p)));};
        extent.low=clamp(std::min(a,b)-1.f);
        extent.high=clamp(std::max(a,b)+2.f);
      }
      work.span[i]=extent;
    }
    for(int y=0;y<h;++y){
      const float delta=y+.5f-horizon;
      work.depthScale[y]=std::abs(delta)<.0001f?0.f:focal/delta;
    }
  }

  Hit next(int id,float near,int last,int x)const{
    const auto& sector=sectors[id];
    Hit hit{1000000.f,0,-1};
    for(int i=sector.first;i<sector.first+sector.count;i++){
      const int ref=edges[i],index=ref<0?~ref:ref;
      if(index==last||x<work.span[index].low||x>=work.span[index].high)continue;
      const auto& line=lines[index];
      const float ex=line.x2-line.x1,ey=line.y2-line.y1;
      const float det=ex*dy-ey*dx;
      if(ref<0?det>=0:det<=0)continue;
      const float ax=line.x1-state.x,ay=line.y1-state.y;
      const float u=dx*ay-dy*ax;
      if(ref<0?(u>.0001f||u<det-.0001f):(u<-.0001f||u>det+.0001f))continue;
      const float inv=1.f/det;
      const float t=(ex*ay-ey*ax)*inv;
      if(t<near||t>=hit.depth)continue;
      hit={std::max(.001f,t),u*inv,index};
    }
    return hit;
  }

  void sky(int first,int end)const{
    if(skyU<0){
      const float off=(screenX+.5f-.5f*width)/focal;
      skyU=int(2048+(Pi-state.yaw+std::atan(off))*(512.f/Pi));
    }
    const auto& tex=surfaces[Sky];
    const uint8_t* data=stripe(tex,skyU);
    const float step=(tex.maskV+1)*.98f/focal;
    float v=(tex.maskV+1)*.77f+(first+.5f-horizon)*step;
    auto* dst=buffer+column+first*stride;
    for(int y=first;y<end;y++,v+=step,dst+=stride)
      *dst=sample(tex,data,bound(int(v),0,tex.maskV));
  }
  void plane(int mat,int first,int end,float heightZ,int light)const{
    if(end<=first)return;
    if(mat==Sky){sky(first,end);return;}
    if(surfaces[mat].frames)mat+=phase%surfaces[mat].frames;
    const auto& tex=surfaces[mat];
    const float delta=eye-heightZ;
    auto* dst=buffer+column+first*stride;
    for(int y=first;y<end;y++,dst+=stride){
      const float depth=std::min(32760.f,std::max(0.f,delta*work.depthScale[y]));
      const int x=int(state.x+depth*dx+32768.f),v=int(32768.f-state.y-depth*dy);
      const auto* data=stripe(tex,x);
      const unsigned row=(unsigned(v)>>tex.scaleU)&tex.maskV;
      *dst=shade(sample(tex,data,row),bound(light-int(depth*.014f),6,32));
    }
  }
  void wall(const Wall& w,int index,float depth,float u,int light,int first,int end,bool mask=false)const{
    if(first>=end)return;
    const auto& tex=surfaces[w.alt!=w.tex&&index>=0&&state.switched(index)?w.alt:w.tex];
    float ref=w.ref;
    if(w.follow>=0)ref+=state.ceils[w.follow]-sectors[w.follow].ceil;
    if(w.floorFollow>=0)ref+=state.floors[w.floorFollow]-sectors[w.floorFollow].floor;
    const float dv=tex.vertical*depth/focal;
    const float top=(ref-eye)*tex.vertical+(first+.5f-horizon)*dv;
    const auto* data=stripe(tex,int(32768.f+u+w.u));
    int v=int(top*4096),step=int(dv*4096);
    const int gain=bound(light-int(depth*.014f),6,32);
    auto* dst=buffer+column+first*stride;
    for(int y=first;y<end;y++,v+=step,dst+=stride){
      unsigned row=unsigned(v)>>12;
      if(mask&&row>tex.maskV)continue;
      const auto ink=sample(tex,data,row&tex.maskV);
      if(!mask||ink)*dst=shade(ink,gain);
    }
  }

  void trace(int x){
    const float off=(x+.5f-.5f*width)/focal;
    dx=c+off*s;dy=s-off*c;
    screenX=x;skyU=-1;
    int top=0,bottom=height,previous=-1,id=state.sector;
    float near=0;
    int pending=0;
    Grate grates[4];
    for(int n=0;top<bottom&&n<32;++n){
      const auto hit=next(id,near,previous,x);
      if(hit.index<0)break;
      const auto& line=lines[hit.index];
      const auto& room=sectors[id];
      const float inv=focal/hit.depth;
      auto project=[&](float z){return int(horizon+(eye-z)*inv+.5f);};
      const int h=bound(project(state.ceils[id]),top,bottom);
      const int b=bound(project(state.floors[id]),h,bottom);
      const int ambient=std::min(32,10+(room.light>>3));
      plane(room.top,top,h,state.ceils[id],ambient-3);
      plane(room.flat,b,bottom,state.floors[id],ambient);
      top=h;bottom=b;
      if(top>=bottom)break;
      const int nextId=line.front==id?line.back:line.front;
      const int light=ambient+(line.x1==line.x2?-2:1);
      const float u=line.length*(line.front==id?hit.fraction:1-hit.fraction);
      const Wall* face[3]{};
      for(int j=line.first;j<line.first+line.count;j++)
        if(walls[j].sector==id)face[walls[j].part]=&walls[j];
      if(nextId<0){
        if(face[0])wall(*face[0],hit.index,hit.depth,u,light,top,bottom);
        else sky(top,bottom);
        top=bottom;
        break;
      }
      const int upper=bound(project(state.ceils[nextId]),top,bottom);
      const int lower=bound(project(state.floors[nextId]),upper,bottom);
      if(top<upper){
        if(face[1])wall(*face[1],hit.index,hit.depth,u,light,top,upper);
        else sky(top,upper);
      }
      if(lower<bottom){
        if(face[2])wall(*face[2],hit.index,hit.depth,u,light,lower,bottom);
        else plane(room.flat,lower,bottom,state.floors[id],ambient);
      }
      // Masked midtextures let the ray pass through the grille. Composite
      // only their opaque palette entries on the way back to the camera.
      if(face[0]&&pending<4)grates[pending++]={face[0],hit.depth,u,light,upper,lower};
      top=upper;bottom=lower;
      near=hit.depth;previous=hit.index;id=nextId;
    }
    if(top<bottom)sky(top,bottom);
    while(pending){
      const auto& g=grates[--pending];
      wall(*g.wall,-1,g.depth,g.u,g.light,g.top,g.bottom,true);
    }
  }
};
} // namespace view

// This sink receives a screen x, column count and row-major rectangle
// covering the full height. The caller transfers it before the next band.
inline void render(State& state,int width,int height,Sink sink,void* ctx,uint16_t* scratch,unsigned tick=0){
  using namespace view;
  if(!sink||!scratch||width<1||height<1||width>MaxSpan||height>MaxSpan)return;
  static_assert(Band*MaxSpan*2+sizeof(Scratch)+4<=8960*2);
  const auto ptr=reinterpret_cast<uintptr_t>(scratch+Band*MaxSpan);
  auto* cache=new(reinterpret_cast<void*>((ptr+3u)&~uintptr_t(3))) Scratch;
  Camera camera(state,width,height,scratch,tick/14,*cache);
  for(int base=0;base<width;base+=Band){
    camera.stride=std::min(Band,width-base);
    for(camera.column=0;camera.column<camera.stride;++camera.column)camera.trace(base+camera.column);
    sink(ctx,base,camera.stride,scratch);
  }
  cache->~Scratch();
}
} // namespace atlas::sector
