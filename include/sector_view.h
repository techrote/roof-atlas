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
// Keep exact accepted edges in source order. A batch covers eight rays,
// including the final partial batch in portrait. All caches die with the
// camera, so a change of pitch, door state or active level can't leak.
struct Batch {int16_t band,count;};
struct Tone {int id;uint16_t ink[16];};
struct PlaneRow {float delta,depth;int16_t light,gain;};
struct Scratch {
  Range span[LineCount];
  float depthScale[MaxSpan];
  Batch batch[SectorCount];
  int16_t refs[sizeof(edges)/sizeof(edges[0])];
  Tone tones[32];
  PlaneRow plane[MaxSpan];
};

struct Camera {
  State& state;
  const int width,height;
  uint16_t* const buffer;
  const float c,s,horizon,focal,eye;
  const unsigned phase;
  Scratch& work;
  const unsigned fast;
  // Preserve the sector's original 0..255 brightness. The culverts
  // extinguish at distance. The 128 transition band fades more slowly.
  // In the old lighting path keep the original attenuation and floor.
  int ambientOf(int id)const{
    const int raw=sectors[id].light;
    if(fast&16)return std::min(32,10+(raw>>3));
    return std::min(32,(raw+4)>>3)+((raw<=112?2:raw<=128?1:0)<<8);
  }
  int gainAt(int light,float depth,int oldFog)const{
    if(fast&16)return bound(light-oldFog,6,32);
    const int level=(light+16)&255;
    const int fog=(light+16)>>8;
    const int loss=fog?int(std::max(0.f,depth-72.f)*(.0125f*fog)):int(depth*.005f);
    return bound(level-16-loss,0,32);
  }
#if defined(ATLAS_SECTOR_PROPS)
  // Project once per object. A ray only sees the objects in the sectors
  // it actually visits, between the entry and exit depths for that ray.
  struct Picture {
    const Sprite* frame;
    float depth,left,top,step;
    int16_t next,gain;
  };
  static_assert(PropCount<=112,"Local scene art exceeds the panel stack budget");
  Picture picture[PropCount];
  int16_t head[SectorCount];
  struct Slice {int16_t index,u,first,end;};
  void prepareProps(){
    std::fill_n(head,SectorCount,int16_t(-1));
    if(fast&8)return;
    for(int i=0;i<PropCount;++i){
      const auto& obj=props[i];
      const float rx=obj.x-state.x,ry=obj.y-state.y;
      const float depth=rx*c+ry*s;
      if(depth<5||state.absent(i))continue;
      const auto& frame=sprites[obj.first+(phase+i)%obj.count];
      const float zoom=focal/depth;
      const float left=width*.5f+zoom*(rx*s-ry*c-frame.left);
      if(left>width||left+zoom*frame.w<0)continue;
      const float top=horizon+zoom*(eye-state.floors[obj.sector]-std::max(frame.top,frame.h));
      if(top>height||top+zoom*frame.h<0)continue;
      const int light=gainAt(ambientOf(obj.sector),depth,int(depth*.014f));
      const int gain=(obj.flags&9)?32:(obj.flags&2)?std::max(16,light):light;
      auto* link=&head[obj.sector];
      while(*link>=0&&picture[*link].depth<depth)link=&picture[*link].next;
      picture[i]={&frame,depth,left,top,1.f/zoom,*link,int16_t(gain)};
      *link=int16_t(i);
    }
  }
  void paintProp(const Slice& part)const{
    const auto& img=picture[part.index];
    const auto& f=*img.frame;
    const auto* src=spritePixels+f.offset+part.u*f.h;
    const int start=std::max(int(part.first),int(img.top));
    const int end=std::min(int(part.end),int(img.top+f.h/img.step)+1);
    float v=(start+.5f-img.top)*img.step;
    for(int y=start;y<end;++y,v+=img.step){
      if(v<0||v>=f.h)continue;
      const unsigned code=src[int(v)];
      if(code)buffer[y*stride+column]=shade(spritePalette[code],img.gain);
    }
  }
#endif
  int column=0,stride=Band;
  mutable int skyU=-1;
  float dx=0,dy=0;
  int screenX=0;

  Camera(State& player,int w,int h,uint16_t* scratch,unsigned frame,Scratch& cache,unsigned mode)
    :state(player),width(w),height(h),buffer(scratch),
     c(std::cos(player.yaw)),s(std::sin(player.yaw)),
     horizon(h*.5f+.5f*std::max(w,h)*std::tan(player.pitch)),
     focal(.5f*std::max(w,h)),eye(player.z+41.f),phase(frame),work(cache),fast(mode){
    if(fast&1)for(auto& b:work.batch)b.band=-1;
    if(fast&2)for(auto& t:work.tones)t.id=-1;
    if(fast&4)for(auto& r:work.plane)r.delta=1e9f;
#if defined(ATLAS_SECTOR_PROPS)
    prepareProps();
#endif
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
    const int16_t* list=edges+sector.first;
    int n=sector.count;
    if((fast&1)&&n>6){
      const int start=x-column;
      auto& b=work.batch[id];
      auto* filtered=work.refs+sector.first;
      if(b.band!=start){
        int count=0;
        for(int i=0;i<n;++i){
          const int ref=list[i];
          const Range span=work.span[ref<0?~ref:ref];
          if(span.low<start+stride&&span.high>start)filtered[count++]=int16_t(ref);
        }
        b={int16_t(start),int16_t(count)};
      }
      n=b.count;list=filtered;
    }
    for(int i=0;i<n;i++){
      const int ref=list[i],index=ref<0?~ref:ref;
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
      float depth;
      int gain;
      if(fast&4){
        auto& row=work.plane[y];
        // Equal floor heights can belong to sectors with different light
        // and extinction. Cache both inputs to keep the boundary exact.
        if(row.delta!=delta||row.light!=light){
          const float d=std::min(32760.f,std::max(0.f,delta*work.depthScale[y]));
          row={delta,d,int16_t(light),int16_t(gainAt(light,d,int(d*.014f)))};
        }
        depth=row.depth;gain=row.gain;
      }else{
        depth=std::min(32760.f,std::max(0.f,delta*work.depthScale[y]));
        gain=gainAt(light,depth,int(depth*.014f));
      }
      const int x=int(state.x+depth*dx+32768.f),v=int(32768.f-state.y-depth*dy);
      const auto* data=stripe(tex,x);
      const unsigned row=(unsigned(v)>>tex.scaleU)&tex.maskV;
      *dst=shade(sample(tex,data,row),gain);
    }
  }
  void wall(const Wall& w,int index,float depth,float u,int light,int first,int end,bool mask=false)const{
    if(first>=end)return;
    const int mat=w.alt!=w.tex&&index>=0&&state.switched(index)?w.alt:w.tex;
    const auto& tex=surfaces[mat];
    float ref=w.ref;
    if(w.follow>=0)ref+=state.ceils[w.follow]-sectors[w.follow].ceil;
    if(w.floorFollow>=0)ref+=state.floors[w.floorFollow]-sectors[w.floorFollow].floor;
    const float dv=tex.vertical*depth/focal;
    const float top=(ref-eye)*tex.vertical+(first+.5f-horizon)*dv;
    const auto* data=stripe(tex,int(32768.f+u+w.u));
    int v=int(top*4096),step=int(dv*4096);
    const int gain=w.alt!=w.tex?32:gainAt(light,depth,int(depth*.014f));
    auto* dst=buffer+column+first*stride;
    // Wall gain is constant for the whole column. Never reuse an
    // opaque palette for a grille, where zero is a transparency key.
    // In black fog a column can reach gain zero. It has no palette
    // slot (the cache indexes gains 1..32). A grate still needs its mask.
    if(!gain&&!mask){
      for(int y=first;y<end;y++,dst+=stride)*dst=0;
      return;
    }
    if((fast&2)&&!mask&&end-first>=12){
      const int id=(mat<<5)|(gain-1);
      auto& tone=work.tones[(mat*11+gain)&31];
      if(tone.id!=id){
        tone.id=id;
        for(int i=0;i<16;i++)tone.ink[i]=shade(tex.palette[i],gain);
      }
      for(int y=first;y<end;y++,v+=step,dst+=stride){
        const unsigned row=(unsigned(v)>>12)&tex.maskV;
        *dst=tone.ink[(data[row>>1]>>(4*(row&1)))&15];
      }
      return;
    }
    for(int y=first;y<end;y++,v+=step,dst+=stride){
      unsigned row=unsigned(v)>>12;
      if(mask&&row>tex.maskV)continue;
      const auto ink=sample(tex,data,row&tex.maskV);
      if(!mask||ink)*dst=shade(ink,gain);
    }
  }

#if defined(ATLAS_HAS_KEY_DATA) && !defined(ATLAS_SECTOR_PROPS)
  struct Token {float depth;int u,top,bottom,which;};
  void drawKey(const Token& t)const{
    const auto& k=keys[t.which];
    const float f=focal/t.depth;
    const float center=horizon+(eye-state.floors[k.sector]-14.f)*f;
    const int top=std::max(t.top,int(center-8*f)),end=std::min(t.bottom,int(center+8*f)+1);
    const uint16_t tint=k.type==13?0xf902:0x23bf;
    for(int y=top;y<end;++y){
      const int v=int((y+.5f-center)/f+8);
      if(v<0||v>15||(v<2&&t.u>12))continue;
      const bool trim=v==0||v==15||!t.u||t.u==13;
      const bool stripe=(v==4||v==5)||(v>9&&v<13&&t.u>2&&t.u<6);
      buffer[y*stride+column]=trim?0x1082:stripe?0xfffd:tint;
    }
  }
#endif
  void trace(int x){
    const float off=(x+.5f-.5f*width)/focal;
    dx=c+off*s;dy=s-off*c;
    screenX=x;skyU=-1;
    int top=0,bottom=height,previous=-1,id=state.sector;
    float near=0;
    int pending=0;
    Grate grates[4];
#if defined(ATLAS_SECTOR_PROPS)
    Slice slices[PropCount];
    int visible=0;
#elif defined(ATLAS_HAS_KEY_DATA)
    Token token{1e9f,0,0,0,-1};
#endif
    for(int n=0;top<bottom&&n<32;++n){
      const auto hit=next(id,near,previous,x);
      if(hit.index<0)break;
#if defined(ATLAS_SECTOR_PROPS)
      for(int i=head[id];i>=0;i=picture[i].next){
        const auto& img=picture[i];
        if(img.depth<near||img.depth>=hit.depth)continue;
        const float u=(x+.5f-img.left)*img.step;
        if(u>=0&&u<img.frame->w&&visible<PropCount)
          slices[visible++]={int16_t(i),int16_t(u),int16_t(top),int16_t(bottom)};
      }
#elif defined(ATLAS_HAS_KEY_DATA)
      // Only draw a token if the ray reaches its sector and traverses
      // the token plane before hitting the next boundary.
      for(int i=0;i<KeyCount;++i){
        const auto& k=keys[i];
        if(k.sector!=id||state.picked(i))continue;
        const float rx=k.x-state.x,ry=k.y-state.y;
        const float d=rx*c+ry*s;
        if(d<=1||d<near||d>=hit.depth||d>=token.depth)continue;
        const float u=d*off-(rx*s-ry*c)+7.f;
        if(u>=0&&u<14)token={d,int(u),top,bottom,i};
      }
#endif
      const auto& line=lines[hit.index];
      const auto& room=sectors[id];
      const float inv=focal/hit.depth;
      auto project=[&](float z){return int(horizon+(eye-z)*inv+.5f);};
      const int h=bound(project(state.ceils[id]),top,bottom);
      const int b=bound(project(state.floors[id]),h,bottom);
      const int ambient=ambientOf(id);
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
#if defined(ATLAS_SECTOR_PROPS)
      while(visible&&picture[slices[visible-1].index].depth>g.depth)
        paintProp(slices[--visible]);
#elif defined(ATLAS_HAS_KEY_DATA)
      if(token.which>=0&&token.depth>g.depth){drawKey(token);token.which=-1;}
#endif
      wall(*g.wall,-1,g.depth,g.u,g.light,g.top,g.bottom,true);
    }
#if defined(ATLAS_SECTOR_PROPS)
    while(visible)paintProp(slices[--visible]);
#elif defined(ATLAS_HAS_KEY_DATA)
    if(token.which>=0)drawKey(token);
#endif
  }
};
} // namespace view

// This sink receives a screen x, column count and row-major rectangle
// covering the full height. The caller transfers it before the next band.
inline void render(State& state,int width,int height,Sink sink,void* ctx,uint16_t* scratch,unsigned tick=0,unsigned mode=7){
  using namespace view;
  if(!sink||!scratch||width<1||height<1||width>MaxSpan||height>MaxSpan)return;
  static_assert(Band*MaxSpan*2+sizeof(Scratch)+4<=8960*2);
  const auto ptr=reinterpret_cast<uintptr_t>(scratch+Band*MaxSpan);
  auto* cache=new(reinterpret_cast<void*>((ptr+3u)&~uintptr_t(3))) Scratch;
  Camera camera(state,width,height,scratch,tick/14,*cache,mode);
  for(int base=0;base<width;base+=Band){
    camera.stride=std::min(Band,width-base);
    for(camera.column=0;camera.column<camera.stride;++camera.column)camera.trace(base+camera.column);
#if defined(ATLAS_SECTOR_PROPS)
    // Composite collected cards using the original transparent patch
    // directly into its DMA strip. No extra transfers or opaque HUD bar.
    if(state.keysMask&&base<44)for(const auto& prop:props){
      if(!(prop.flags&1)||!(state.keysMask&(prop.type==13?1:2)))continue;
      const auto& frame=sprites[prop.first];
      const int left=prop.type==13?5:24;
      for(int j=0;j<camera.stride;++j){
        const int x=base+j-left;
        if(x<0||x>=frame.w)continue;
        for(int y=0;y<frame.h&&y+4<height;++y){
          const auto code=spritePixels[frame.offset+x*frame.h+y];
          if(code)scratch[(y+4)*camera.stride+j]=spritePalette[code];
        }
      }
    }
#endif
    sink(ctx,base,camera.stride,scratch);
  }
  cache->~Scratch();
}
} // namespace atlas::sector
