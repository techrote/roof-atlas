// A single bounded renderer shared by the desktop, browser and classic ESP32.
// Greedy exterior faces carry both visibility and the visible architectural lines.
#include "atlas.h"
#include "blackwater.h"
#include "cave_garden.h"
#include "skyline.h"
// The full procedural garden exceeds the ESP32 instruction cache.
// Keep its generator functions compact. The rasterizer below stays at O2.
#if defined(ARDUINO) && defined(__XTENSA__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
#include "choir.h"
#if defined(ARDUINO) && defined(__XTENSA__)
#pragma GCC pop_options
#endif
#include "textures.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>
#if defined(ATLAS_HANDHELD)
#include "strip_worker.h"
#include "sampling/ripple.h"
#include "plant_tiles.h"
#if defined(ARDUINO)
#include <esp32-hal.h>
#else
#include <chrono>
#endif
#endif

// Preserve the board's flash cache for geometry and material tables.
// The leaf projection and lighting loops run on both cores.
#if defined(ATLAS_HANDHELD) && defined(ARDUINO)
#define ATLAS_HOT IRAM_ATTR
#define ATLAS_INLINE inline __attribute__((always_inline))
#else
#define ATLAS_HOT
#define ATLAS_INLINE inline
#endif

namespace atlas {
namespace {
// Native strips span 24 rows + four bloom guards. The half-resolution
// pass spans 28+4, but is only 160 pixels wide. Reuse glow as the greedy
// mask before rasterization. This buys 1024 faces at the same RAM budget.
constexpr int Band=28, MaxFaces=3328, MaxLines=1450, Span=320;
static_assert(Band*Span>=32*160 && Band*Span>=32*56,"Strip and greedy mask capacity");
constexpr float Near=.16f, Scale=10000.f;
// Two axis bits plus a plane in [0,56] free one byte for a strip range.
// A 320-row view needs at most 14 strips. 0xf0 means invisible this frame.
struct Face { uint8_t planeAxis,u,v,w,h,mat,bands; };
static_assert(sizeof(Face)==7 && (Span+23)/24 < 15, "Face cache budget");
struct Line { int16_t x,y,X,Y; uint16_t q,Q; uint8_t ink,energy,width; };
struct Memory {
#if defined(ATLAS_HANDHELD)
  // Only the working rows move. Fixed tails hold projections, facet
  // indices and bloom guards at the same addresses for the whole draw.
  alignas(4) uint16_t depthBase[Band*Span],colorBase[Band*Span],out[8*Span];
  alignas(4) uint8_t glowBase[Band*Span];
  uint16_t *depth=depthBase,*color=colorBase;
  uint8_t* glow=glowBase;
#else
  uint16_t depth[Band*Span],color[Band*Span],out[8*Span];
  uint8_t glow[Band*Span];
#endif
  Face faces[MaxFaces];
#if defined(ATLAS_HANDHELD)
  // Keep line records in words so the unused tail can hold the next
  // strip's face IDs, with no aliasing between a Line and a uint16_t.
  static_assert(sizeof(Line)%sizeof(uint16_t)==0);
  static constexpr int LineWords=sizeof(Line)/sizeof(uint16_t);
  uint16_t lines[MaxLines*LineWords];
  uint32_t liveGlow[32],savedGlow[4];
  // Two columns per bit. Four rows carry across the band boundary.
  uint32_t glowPairs[24][5];
  void putLine(int i,const Line& line){std::memcpy(lines+i*LineWords,&line,sizeof line);}
  Line getLine(int i)const{
    Line line;
    std::memcpy(&line,lines+i*LineWords,sizeof line);
    return line;
  }
#else
  Line lines[MaxLines];
  void putLine(int i,const Line& line){lines[i]=line;}
  const Line& getLine(int i)const{return lines[i];}
#endif
  uint16_t lut[12][3][16];
  const World* owner=nullptr;
  uint32_t version=0; int faceCount=0;
  bool complete=false;
#if defined(ATLAS_HANDHELD)
  // One inferred horizontal separator, with isolated one-cell shafts.
  // The surface material's unused high bits classify the two sectors.
  struct Deck {
    static constexpr uint8_t Below=32,Above=64;
    struct Hole {uint8_t x,z;};
    int y=0,n=0;
    Hole holes[8];
    void find(const World& w){
      y=0;
      if(!w.city)return;
      for(int row=1;row+1<w.extent(1);row++){
        n=0;
        bool valid=true;
        for(int z=0;valid&&z<w.extent(2);z++)for(int x=0;x<w.extent(0);x++){
          if(w.cell(x,row,z)!=Air)continue;
          if(n>=8){valid=false;break;}
          for(int i=0;i<n;i++)if(std::abs(holes[i].x-x)<=1&&std::abs(holes[i].z-z)<=1)
            valid=false;
          if(!valid)break;
          holes[n++]={uint8_t(x),uint8_t(z)};
        }
        if(valid){y=row;break;}
      }
    }
    void mark(Face& g)const{
      const int axis=g.planeAxis>>6;
      const int bottom=axis==0?g.u:axis==1?g.planeAxis&63:g.v;
      const int top=bottom+(axis==0?g.w:axis==1?0:g.h);
      if(top<=y)g.mat|=Below;
      if(bottom>=y+1)g.mat|=Above;
    }
    unsigned hidden(Vec eye)const{
      if(!y)return 0;
      const float gap=std::max(y-eye.y,eye.y-(y+1));
      if(gap<.5f)return 0;
      // A ray crossing the full unit thickness inside one shaft moves
      // by at most one cell per axis. Expand its projected eye box with
      // a guard margin. Never reject when inside or near an aperture.
      for(int i=0;i<n;i++)
        if(std::abs(eye.x-holes[i].x-.5f)<=gap+.75f&&
           std::abs(eye.z-holes[i].z-.5f)<=gap+.75f)return 0;
      return eye.y>y?Below:Above;
    }
  } deck;
  Vec previous{};
  float yaw=0,pitch=0;
  int width=0,divisor=0;
  uint8_t style=0,pack=0,faceMode=0,stripStep=0;
  bool resident=false;
#endif
};
#if defined(ATLAS_HANDHELD)
// The standard depth and plant tables stay in flash. Native can borrow
// the middle of a large panel band for the duration of its run.
struct Distances {
  float values[4096]{};
  constexpr Distances(){
    for(int i=1;i<4096;i++)values[i]=Scale/i;
  }
};
constexpr Distances distanceTable;
} // anonymous namespace
struct NativeTables {
  Distances ranges;
  botany::Raster plants;
};
const botany::Raster* prepareWeavePlants(void* storage){
  static_assert(sizeof(botany::Raster)<=App::PlantWords*sizeof(uint16_t));
  if(!storage||(uintptr_t(storage)&3u))return nullptr;
  return new(storage) botany::Raster(botany::raster);
}
const NativeTables* prepareNativeTables(void* storage){
  static_assert(sizeof(NativeTables)<=App::TableWords*sizeof(uint16_t));
  static_assert(alignof(NativeTables)<=4);
  if(!storage||(uintptr_t(storage)&3u))return nullptr;
  return new(storage) NativeTables{distanceTable,botany::raster};
}
namespace {
StripWorker* crew=nullptr;
// Optional, short-lived hull scratch. No colour, glow,
// texture or framebuffer copy. IDs only matter where depth is nonzero.
struct NextStrip {
  static constexpr int Capacity=App::DepthWords;
  uint16_t depth[Capacity];
};
// Consecutive mips share one world-space UV. Shift both coordinates
// once for the finer sample, then halve them for its neighbour.
inline int relief(const uint8_t* tile,int u,int v,int repeat,int contrast,int step){
  constexpr int start[]={0,1024,1280,1344};
  const int level=step>>3,width=5-level,shift=repeat+level;
  const unsigned mask=31u>>level;
  const unsigned x=(unsigned(u)>>shift)&mask,y=(unsigned(v)>>shift)&mask;
  const int a=skin::nibble(tile,start[level]+(y<<width)+x);
  const int b=level==3?8:skin::nibble(tile,start[level+1]+((y>>1)<<(width-1))+(x>>1));
  const int value=((a-8)*8+(step&7)*(b-a))*contrast;
  return ((value+8*64+32-(value<0))>>6)-8;
}
inline int nearRelief(const uint8_t* tile,int u,int v,int repeat,int contrast){
  const unsigned x=(unsigned(u)>>repeat)&31,y=(unsigned(v)>>repeat)&31;
  const int value=(skin::nibble(tile,(y<<5)+x)-8)*contrast;
  return ((value+8*8+4-(value<0))>>3)-8;
}
// Quantized blend for the eight fractional steps of a two-mip sample.
struct OxideBlend {
  static constexpr int slot(int mat){return mat<5?mat-1:mat-3;}
  static constexpr int offset[]={0,1024,1280,1344};
  int8_t bias[8][256]{};
  constexpr OxideBlend(){
    if constexpr(skin::Oxide>=0){
      for(int mix=0;mix<8;mix++)for(int pair=0;pair<256;pair++){
        const int a=pair>>4,b=pair&15;
        const int value=(a-8)*8+mix*(b-a);
        bias[mix][pair]=int8_t(((value+68-(value<0))>>3)-8);
      }
    }
  }
};
#if defined(ARDUINO)
static DRAM_ATTR const OxideBlend blend{};
#else
constexpr OxideBlend blend;
#endif

uint32_t ATLAS_HOT clockUs(){
#if defined(ARDUINO)
  return micros();
#else
  using namespace std::chrono;
  return uint32_t(duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count());
#endif
}
#endif
Memory* mem=nullptr;
constexpr int cap(int n,int a,int b){return n<a?a:n>b?b:n;}
constexpr uint16_t rgb(int r,int g,int b){return uint16_t((cap(r,0,255)>>3)<<11|(cap(g,0,255)>>2)<<5|(cap(b,0,255)>>3));}
#if defined(ATLAS_HANDHELD)
  static ATLAS_INLINE float ratio(float n,float d){
#if defined(__XTENSA__) && defined(ARDUINO) && defined(CONFIG_IDF_TARGET_ESP32)
    float q,inv,minusD,err,rem,adj;
    asm(
      "div0.s    %1, %7\n\t"
      "nexp01.s  %2, %7\n\t"
      "mov.s     %5, %7\n\t"
      "mkdadj.s  %5, %6\n\t"
      "nexp01.s  %4, %6\n\t"
      "neg.s     %4, %4\n\t"
      "const.s   %0, 0\n\t"
      "const.s   %3, 1\n\t"
      "maddn.s   %0, %4, %1\n\t"
      "maddn.s   %3, %2, %1\n\t"
      "maddn.s   %4, %2, %0\n\t"
      "maddn.s   %1, %3, %1\n\t"
      "const.s   %3, 1\n\t"
      "maddn.s   %3, %2, %1\n\t"
      "maddn.s   %1, %3, %1\n\t"
      "const.s   %3, 1\n\t"
      "maddn.s   %0, %4, %1\n\t"
      "maddn.s   %3, %2, %1\n\t"
      "nexp01.s  %4, %6\n\t"
      "maddn.s   %1, %3, %1\n\t"
      "neg.s     %4, %4\n\t"
      "maddn.s   %4, %2, %0\n\t"
      "addexpm.s %0, %5\n\t"
      "addexp.s  %1, %5\n\t"
      "divn.s    %0, %4, %1"
      : "=&f"(q),"=&f"(inv),"=&f"(minusD),"=&f"(err),"=&f"(rem),"=&f"(adj)
      : "f"(n),"f"(d));
    return q;
#else
    return n/d;
#endif
  }
#else
inline float ratio(float n,float d){return n/d;}
#endif
#include "blackwater.inc"
deep::Frame* surveyBuffer=nullptr;
uint16_t add(uint16_t a,uint16_t b){
  return uint16_t(std::min(31,(a>>11)+(b>>11))*2048+
    std::min(63,((a>>5)&63)+((b>>5)&63))*32+std::min(31,(a&31)+(b&31)));
}
// Carry into bit 5, 11 or 16 means at least one RGB565 component
// saturated. Most line and bloom samples can use the plain sum.
ATLAS_INLINE uint16_t addGlow(uint16_t a,uint16_t b){
  const unsigned sum=unsigned(a)+b;
  return ((sum^a^b)&0x10820u)?add(a,b):uint16_t(sum);
}
struct Color {int r,g,b;};
constexpr Color inks[]={{50,245,222},{255,148,52},{255,65,168},{136,89,255},
 {161,228,255},{145,255,72},{255,62,38},{255,217,117}};
constexpr Color stone[]={{0,0,0},{76,87,98},{129,141,139},{181,115,60},{98,119,125},{185,68,36},{55,229,195},{132,75,50},{65,135,162},{81,108,116},{40,54,68},{80,129,91}};
constexpr Ink accents[8][2]={{Aqua,Amber},{Gold,Aqua},{Pink,Ice},{Amber,Ice},{Violet,Aqua},{Pink,Aqua},{Lime,Gold},{Amber,Violet}};
uint16_t light(Ink i,int scale){
  Color c=inks[i];return rgb(c.r*scale/256,c.g*scale/256,c.b*scale/256);
}
struct Point {float x,y,q;}; // q is camera z before projection and scaled reciprocal z after
struct Renderer {
  App& a; World& w; Memory& m;
  const skin::Pack* pack=nullptr;
  int div,width,height,first,end,count=0;
  float f,cx,cy,sh,ch,sp,cp;
  Ink hot,cool;
  Vec eye;
  uint16_t *hullDepth=m.depth,*hullColor=m.color;
#if defined(ATLAS_HANDHELD)
  const Distances& distances=a.nativeTables?a.nativeTables->ranges:distanceTable;
  const botany::Raster& plants=a.nativeTables?a.nativeTables->plants:a.weavePlants?*a.weavePlants:botany::raster;
  const bool fast=a.handheld && w.city;
  const bool spansFast=fast && a.faceMode>=4;
  const bool earlyGarden=fast && w.wing && a.faceMode>=4;
  const bool earlySteel=fast && !w.wing && a.faceMode>=4;
  // Spare depth entries at the smaller sampling tiers can carry clipped
  // steel plates between strips. Never allocate a second depth strip.
  struct Plate {
    uint16_t lo,hi,color;
    uint8_t n,flange,underside;
    float seam;
    Point poly[6];
  };
  static constexpr int MaxPlates=84,PlateWords=sizeof(Plate)/sizeof(uint16_t);
  static_assert(MaxFaces<0x4000 && sizeof(Plate)==PlateWords*sizeof(uint16_t));
  uint16_t* steelCache=nullptr;
  int plateCount=0;
  unsigned hidden=0;
  bool overlap=false,exchange=false;
  int firstNew=0;
  uint8_t* bins=nullptr;
  uint8_t* projections=nullptr;
  int projected=0,available=0;
  static constexpr int record=4*sizeof(Point);
  int stride=0;
  bool cached=false,pending=false,yielded=false,refining=false;
  Renderer* partner=nullptr;
  int aheadBand=0,aheadStep=0;
  bool helper=false;
  void service(){if(!helper && fast && a.service)pending|=a.service();}
  // Voxel corners use only 33 + 21 + 57 positions. Retain camera()'s
  // multiplication and addition order, including the pitch rotation.
  struct Basis {float horizontal,forward;};
  Basis xs[33],ys[21],zs[57];
  uint8_t facing[3*64];
  float slopes[33+21+57];
  static constexpr int baseIndex[]={0,33,54};
  void basis(){
    for(int i=0;i<=32;i++)xs[i]={(i-eye.x)*ch,(i-eye.x)*sh};
    for(int i=0;i<=20;i++)ys[i]={(i-eye.y)*cp,(i-eye.y)*sp};
    for(int i=0;i<=56;i++)zs[i]={(i-eye.z)*sh,(i-eye.z)*ch};
    const float origin[]={eye.x,eye.y,eye.z};
    if(spansFast)for(int k=0;k<3;k++)
      for(int i=0;i<=w.extent(k);++i){
        facing[k*64+i]=origin[k]<i?16:0;
        if(pack)slopes[baseIndex[k]+i]=skin::Footprint(1.f/f,std::abs(origin[k]-i),1).slope;
      }
  }
  Point corner(int x,int y,int z)const{
    const float t=xs[x].forward+zs[z].forward;
    return {xs[x].horizontal-zs[z].horizontal,ys[y].horizontal-t*sp,t*cp+ys[y].forward};
  }
  void ATLAS_HOT corners(const Face& g,int axis,int d,Point* b)const{
    const int i=g.u,j=g.v,I=i+g.w,J=j+g.h;
    if(axis==0){
      b[0]=corner(d,i,j);b[1]=corner(d,I,j);b[2]=corner(d,I,J);b[3]=corner(d,i,J);
    }else if(axis==1){
      b[0]=corner(j,d,i);b[1]=corner(j,d,I);b[2]=corner(J,d,I);b[3]=corner(J,d,i);
    }else{
      b[0]=corner(i,j,d);b[1]=corner(I,j,d);b[2]=corner(I,J,d);b[3]=corner(i,J,d);
    }
  }
  // Half samples a fixed staggered lattice in Grow Ladder. The first
  // source row sits on even display columns, the next on odd columns.
  // Global source y makes the pattern identical on guards and both cores.
  const bool stagger=fast&&w.wing==1&&(a.sampling==3||a.sampling==4)&&div==2;
  const int phaseBit=stagger?a.samplePhase:0;
  bool boundsFast()const{return spansFast&&a.faceMode>=5;}
  // A voxel rectangle's maximum signed distance to a side plane is the
  // sum of its three origin terms and the positive parts of its two spans.
  // Tabulate those terms only on a moving view, borrowing the output strip
  // before the first submission. The other strips already have face lists.
  struct Bounds {uint32_t lr,bt;};
  static constexpr int deltaKey=3*64;
  static_assert(2*deltaKey*sizeof(Bounds)<=sizeof(Memory::out));
  // The output strip is declared in halfwords but starts on a word
  // boundary. Keep byte copies for type safety. With proven alignment,
  // Xtensa emits two word loads instead of calling memcpy per term.
  template<bool aligned> void* boundSlot(int key)const{
    static_assert(alignof(Memory)>=4 && offsetof(Memory,out)%4==0);
    auto* ptr=m.out+4*key;
#if defined(__GNUC__)
    if constexpr(aligned)return __builtin_assume_aligned(ptr,4);
#endif
    return ptr;
  }
  template<bool aligned> void prepareBounds(){
    const float rx=(cx+1)/f,ry=(cy+1)/f;
    auto axis=[&](int k,float origin,float x,float y,float q){
      // Coefficients are smaller than 1.36, coordinates and extents at
      // most 56. At 96 units/cell, each origin fits within +/-8192.
      // Bias each lane up and round outwards to cover float error.
      const float l=96*(rx*q+x),r=96*(rx*q-x),b=96*(ry*q+y),t=96*(ry*q-y);
      const float L=std::max(l,0.f),R=std::max(r,0.f),B=std::max(b,0.f),T=std::max(t,0.f);
      for(int i=0;i<=w.extent(k);++i){
        const float p=i-origin;
        auto pair=[](float a,float b,int bias){
          return uint32_t(int(a)+bias)|(uint32_t(int(b)+bias)<<16);
        };
        const Bounds base={pair(l*p,r*p,8194),pair(b*p,t*p,8194)};
        const Bounds span={pair(L*i,R*i,1),pair(B*i,T*i,1)};
        std::memcpy(boundSlot<aligned>(k*64+i),&base,sizeof base);
        std::memcpy(boundSlot<aligned>(deltaKey+k*64+i),&span,sizeof span);
      }
    };
    axis(0,eye.x,ch,-sh*sp,sh*cp);
    axis(1,eye.y,0,cp,sp);
    axis(2,eye.z,-sh,-ch*sp,ch*cp);
  }
  template<bool aligned> bool outsideBounds(const Face& g)const{
    const int axis=g.planeAxis>>6,u=axis==2?0:(axis+1)*64,v=axis==0?128:(axis-1)*64;
    auto get=[&](int key){
      Bounds value;
      std::memcpy(&value,boundSlot<aligned>(key),sizeof value);
      return value;
    };
    const Bounds a=get(g.planeAxis),b=get(u+g.u),c=get(v+g.v),
                 d=get(deltaKey+u+g.w),e=get(deltaKey+v+g.h);
    // Paired unsigned 16-bit sums cannot carry. Even adding the five
    // worst-case terms (32+20+56+56+32 cells) stays below 65536.
    // Three biases plus 8192 make bit 15 the inside test in each lane.
    const uint32_t lr=0x20002000u+a.lr+b.lr+c.lr+d.lr+e.lr;
    const uint32_t bt=0x20002000u+a.bt+b.bt+c.bt+d.bt+e.bt;
    return ((lr&bt)&0x80008000u)!=0x80008000u;
  }
#endif
#if !defined(ATLAS_HANDHELD)
  static constexpr bool stagger=false;
  static constexpr int phaseBit=0;
#endif
  float sampleX(int y)const{return stagger?(((y^phaseBit)&1)?.25f:-.25f):0.f;}
  Renderer(App& app,int d):a(app),w(a.world),m(*mem),div(d),width((a.width()+d-1)/d),height((a.height()+d-1)/d){
    f=183.f/d;cx=width*.5f;cy=height*.5f;
    eye={w.x,w.feet+1.43f,w.z};
    sh=std::sin(w.yaw);ch=std::cos(w.yaw);sp=std::sin(w.pitch);cp=std::cos(w.pitch);
    cool=w.city?Aqua:accents[w.area][0];hot=w.city?Amber:accents[w.area][1];
    const int selected=skin::resolve(a);
    if(a.style!=Neon && selected>=0)pack=&skin::packs[selected];
  }
  const skin::MaterialDef* surface(int mat)const{
    return pack && mat!=Air && mat!=Power && mat!=Dormant ? &pack->materials[mat] : nullptr;
  }
  Point camera(Vec v)const{
    float x=v.x-eye.x,y=v.y-eye.y,z=v.z-eye.z,t=x*sh+z*ch;
    return {x*ch-z*sh,y*cp-t*sp,t*cp+y*sp};
  }
  static Point cut(Point p,Point b){
    float t=(Near-p.q)/(b.q-p.q);
    return {p.x+t*(b.x-p.x),p.y+t*(b.y-p.y),Near};
  }
  // Classic ESP32. Keep the numerator, divisor and residuals in FPU
  // registers across a projection. The ordinary division helper spills
  // all live FP registers on every vertex. Use the LX6 normalized division
  // sequence including the exponent adjustment and final rounded divn.
  // Do not multiply by a rounded reciprocal for general edge crossings.
  static ATLAS_INLINE float quotient(float n,float d){return ratio(n,d);}
  Point project(Point p)const{
    float inv=quotient(1.f,p.q);return {cx+f*p.x*inv-.5f,cy-f*p.y*inv-.5f,Scale*inv};
  }
  static bool clip(float start,float delta,float bound,float& lo,float& hi){
    // Segments entirely inside the viewport need no clipping division.
    // Test the reconstructed endpoint, just as in the clipping equation.
    if(start>=0&&start<=bound&&delta>=-start&&delta<=bound-start)return true;
    if(std::abs(delta)<.00001f)return start>=0&&start<=bound;
    float s=quotient(-start,delta),t=quotient(bound-start,delta);
    if(s>t)std::swap(s,t);
    lo=std::max(lo,s);hi=std::min(hi,t);return lo<=hi;
  }
  static void ATLAS_HOT emit(void* ctx,Vec from,Vec to,Ink ink,uint8_t energy,uint8_t pen){
    auto& r=*static_cast<Renderer*>(ctx);
#if defined(ATLAS_HANDHELD)
    if(r.planeActive&&r.offside(from)&&r.offside(to))return;
#endif
    Point p=r.camera(from),b=r.camera(to);
    if(p.q<Near&&b.q<Near)return;
    if(p.q<Near)p=cut(p,b);
    if(b.q<Near)b=cut(b,p);
    energy=uint8_t(cap(int(energy*std::max(.28f,1.07f-(p.q+b.q)*.012f)),1,15));
    p=r.project(p);b=r.project(b);
    float dx=b.x-p.x,dy=b.y-p.y,dq=b.q-p.q,s=0,t=1;
    if(!clip(p.x,dx,float(r.width-1),s,t)||!clip(p.y,dy,float(r.height-1),s,t))return;
    // Keep the horizontal phase of thin vines until their sample row
    // is known. At Half even the far edge fits in signed Q6.
    auto lineX=[&](float x){return int16_t((r.stagger?x*64:x)+.5f);};
    const Line out{lineX(p.x+s*dx),int16_t(p.y+s*dy+.5f),lineX(p.x+t*dx),int16_t(p.y+t*dy+.5f),
      uint16_t(p.q+s*dq),uint16_t(p.q+t*dq),uint8_t(ink),energy,pen};
#if defined(ATLAS_HANDHELD)
    if(r.tail){
      if(r.count<TailLines)
        std::memcpy(r.m.glow+r.count*sizeof(Line),&out,sizeof out);
      ++r.count;
      return;
    }
#endif
    if(r.count>=MaxLines){r.a.stats.overflow++;return;}
    r.m.putLine(r.count++,out);
  }
  // Reuse the world's bounds and packed lookup. u and v follow the plane
  // axis cyclically, including z planes beyond the campaign's 32-cell grid.
  template<int axis> void layers(){
    const int W=w.extent((axis+1)%3),H=w.extent((axis+2)%3);
    auto material=[this](int k,int i,int j){
      if constexpr(axis==0)return w.cell(k,i,j);
      else if constexpr(axis==1)return w.cell(j,k,i);
      else return w.cell(i,j,k);
    };
    auto* mask=m.glow;
    for(int layer=0;layer<=w.extent(axis);layer++){
#if defined(ATLAS_HANDHELD)
      if(!(layer&7))service();
#endif
      for(int j=0;j<H;j++)for(int i=0;i<W;i++){
        int l=material(layer-1,i,j),r=material(layer,i,j);
        mask[j*W+i]=uint8_t((!l==!r)?0:(l?l:16+r));
      }
      for(int j=0;j<H;j++)for(int i=0;i<W;){
        uint8_t* start=mask+j*W+i;
        uint8_t type=*start;
        if(!type){i++;continue;}
        int dx=1,dy=1;
        while(i+dx<W&&start[dx]==type)++dx;
        while(j+dy<H){
          int k=0;while(k<dx&&start[dy*W+k]==type)++k;
          if(k<dx)break;
          ++dy;
        }
        for(int k=0;k<dy;k++)std::memset(start+k*W,0,dx);
        if(m.faceCount>=MaxFaces){a.stats.overflow++;m.complete=false;return;}
        m.faces[m.faceCount++]={uint8_t(axis*64+layer),uint8_t(i),uint8_t(j),uint8_t(dx),uint8_t(dy),type,0xf0};
        i+=dx;
      }
    }
  }
  void mesh(){
    if(m.owner==&w&&m.version==w.geometry&&m.complete)return;
#if defined(ATLAS_HANDHELD)
    m.resident=false;
#endif
    m.faceCount=0;m.owner=&w;m.version=w.geometry;m.complete=true;
    layers<0>();
    if(m.complete)layers<1>();
    if(m.complete)layers<2>();
#if defined(ATLAS_HANDHELD)
    m.deck.find(w);
    if(m.deck.y)for(int i=0;i<m.faceCount;i++)m.deck.mark(m.faces[i]);
#endif
  }
  void palette(){
    const bool rootbound=w.wing==1 && pack && skin::resolve(a)==skin::Rootbound;
    const bool oxide=pack && skin::resolve(a)==skin::Oxide;
    for(int mat=0;mat<12;mat++){
      const auto* def=surface(mat);
      const Color c=def?Color{def->r,def->g,def->b}:stone[mat],t=inks[cool];
      for(int axis=0;axis<3;axis++)for(int d=0;d<16;d++){
        int k=(axis==0?165:axis==1?214:194)*(d+4)/19;
        if(a.style==Neon)k/=6;
        int haze=(16-d)*(a.style==Neon?1:2);
        uint16_t col=rgb(4+c.r*k/256+t.r*haze/320,7+c.g*k/256+t.g*haze/320,16+c.b*k/256+2*haze/3);
        if(mat==Power||mat==Dormant)col=light(mat==Power?cool:Amber,70+d*6);
        if(w.city) {
          // Exposed steel has a cool shadow side and fades into the quay.
          // Window light and pump signals stay legible across the street.
          const int sun=(axis==1?236:axis==0?145:191)*(d+1)/16;
          const int shine=a.style==Neon?sun/2:sun;
          col=rgb(5+(15-d)*2+c.r*shine/256,10+(15-d)*2+c.g*shine/256,
                  18+(15-d)*3+c.b*shine/256);
          if(w.wing){
            const int lum=(axis==1?240:axis==0?165:212)*(d+5)/20;
            int gain=a.style==Neon?lum/2:lum;
            col=rgb(3+c.r*gain/256,5+c.g*gain/256,9+c.b*gain/256);
            if(rootbound){
              // Rootbound. Wet seams hold moss, flaking metal shows
              // through the raised areas. Only the palette changes.
              if(mat==Moss){
                int tip=std::max(0,d-9);
                col=rgb(7+d+tip*tip*4,19+5*d+tip*tip*3,15+d*2+tip*2);
              }else if(mat==Rock||mat==Tile||mat==Brass||mat==Rib||mat==Copper){
                const int p=cap(d-7,0,6),q=6-p;
                const int scale=axis==1?14:axis==0?11:13;
                const int tip=std::max(0,d-13);
                col=rgb(4+scale*((6+3*d)*q+c.r*p+tip*64)/96,
                        7+scale*((9+8*d)*q+c.g*p+tip*66)/96,
                        9+scale*((13+2*d)*q+c.b*p+tip*43)/96);
              }
            }
            if(w.wing==2&&mat==Moss)col=rgb(50+d*7,88+d*9,5+d);
          }else if(mat==Moss)col=rgb(70+d*16,40+d*11,22+d*5);
          if(mat==Power)col=light(Aqua,155+d*6);
          if(mat==Dormant)col=light(Amber,80+d*5);
        }
        if(oxide&&def&&mat!=Dark&&mat!=Path){
          const unsigned tone=skin::oxideTone(mat,d,*def);
          const int scale=axis==1?16:axis==0?12:14;
          col=rgb((tone>>16)*scale/16,((tone>>8)&255)*scale/16,(tone&255)*scale/16);
        }
        m.lut[mat][axis][d]=col;
      }
    }
  }
#if defined(ATLAS_HANDHELD)
  const bool sparse=fast&&a.faceMode>=8;
  const int glowShift=width>256?4:width>128?3:2;
  void markGlow(int x,int y){
    if(nativeGarden&&a.nativeFinish){
      m.glowPairs[y-first+(exchange&&first?4:0)][x>>6]|=1u<<((x>>1)&31);
      return;
    }
    if(sparse)m.liveGlow[y-first]|=1u<<(x>>glowShift);
  }
#endif
  void point(int x,int y,int q,uint16_t color,int power){
    auto* const stripDepth=m.depth;
    auto* const stripColor=m.color;
    auto* const stripGlow=m.glow;
    if(x<0||x>=width||y<first||y>=end)return;
    int i=(y-first)*width+x;
    // A one-pixel depth bias keeps lines on their supporting faces.
    if(int(stripDepth[i])>q+q/35+4)return;
    stripColor[i]=addGlow(stripColor[i],color);
    if(power>0){
      stripGlow[i]=std::max(stripGlow[i],uint8_t(power));
#if defined(ATLAS_HANDHELD)
      markGlow(x,y);
#endif
    }
  }
  void ATLAS_HOT segment(const Line& s){
    if(std::max(s.y,s.Y)<first-1||std::min(s.y,s.Y)>=end+1)return;
    const int scale=stagger?64:4096,dx=(s.X-s.x)*scale,dy=(s.Y-s.y)*4096;
    const int n=std::max(1,(std::max(std::abs(dx),std::abs(dy))+4095)>>12);
    int x=s.x*scale+2048,y=s.y*4096+2048,q=s.q*4096;
    int ix=dx/n,iy=dy/n,iq=(int(s.Q)-s.q)*4096/n;
    int e=s.energy*(a.style==Stone?8:16);
    if(w.wing==5&&a.fx){
      // Emergency markers penetrate a little farther than the hull.
      e=e*cap((s.q+s.Q)/2-335,0,960)/960;
      if(!e)return;
    }
    uint16_t col=light(Ink(s.ink),e),low=light(Ink(s.ink),e/3);
    int begin=0,last=n;
#if defined(ATLAS_HANDHELD)
    if(earlyGarden&&(a.tuning&128)&&n>=8&&iy){
      // Solve low <= y+i*iy <= high on the original rounded Q12 DDA.
      // The lower edge includes the pen's secondary row. Carried rows
      // are already complete. Preserve every original x, y and q tie.
      const int low=(firstNew-(s.width>div&&std::abs(dx)>std::abs(dy)))*4096;
      const int high=end*4096-1;
      const int skip=iy>0?low-y:y-high,limit=iy>0?high-y:y-low;
      if(limit<0)return;
      const int strideY=std::abs(iy);
      if(skip>0)begin=(skip+strideY-1)/strideY;
      if(limit<n*strideY)last=limit/strideY;
      if(begin>last)return;
      x+=begin*ix;y+=begin*iy;q+=begin*iq;
    }
#endif
    for(int i=begin;i<=last;i++,x+=ix,y+=iy,q+=iq){
      const int phase=stagger?(((y>>12)^phaseBit)&1?-1024:1024):0;
      const int colX=(x+phase)>>12;
      point(colX,y>>12,q>>12,col,e);
      if(s.width>div){
        if(std::abs(dx)>std::abs(dy))point((x-phase)>>12,(y>>12)+1,q>>12,low,0);
        else point(colX+1,y>>12,q>>12,low,0);
      }
    }
  }
#if defined(ATLAS_HANDHELD)
  // A long interior or horizontal run needs only these six registers.
  // Keep both row pointers, face ID and Q8 steps local. Otherwise LX6
  // reloads the Renderer fields on each winning depth test.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  static void ATLAS_HOT hullSpan(uint16_t* depth,uint16_t* dst,int id,int q,int dq,int n){
    for(int i=0;i<n;++i){
      const int z=q>>8;
      if(z>depth[i]){depth[i]=uint16_t(z);dst[i]=uint16_t(id);}
      q+=dq;
    }
  }
  // Between successive projected vertices, a convex polygon crosses the
  // same two edges. Reuse their slopes and thickness, keeping precisely the
  // reference interpolation order rather than accumulating deltas per row.
  bool ATLAS_HOT sweep(const Point* p,int n,int y0,int y1,float top,float bottom,uint16_t id){
    struct Edge {Point s;float inverse,dx,dq,thick;};
    const bool splitEdges=(w.wing==1||nativeGarden)&&(a.perfMask&4);
    const bool streams=a.fastHull&&(nativeGarden||
      (earlyGarden&&w.wing==1&&a.sampling==2&&div==2));
    auto ceilInt=[splitEdges](float x){
#if defined(__XTENSA__)
      if(!splitEdges)return int(x)+(x>int(x));
      int out;
      asm("ceil.s %0, %1, 0" : "=a"(out) : "f"(x));
      return out;
#else
      return int(x)+(x>int(x));
#endif
    };
    for(int y=y0;y<y1;){
      int active=0,stop=y1;
      Edge edges[2];
      for(int i=0;i<n;++i){
        const Point s=p[i],t=p[i+1<n?i+1:0];
        if(y<s.y)stop=std::min(stop,ceilInt(s.y));
        if((y<s.y)==(y<t.y))continue;
        if(active==2)return false;
        const float inv=quotient(1.f,t.y-s.y),dx=t.x-s.x;
        edges[active++]={s,inv,dx,t.q-s.q,std::max(1.f,std::abs(dx*inv))};
      }
      // A nearly degenerate clipping result uses the general edge loop.
      if(active!=2)return false;
      const auto& e=edges[0];
      const auto& g=edges[1];
      for(;y<stop;++y){
        const float a0=(y-e.s.y)*e.inverse,a1=(y-g.s.y)*g.inverse;
        float l=e.s.x+e.dx*a0,r=g.s.x+g.dx*a1,ql=e.s.q+e.dq*a0,qr=g.s.q+g.dq*a1;
        float lt=e.thick,rt=g.thick;
        if(l>r){std::swap(l,r);std::swap(ql,qr);std::swap(lt,rt);}
        const float shift=sampleX(y);l-=shift;r-=shift;
        const int x0=std::max(0,ceilInt(l)),x1=std::min(width,ceilInt(r));
        if(x0>=x1)continue;
        const float grad=ql==qr?0.f:quotient(qr-ql,r-l);
        const int dq=int(grad*256);
        int q=int((ql+grad*(x0-l))*256);
        int j=(y-first)*width+x0;
        const bool horizontal=y-top<1.f||bottom-y<=1.f;
        if(!splitEdges){
          if(horizontal||(x1-x0>=6 && lt==1.f && rt==1.f)){
            const int begin=horizontal?x1:x0+(x0-l<1.f);
            const int finish=x1-(r-(x1-1)<=1.f);
            for(int x=x0;x<x1;++x,++j,q+=dq){
              const int z=q>>8;
              if(z<=hullDepth[j])continue;
              hullDepth[j]=uint16_t(z);
              hullColor[j]=uint16_t(id|((x<begin||x>=finish)?0x8000:0));
            }
            continue;
          }
          for(int x=x0;x<x1;++x,++j,q+=dq){
            const int z=q>>8;
            if(z<=hullDepth[j])continue;
            hullDepth[j]=uint16_t(z);
            hullColor[j]=uint16_t(id|((horizontal||x-l<lt||r-x<=rt)?0x8000:0));
          }
          continue;
        }
        const uint16_t edge=uint16_t(id|0x8000);
        int x=x0;
        if(!horizontal){
          // Both outline tests are monotone across a span. Keep the
          // original subtraction order, even for grazing or clipped edges.
          while(x<x1 && x-l<lt){
            const int z=q>>8;
            if(z>hullDepth[j]){hullDepth[j]=uint16_t(z);hullColor[j]=edge;}
            ++x;++j;q+=dq;
          }
          int finish=x1;
          while(finish>x && r-(finish-1)<=rt)--finish;
          if(streams&&finish-x>=8){
            const int n=finish-x;
            hullSpan(hullDepth+j,hullColor+j,id,q,dq,n);
            x=finish;j+=n;q+=dq*n;
          }
          for(;x<finish;++x,++j,q+=dq){
            const int z=q>>8;
            if(z<=hullDepth[j])continue;
            hullDepth[j]=uint16_t(z);
            hullColor[j]=id;
          }
        }
        if(streams&&x1-x>=8){
          hullSpan(hullDepth+j,hullColor+j,edge,q,dq,x1-x);
          continue;
        }
        for(;x<x1;++x,++j,q+=dq){
          const int z=q>>8;
          if(z<=hullDepth[j])continue;
          hullDepth[j]=uint16_t(z);
          hullColor[j]=edge;
        }
      }
    }
    return true;
  }
#endif
  // Specialize the surface treatment before scan conversion. The classic
  // inner loop needs neither a branch per pixel nor any sampler registers.
#if defined(ATLAS_HANDHELD)
  // GCC places template specializations in flash even when annotated.
  // Instantiate the handheld visibility kernel in a concrete IRAM entry
  // point. The historical path and all other materials stay in flash.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  void ATLAS_HOT hullFace(Face& g,int band,int step){
    rasterFace<false,true,true,true>(g,band,step,nullptr);
  }
  template<bool textured,bool depthOnly=false,bool spans=false>
  void face(Face& g,int band,int step,const skin::MaterialDef* def){
    if constexpr(spans){
      if((w.wing==1||nativeGarden)&&(a.tuning&32)){hullFace(g,band,step);return;}
    }
    rasterFace<textured,depthOnly,spans,false>(g,band,step,def);
  }
  template<bool textured,bool depthOnly,bool spans,bool quick>
  ATLAS_INLINE void rasterFace(Face& g,int band,int step,const skin::MaterialDef* def){
#else
  template<bool textured>
  void face(Face& g,int band,int step,const skin::MaterialDef* def){
#endif
    int axis=g.planeAxis>>6,plane=g.planeAxis&63,u=(axis+1)%3,v=(axis+2)%3;
    const float origin[]={eye.x,eye.y,eye.z};
    if(!band){
      g.bands=0xf0;
      if((origin[axis]<plane)!=bool(g.mat&16))return;
    }
    int mat=g.mat&15;
    float p[3];p[axis]=float(plane);
    Point b[4],poly[6];int n=0;
    float top=float(height),bottom=-1;
#if defined(ATLAS_HANDHELD)
    if(spans&&band&&projections&&g.bands){
      std::memcpy(poly,projections+(g.bands-1)*record,record);
      n=4;
    }else{
    if(spans||(depthOnly&&a.faceMode))corners(g,axis,plane,b);
    else
#endif
    for(int i=0;i<4;i++){
      p[u]=float(g.u+((i==1||i==2)?g.w:0));p[v]=float(g.v+(i>=2?g.h:0));
      b[i]=camera({p[0],p[1],p[2]});
    }
#if defined(ATLAS_HANDHELD)
    if constexpr(depthOnly){
      if(!band&&!boundsFast()){
        // Whole polygon outside one plane. A one-sample margin keeps
        // near-plane clipping and projected boundary ties conservative.
        if(spansFast){
          // Stop testing a plane as soon as one corner is inside it.
          auto all=[&](auto outside){return outside(b[0])&&outside(b[1])&&outside(b[2])&&outside(b[3]);};
          if(all([](Point s){return s.q<Near;})||
             all([&](Point s){return f*s.x<-(cx+1)*s.q;})||
             all([&](Point s){return f*s.x> (cx+1)*s.q;})||
             all([&](Point s){return f*s.y<-(cy+1)*s.q;})||
             all([&](Point s){return f*s.y> (cy+1)*s.q;}))return;
        }else{
          int outside=31;
          for(auto s:b){
            float X=f*s.x,Y=f*s.y,rx=(cx+1)*s.q,ry=(cy+1)*s.q;
            outside&=(s.q<Near?1:0)|(X<-rx?2:0)|(X>rx?4:0)|(Y<-ry?8:0)|(Y>ry?16:0);
            if(!outside)break;
          }
          if(outside)return;
        }
      }
    }
#endif
#if defined(ATLAS_HANDHELD)
    // The common unclipped rectangle needs neither a temporary vertex
    // count at each corner nor four repeated near-plane classifications.
    if(quick&&b[0].q>=Near&&b[1].q>=Near&&b[2].q>=Near&&b[3].q>=Near){
      for(int i=0;i<4;++i)poly[i]=project(b[i]);
      n=4;
    }else
#endif
    for(int i=0;i<4;i++){
      Point A=b[i],B=b[(i+1)&3];
      if(A.q>=Near)poly[n++]=project(A);
      if((A.q>=Near)!=(B.q>=Near))poly[n++]=project(cut(A,B));
    }
#if defined(ATLAS_HANDHELD)
    }
#endif
    if(n<3)return;
#if defined(ATLAS_HANDHELD)
    auto roundUp=[](float x){
      if constexpr(spans){
#if defined(__XTENSA__)
        int out;
        asm("ceil.s %0, %1, 0" : "=a"(out) : "f"(x));
        return out;
#else
        return int(x)+(x>int(x));
#endif
      }
      return int(std::ceil(x));
    };
#endif
    float minX=float(width),maxX=-1;
#if defined(ATLAS_HANDHELD)
    const bool trimRows=spans&&a.faceMode>=7&&!cached;
    if(spans&&band&&a.faceMode>=6&&!trimRows){
      // Later strips already belong to the face's clipped X range.
      for(int i=0;i<n;i++){
        top=std::min(top,poly[i].y);bottom=std::max(bottom,poly[i].y);
      }
    }else
#endif
    for(int i=0;i<n;i++){
      top=std::min(top,poly[i].y);bottom=std::max(bottom,poly[i].y);
      minX=std::min(minX,poly[i].x);maxX=std::max(maxX,poly[i].x);
    }
    if(!band){
      // First strip also classifies the rest. Include both bloom guard rows
      // on each side, and keep an x margin against interpolation roundoff.
      if(maxX<-.5f||minX>=float(width)||bottom<=0||top>=height)return;
#if defined(ATLAS_HANDHELD)
      int lo=std::max(0,roundUp(top)),hi=std::min(height,roundUp(bottom));
#else
      int lo=std::max(0,int(std::ceil(top))),hi=std::min(height,int(std::ceil(bottom)));
#endif
      if(lo>=hi)return;
      g.bands=uint8_t(((lo-2)/step)*16+(hi+1)/step);
#if defined(ATLAS_HANDHELD)
      if constexpr(depthOnly){
        if(bins){
          const int id=int(&g-m.faces);
          // Carried guard rows need no faces in the next strip.
          const int lastBand=overlap?(hi-3)/step:(hi+1)/step;
          for(int row=(lo-2)/step;row<=lastBand && row*step<height;row++)
            bins[row*stride+(id>>3)]|=uint8_t(1u<<(id&7));
          // With bitsets active the strip byte is free after classification.
          // Reuse an ordinary projected quad across the rest of this frame.
          if(projections){
            const bool later=g.bands>=16;
            g.bands=0;
            // Native has only 106 projection slots across 15 strips.
            // Reserve the second half for quads needed at least twice.
            // Other faces keep their strip bits and project on demand.
            const bool reserve=nativeGarden&&projected>=available/2;
            if(n==4 && lastBand>0 && projected<available &&
               (!reserve||lastBand>std::max(1,(lo-2)/step))){
              std::memcpy(projections+projected*record,poly,record);
              g.bands=uint8_t(++projected);
            }
            if(later)return;
          }
        }
      }
      if(!projections && g.bands>=16)return;
#else
      if(g.bands>=16)return;
#endif
    }
#if defined(ATLAS_HANDHELD)
    int y0=std::max(depthOnly?firstNew:first,roundUp(top)),y1=std::min(end,roundUp(bottom));
    if constexpr(spans){
      if(trimRows){
        if(y0>=y1)return;
        // Prove the top and bottom rows hidden using actual earlier hull
        // samples, after classifying all future strips. Keep the original
        // polygon, edge tests and draw order for every surviving sample.
        // Even at Near, |projected X| < 75000 on this map. An eighth
        // of a sample covers float error in the edge interpolation.
        const float guard=stagger?.375f:.125f;
        const int l=std::max(0,roundUp(minX-guard)),r=std::min(width,roundUp(maxX+guard));
        if(l>=r)return;
        float peak=poly[0].q;
        for(int i=1;i<n;++i)peak=std::max(peak,poly[i].q);
        // Convex interpolation cannot exceed the nearest vertex. Allow
        // 320/256 units for truncating the depth gradient toward zero,
        // plus headroom for binary32 interpolation and integer rounding.
        const int ceiling=int(peak)+4;
        auto covered=[&](int row){
          const auto* depth=hullDepth+(row-first)*width;
          for(int x=l;x<r;++x)if(depth[x]<ceiling)return false;
          return true;
        };
        while(y0<y1&&covered(y0))++y0;
        if(y0==y1)return;
        while(y0+1<y1&&covered(y1-1))--y1;
      }
      if(spansFast&&y1-y0>=(quick?1:2)&&sweep(poly,n,y0,y1,top,bottom,uint16_t(&g-m.faces)))return;
    }
#else
    int y0=std::max(first,int(std::ceil(top))),y1=std::min(end,int(std::ceil(bottom)));
#endif
    const bool signal=mat==Power||mat==Dormant;
    const bool bright=signal||mat==Brass||mat==Copper;
    const bool outline=w.city ? a.style!=Stone && (signal||mat==Path)
                              : a.style==Neon||(a.style==Hybrid&&(bright||mat==Path||mat==Rib));
    const Ink ink=w.city ? (mat==Power||(mat==Path&&w.cityPower)?Aqua:Amber)
                         : mat==Power?cool:bright?hot:(mat==Path||axis==1?cool:Violet);
    const int energy=w.city?(signal?190:84):bright?168:mat==Path?115:76;
    const uint16_t trim=light(ink,energy);
    const auto* lut=m.lut[mat][axis];
    const bool grille=w.city&&signal;
    const bool neon=!textured && a.style==Neon&&!grille;
    const float falloff=w.city?.39f:.83f;
    const int baseLight=w.city?13:15;
    // Recover world coordinates on the plane for mortar, grain and guide lines.
    // Pitch is a real camera rotation. Each row shares the vertical ray term.
    const float invF=1.f/f;
    const uint8_t* tile=textured?skin::tiles[def->tile]:nullptr;
    const int repeat=textured?def->repeat:1, contrast=textured?def->contrast:0;
    const skin::Footprint coverage(invF,textured?std::abs(origin[axis]-plane):1.f,repeat);
    const float stepU=(axis==0?-sh:ch)*invF;
    const float stepV=axis==1?-sh*invF:0;
#if defined(ATLAS_HANDHELD)
    float inverse[6]{};
#endif
    for(int y=y0;y<y1;y++){
      float left=1e8f,right=-1e8f,ql=0,qr=0,lt=1,rt=1;
      for(int j=0;j<n;j++){
        Point S=poly[j],T=poly[j+1==n?0:j+1];
        if((y<S.y)==(y<T.y))continue;
#if defined(ATLAS_HANDHELD)
        // A crossing edge has nonzero slope. Preserve the reference
        // interpolation order but only divide the first time it is hit.
        float inv;
        if constexpr(spans){
          if(!inverse[j])inverse[j]=1.f/(T.y-S.y);
          inv=inverse[j];
        }else inv=1.f/(T.y-S.y);
        float k=(y-S.y)*inv,x=S.x+(T.x-S.x)*k,q=S.q+(T.q-S.q)*k;
#else
        float inv=1/(T.y-S.y),k=(y-S.y)*inv,x=S.x+(T.x-S.x)*k,q=S.q+(T.q-S.q)*k;
#endif
        float thick=std::max(1.f,std::abs((T.x-S.x)*inv));
        if(x<left){left=x;ql=q;lt=thick;}if(x>right){right=x;qr=q;rt=thick;}
      }
#if defined(ATLAS_HANDHELD)
      const float shift=sampleX(y);left-=shift;right-=shift;
      const int xl=std::max(0,roundUp(left)),xr=std::min(width,roundUp(right));
      if(xl>=xr)continue;
      const float grad=spans&&qr==ql?0.f:(qr-ql)/(right-left);
#else
      int xl=std::max(0,int(std::ceil(left))),xr=std::min(width,int(std::ceil(right)));
      if(xl>=xr)continue;
      float grad=(qr-ql)/(right-left);
#endif
      int dq=int(grad*256),q=int((ql+grad*(xl-left))*256);
      int j=(y-first)*width+xl;
#if defined(ATLAS_HANDHELD)
      if constexpr(depthOnly){
        const uint16_t id=uint16_t(&g-m.faces);
        const bool horizontal=y-top<1.f||bottom-y<=1.f;
        for(int x=xl;x<xr;x++,j++,q+=dq){
          const int z=q>>8;
          if(z<=hullDepth[j])continue;
          hullDepth[j]=uint16_t(z);
          hullColor[j]=uint16_t(id|((horizontal||x-left<lt||right-x<=rt)?0x8000:0));
        }
        continue;
      }
#endif
      const float up=(cy-y-.5f)*invF,forward=cp-up*sp;
      const float originU=axis==0?eye.z:eye.x,originV=axis==1?eye.z:eye.y;
      const float rayU=(axis==0?ch:sh)*forward;
      const float rayV=axis==1?ch*forward:sp+up*cp;
      const float fixedDistance=(!neon && !dq && q>=256)?Scale/(q>>8):0.f;
      const int fixedLod=textured && !dq?skin::lod(coverage.at(fixedDistance)):0;
      const bool horizontalEdge=y-top<1.f||bottom-y<=1.f;
      for(int x=xl;x<xr;x++,j++,q+=dq){
        int z=q>>8;
        if(z<=hullDepth[j])continue;
        hullDepth[j]=uint16_t(z);
        bool edge=(horizontalEdge||x-left<lt||right-x<=rt);
        if(neon){
          // Hidden-line path. Keep the opaque depth even for an unlit interior.
          uint16_t col=lut[std::min(15,z>>7)];
          if(edge)col=outline?trim:add(col,0x10a3);
          hullColor[j]=col;
          m.glow[j]=uint8_t(edge&&outline?energy:0);
          continue;
        }
        float distance=dq?Scale/z:fixedDistance;
        float across=x+.5f-cx;
        int tu=int((originU+(rayU+stepU*across)*distance)*64);
        int tv=int((originV+(rayV+stepV*across)*distance)*64);
        uint16_t col;
        if constexpr(textured){
          const int level=dq?skin::lod(coverage.at(distance)):fixedLod;
          const int relief=skin::biasAt(tile,tu,tv,repeat,contrast,level);
          col=lut[cap(baseLight-int(distance*falloff)+relief,0,15)];
          if((g.mat&16)&&axis==1)col=uint16_t((col>>1)&0x7bef);
        }else if(grille){
          // Louvered lamp housings. Use broad bars at half scale, then
          // resolve to solid colour once the whole face is a few pixels.
          const int gx=tu&63,gy=tv&63;
          const bool detailed=z>660*div;
          const bool housing=gx<6||gx>=58||gy<7||gy>=57;
          const bool slot=mat==Power?gy>=29&&gy<35:(gy&15)<4;
          col=lut[cap(15-int(distance*.32f),0,15)];
          if(detailed && (housing||slot))col=m.lut[Rib][axis][6];
          else if(detailed)col=add(col,mat==Power?0x3248:0x61a0);
        }else{
          const unsigned hash=(unsigned(tu>>2)*2971u)^(unsigned(tv>>1)*863u);
          const bool mortar=((tv&63)<2||((tu+(axis==1?0:((tv&64)>>1)))&63)<2);
          int d=cap(baseLight+2-int(distance*falloff)-int((hash>>3)&1u)-((((tu>>6)^(tv>>6))&1)),0,15);
          col=lut[d];
          if((g.mat&16)&&axis==1)col=uint16_t((col>>1)&0x7bef);
          if(!edge&&mortar&&z>780)col=uint16_t(((col>>1)&0x7bef)+((col>>2)&0x39e7));
          if(mat==Brass&&((tv&63)==5||(tv&63)==58))col=add(col,0x3141);
          if(mat==Rock&&((hash&7u)==0))col=add(col,0x0821);
        }
        if(edge)col=outline?add(col,trim):uint16_t(((col>>1)&0x7bef)+((col>>2)&0x39e7));
        hullColor[j]=col;
        m.glow[j]=uint8_t(edge&&outline?energy:0);
      }
    }
  }
#if defined(ATLAS_HANDHELD)
  // Store one visibility bit per strip and face in the object representation
  // of unused face slots. Very dense decks can borrow another 5824 bytes
  // while aboard. If unavailable, preserve exact depth with a band scan.
  // A stationary view may retain only depth winners. Art, texture selection
  // and style do not affect opaque voxel depth. Mesh rebuild invalidates it.
  void prepare(int step){
    if(fast&&a.faceMode)basis();
    if(fast&&a.faceMode>=3)hidden=m.deck.hidden(eye);
    overlap=fast&&a.faceMode>=3 && (step+8)*width<=Band*Span;
    if(earlySteel && (step+4)*width+MaxPlates*PlateWords<=Band*Span)
      steelCache=m.depth+(step+4)*width;
    stride=(m.faceCount+7)/8;
    const size_t occupied=m.faceCount*sizeof(Face),bytes=stride*((height+step-1)/step);
    if(!fast||!m.complete||!stride){m.resident=false;return;}
    // A changed lattice can expose a different set of depth winners.
    const int cacheKey=stagger?16+phaseBit:a.faceMode;
    const bool samePose=m.resident && m.previous.x==eye.x && m.previous.y==eye.y && m.previous.z==eye.z
      && m.yaw==w.yaw && m.pitch==w.pitch && m.width==a.width()
      && m.style==a.style && m.pack==a.pack;
    refining=samePose && m.divisor>1 && div==1 && w.wing;
    if(occupied+bytes<=sizeof m.faces){
      bins=reinterpret_cast<uint8_t*>(&m.faces)+occupied;
    }else{
      // The existing allocation has 14 maximum-size bitsets. A fifteenth
      // strip fits while its stride is smaller. Otherwise use the ordinary
      // band nibble scan (last real index 14, 0xf0 remains the sentinel).
      constexpr size_t maskBytes=14*((MaxFaces+7)/8);
      if(bytes>maskBytes){m.resident=false;return;}
      if(w.wing&&!stamps.masks){
        m.resident=false;
        stamps.masks=new(std::nothrow) uint8_t[maskBytes];
      }
      if(!w.wing||!stamps.masks){m.resident=false;return;}
      bins=stamps.masks;
    }
    // releaseFittings() may have discarded the old masks at this pose.
    // Acquiring replacement bins above invalidates their contents.
    cached=m.resident && samePose && m.divisor==div && m.faceMode==cacheKey && m.stripStep==step;
    m.stripStep=uint8_t(step);
    m.style=a.style;m.pack=a.pack;m.faceMode=cacheKey;
    m.previous=eye;m.yaw=w.yaw;m.pitch=w.pitch;m.width=a.width();m.divisor=div;
    if(!cached)std::memset(bins,0,bytes);
    if(a.faceMode>=3&&!cached){
      if(partner){
        // Fitting submission is still writing the line array. Borrow only
        // the unused end of the depth strip, never the active guard rows.
        const int words=(step+4)*width;
        available=std::min(255,(Band*Span-words)*2/record);
        if(available)projections=reinterpret_cast<uint8_t*>(m.depth+words);
      }else{
        const size_t offset=count*sizeof(Line);
        available=std::min(255,int((sizeof m.lines-offset)/record));
        if(available)projections=reinterpret_cast<uint8_t*>(&m.lines)+offset;
      }
    }
    m.resident=true;
  }
  template<bool aligned> void classify(int step){
    prepareBounds<aligned>();
    for(int i=0;i<m.faceCount;i++){
      if(!(i&127))service();
      auto& g=m.faces[i];
      if(g.mat&hidden)continue;
      if(((g.mat^facing[g.planeAxis])&16)||outsideBounds<aligned>(g)){
        if(!aligned||!bins)g.bands=0xf0;
        continue;
      }
      face<false,true,true>(g,0,step,nullptr);
    }
  }
  void ATLAS_HOT visibility(int band,int step){
    auto drawFace=[&](Face& g,int b){
      if(a.faceMode>=2)face<false,true,true>(g,b,step,nullptr);
      else face<false,true>(g,b,step,nullptr);
    };
    if(!band&&!cached&&boundsFast()){
      if(a.faceMode>=8)classify<true>(step);
      else classify<false>(step);
    }else if(!bins||(!band&&!cached)){
      for(int i=0;i<m.faceCount;i++){
        if(!(i&127))service();
        auto& g=m.faces[i];
        if(g.mat&hidden)continue;
        if(!band && spansFast && ((g.mat^facing[g.planeAxis])&16)){
          g.bands=0xf0;
          continue;
        }
        if(!band||((g.bands>>4)<=band && (g.bands&15)>=band))
          drawFace(g,band);
      }
    }else{
      const uint8_t* mask=bins+band*stride;
      for(int j=0;j<stride;j++){
        if(!(j&15))service();
        unsigned bits=mask[j];
#if defined(__GNUC__)
        // Sparse Native visibility lists: visit only the surviving IDs.
        // The low bit is always first, preserving the winner on ties.
        if(nativeGarden&&a.fastHull){
          while(bits){
            const int id=8*j+__builtin_ctz(bits);
            drawFace(m.faces[id],band+1);
            bits&=bits-1;
          }
          continue;
        }
#endif
        for(int i=8*j;bits;i++,bits>>=1)
          if(bits&1)drawFace(m.faces[i],band+1);
      }
    }
  }
  // Coordinates are 64 texel units per cell. On ESP32 the conversion
  // instruction can apply the power-of-two scale before truncating.
  static ATLAS_INLINE unsigned coord64(float p){
#if defined(__XTENSA__)
    int out;
    asm("trunc.s %0, %1, 6" : "=a"(out) : "f"(p));
    return unsigned(out);
#else
    return unsigned(int(p*64.f));
#endif
  }
  // The Native garden often has long runs of foliage winners. Process
  // aligned pairs, testing both depths before reading the marker bits
  // (uncovered pixels can still contain an old marker). The low colour
  // bytes stay put. Restore the high bytes and clear both glow lanes.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  int ATLAS_HOT restorePairs(int j,int remaining,int y){
    static_assert(alignof(Memory)>=4 && offsetof(Memory,colorBase)%4==0 && offsetof(Memory,glowBase)%2==0);
    auto* dst=m.color+j;
    auto* endRow=dst+remaining;
    auto* depth=m.depth+j;
    auto* glow=m.glow+j;
    auto restore=[&](int n,uint8_t high){
#if !defined(ARDUINO)
      if(dst[n]&0x200)++a.cardHits[y];
#else
      (void)y;
#endif
#if defined(__XTENSA__) || defined(_WIN32) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
      reinterpret_cast<unsigned char*>(dst+n)[1]=high;
#else
      dst[n]=uint16_t((high<<8)|(dst[n]&255));
#endif
    };
    if(j&1){
      restore(0,*glow);
      *glow++=0;++dst;++depth;
    }
#if defined(__GNUC__)
    dst=static_cast<uint16_t*>(__builtin_assume_aligned(dst,4));
    glow=static_cast<uint8_t*>(__builtin_assume_aligned(glow,2));
#endif
    // A continuous cutout across four covered samples requires one
    // marker test. Test both pairs of depths, including at the sky.
    while(endRow-dst>=4){
      uint32_t left,right;
      std::memcpy(&left,dst,4);std::memcpy(&right,dst+2,4);
      if((left&right&0x40004000u)!=0x40004000u)break;
      if(!std::min(std::min(depth[0],depth[1]),std::min(depth[2],depth[3])))break;
      restore(0,glow[0]);restore(1,glow[1]);
      restore(2,glow[2]);restore(3,glow[3]);
      std::memset(glow,0,4);
      dst+=4;depth+=4;glow+=4;
    }
    // Both selected widths are even. The single orphan
    // on the right of a winning run can never be followed by a winner.
    while(dst<endRow){
      if(!std::min(depth[0],depth[1]))break;
      uint32_t words;
      std::memcpy(&words,dst,4);
      if((words&0x40004000u)!=0x40004000u)break;
      const uint8_t lo=glow[0],hi=glow[1];
      std::memset(glow,0,2);
      restore(0,lo);restore(1,hi);
      dst+=2;depth+=2;glow+=2;
    }
    if(dst<endRow&&*depth&&(*dst&0x4000)){
      restore(0,*glow);
      *glow=0;++dst;
    }
    return int(dst-m.color);
  }
  struct NativeRay {float originU,originV,rayU,rayV,stepU,stepV;};
  // Horizontal decks and head-on walls often cover most of a scanline
  // at one quantized depth. Select the mip pair and fractional blend
  // once, even at grazing incidence. Step only the column. Accumulating
  // UV deltas instead would move the occasional sample across a texel.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  int ATLAS_HOT flatPrefix(const NativeRay& ray,int j,int remaining,int id,int step){
    auto* dst=m.color+j;
    const auto* depth=m.depth+j;
    const auto* stop=dst+remaining;
    const unsigned q=*depth;
    const float distance=distances.values[q];
    const auto& g=m.faces[id];
    const int mat=g.mat&15,level=step>>3;
    const auto* lut=m.lut[mat][g.planeAxis>>6];
    const auto* samples=skin::oxidePairs[OxideBlend::slot(mat)]+OxideBlend::offset[level];
    const auto* mix=blend.bias[step&7];
    const int shift=level+2,base=13-int(distance*.39f);
    float column=width-remaining+.5f-cx;
    do{
      const float u=ray.originU+(ray.rayU+ray.stepU*column)*distance;
      const float v=ray.originV+(ray.rayV+ray.stepV*column)*distance;
      // The mip row pitch is 2^(5-level). Packing V seven bits
      // above U makes a single final shift select both coordinates.
      const unsigned packed=(((coord64(v)&124u)>>shift)<<7)|(coord64(u)&124u);
      const int value=base+mix[samples[packed>>shift]];
      uint16_t col=lut[cap(value,0,15)];
      if(*dst&0x8000)col=uint16_t(((col>>1)&0x7bef)+((col>>2)&0x39e7));
      *dst++=col;
      ++depth;column+=1.f;
    }while(dst<stop&&*depth==q&&(*dst&0x7fff)==id);
    return int(dst-m.color);
  }
  // On a level deck or a wall facing the viewer, all samples in a run
  // often share depth. Hoist the range test, bias and LUT base out of
  // the loop. Keep the exact individual ray and UV rounding at each x.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  int ATLAS_HOT nearRow(const NativeRay& ray,int j,int remaining,int id,int q){
    auto* const dst=m.color+j;
    const auto* depth=m.depth+j;
    const auto& g=m.faces[id];
    const auto* tile=skin::oxidePairs[OxideBlend::slot(g.mat&15)];
    const auto* lut=m.lut[g.mat&15][g.planeAxis>>6];
    const float distance=distances.values[q];
    const int base=5-int(distance*.39f);
    float column=width-remaining+.5f-cx;
    int k=0;
    do{
      const float u=ray.originU+(ray.rayU+ray.stepU*column)*distance;
      const float v=ray.originV+(ray.rayV+ray.stepV*column)*distance;
      const unsigned pos=((coord64(v)&124)<<3)|((coord64(u)>>2)&31);
      uint16_t col=lut[std::min(15,base+(tile[pos]>>4))];
      if(dst[k]&0x8000)col=uint16_t(((col>>1)&0x7bef)+((col>>2)&0x39e7));
      dst[k++]=col;
      column+=1.f;
    }while(k<remaining&&depth[k]==q&&(dst[k]&0x7fff)==id);
    return j+k;
  }
  // Oxide, without luminous borders or ceiling attenuation. For q in
  // [778*div,4095], (10000/q)*(16*div/183) < 1.125. The oblique
  // term is below the same mip threshold when q^2 > slope*1e8/1.125.
  // Round that threshold up with room for binary32 roundoff. Test
  // every depth. On failure resume the ordinary mip loop at that pixel.
#if defined(ARDUINO)
  __attribute__((noinline))
#endif
  int ATLAS_HOT nativePrefix(const NativeRay& ray,int j,int remaining,int id,unsigned limit){
    auto* const stripDepth=m.depth;
    auto* const stripColor=m.color;
    const auto& g=m.faces[id];
    const int mat=g.mat&15;
    const auto* tile=skin::oxidePairs[OxideBlend::slot(mat)];
    const auto* lut=m.lut[mat][g.planeAxis>>6];
    auto* dst=stripColor+j;
    const auto* depth=stripDepth+j;
    const auto* stop=dst+remaining;
    // The caller has proved limit < 4095^2. One unsigned interval
    // test admits exactly limit < q^2 <= 4095^2, including no sky.
    const unsigned span=4095u*4095u-limit;
    float column=width-remaining+.5f-cx;
    do{
      const float distance=distances.values[*depth];
      const float u=ray.originU+(ray.rayU+ray.stepU*column)*distance;
      const float v=ray.originV+(ray.rayV+ray.stepV*column)*distance;
      const unsigned pos=((coord64(v)&124)<<3)|((coord64(u)>>2)&31);
      // At the farthest admitted sample the distance bias is five.
      // Adding the high nibble to 13 - 8 - bias cannot go negative.
      const int value=5-int(distance*.39f)+(tile[pos]>>4);
      uint16_t col=lut[std::min(15,value)];
      if(*dst&0x8000)col=uint16_t(((col>>1)&0x7bef)+((col>>2)&0x39e7));
      *dst++=col;
      ++depth;column+=1.f;
      if(dst==stop)break;
      const unsigned q=*depth;
      if(q*q-limit-1u>=span||(*dst&0x7fff)!=id)break;
    }while(true);
    return int(dst-stripColor);
  }
  // The depth pass borrows the colour strip for a face ID and an edge bit.
  // Shade contiguous runs of the nearest surface once. A shared depth in a
  // span means the same reciprocal and mip footprint for every such sample.
  template<bool tuned> ATLAS_INLINE void shade(int band){
    auto* const stripDepth=m.depth;
    auto* const stripColor=m.color;
    auto* const stripGlow=m.glow;
    const bool compact=(a.tuning&4)!=0;
    const bool paired=a.faceMode>=10&&pack&&skin::Oxide>=0&&pack==&skin::packs[skin::Oxide];
    const bool direct=div==1||weaveGarden;
    const bool nearest=tuned&&direct&&a.nativeSurface&&compact&&paired&&(a.perfMask&32)&&!stagger;
    const unsigned minQ=778u*div-1;
    uint8_t* winners=earlyGarden?behindTrim:(bins&&!cached?bins+band*stride:nullptr);
    if(winners&&!earlyGarden)std::memset(winners,0,stride);
    const float invF=1.f/f,origin[]={eye.x,eye.y,eye.z};
    for(int y=firstNew;y<end;y++){
      if(!(y&7))service();
      const float up=(cy-y-.5f)*invF,forward=cp-up*sp;
      const float center=cx-sampleX(y);
      NativeRay rays[3];
      if(nearest){
        const float h=ch*forward,s=sh*forward,v=sp+up*cp;
        const float d=-sh*invF,e=ch*invF;
        rays[0]={eye.z,eye.y,h,v,d,0};
        rays[1]={eye.x,eye.z,s,h,e,d};
        rays[2]={eye.x,eye.y,s,v,e,0};
      }
      auto* wet=a.ripple&&div==2&&width<=160?a.ripple->beginRow(y):nullptr;
      int x=0,j=(y-first)*width;
      while(x<width){
        const unsigned q=stripDepth[j];
        if(!q){if(earlyGarden)stripColor[j]=0x08a3;x++;j++;continue;}
        const int id=stripColor[j]&0x7fff;
        // Steel and plant facets can resolve a pixel before the expensive
        // voxel shader. Bit 14 can't be a face index. Restore its true RGB
        // high byte from the glow lane, which remains black for solid steel.
        if constexpr(tuned){
          if(id&0x4000){
            if(nearest&&!(width&1)){
              const int stop=restorePairs(j,width-x,y);
              x+=stop-j;j=stop;
              continue;
            }
            if(compact&&!wet){
              // The low byte is already final. Keep the depth check
              // because an uncovered sample can hold an old face ID.
              const int stop=j+width-x;
              do{
#if !defined(ARDUINO)
                if(stripColor[j]&0x200)++a.cardHits[y];
#endif
#if defined(__XTENSA__) || defined(_WIN32) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
                reinterpret_cast<unsigned char*>(&stripColor[j])[1]=stripGlow[j];
#else
                stripColor[j]=uint16_t((stripGlow[j]<<8)|(stripColor[j]&255));
#endif
                stripGlow[j++]=0;
              }while(j<stop && stripDepth[j] && (stripColor[j]&0x4000));
              x=width-(stop-j);
              continue;
            }
#if !defined(ARDUINO)
            if(id&0x200)++a.cardHits[y];
#endif
            if(wet&&(id&0x100))wet[x>>3]|=uint8_t(1u<<(x&7));
            stripColor[j]=uint16_t((stripGlow[j]<<8)|(id&255));stripGlow[j]=0;
            x++;j++;continue;
          }
        }
        if(winners)winners[id>>3]|=uint8_t(1u<<(id&7));
        const Face& g=m.faces[id];
        const int axis=g.planeAxis>>6,mat=g.mat&15;
        if(nearest&&q<4096&&mat!=Air&&mat!=Dormant&&mat!=Power&&mat!=Path&&!(axis==1&&(g.mat&16))){
          const float slope=slopes[baseIndex[axis]+(g.planeAxis&63)]*.5f;
          // Oxide pairs are defined only for two-cell tiles at contrast 8.
          const auto& def=pack->materials[mat];
          if(def.repeat==2&&def.contrast==8){
            const unsigned limit=std::max(minQ*minQ,unsigned(slope*88890000.f)+8u);
            if(q*q>limit){
              const int stop=x+7<width&&stripDepth[j+1]==q&&stripDepth[j+7]==q
                ?nearRow(rays[axis],j,width-x,id,q):nativePrefix(rays[axis],j,width-x,id,limit);
              x+=stop-j;j=stop;
              continue;
            }
            if(x+3<width&&stripDepth[j+1]==q&&stripDepth[j+2]==q&&stripDepth[j+3]==q){
              const float t=distances.values[q];
              const int step=skin::lod(t*std::max(invF*16.f,t*slope));
              if(step<32){
                const int stop=flatPrefix(rays[axis],j,width-x,id,step);
                x+=stop-j;j=stop;
                continue;
              }
            }
          }
        }
        const bool signal=mat==Power||mat==Dormant,neon=a.style==Neon&&!signal;
        const bool outline=a.style!=Stone&&(signal||mat==Path);
        const int energy=signal?190:84;
        const uint16_t trim=outline?light(mat==Power||(mat==Path&&w.cityPower)?Aqua:Amber,energy):0;
        const uint16_t* lut=m.lut[mat][axis];
        const auto* def=surface(mat);
        const float originU=axis==0?eye.z:eye.x,originV=axis==1?eye.z:eye.y;
        const float rayU=(axis==0?ch:sh)*forward,rayV=axis==1?ch*forward:sp+up*cp;
        const float stepU=(axis==0?-sh:ch)*invF,stepV=axis==1?-sh*invF:0;
        if constexpr(tuned){
          if(paired&&def&&def->repeat==2&&def->contrast==8){
            const auto* tile=skin::oxidePairs[OxideBlend::slot(mat)];
            const bool ceiling=(g.mat&16)&&axis==1;
            const float slope=slopes[baseIndex[axis]+(g.planeAxis&63)]*.5f;
            // Quarter-pixel phases are exact in binary32, even across
            // the full panel. Step the camera column only, never UVs.
            float column=x+.5f-center;
            auto* dst=stripColor+j;
            const auto* depth=stripDepth+j;
            const auto* stop=dst+(width-x);
            int lastZ=-1,d=0,shift=0,bits=0,mask=0;
            float distance=0;
            const uint8_t* samples=nullptr;
            const int8_t* mix=nullptr;
            do{
              const int z=*depth;
              if(z!=lastZ){
                lastZ=z;distance=z<4096?distances.values[z]:quotient(Scale,float(z));
                d=13-int(distance*.39f);
                const int step=skin::lod(distance*std::max(invF*16.f,distance*slope));
                if(step==0&&(a.perfMask&32)){samples=tile;mix=nullptr;}
                else if(step==32)samples=nullptr;
                else{
                  const int level=step>>3;
                  samples=tile+OxideBlend::offset[level];
                  mix=blend.bias[step&7];
                  shift=level+2;bits=5-level;mask=31>>level;
                }
              }
              int value=d;
              if(samples){
                const float across=column;
                const float u=originU+(rayU+stepU*across)*distance;
                const float v=originV+(rayV+stepV*across)*distance;
                const unsigned tu=compact?coord64(u):unsigned(int(u*64));
                const unsigned tv=compact?coord64(v):unsigned(int(v*64));
                // The nearest footprint always selects the high nibble
                // of the level-zero pair, with no fractional blend.
                if(!mix)value+=(samples[((tv&124)<<3)+((tu>>2)&31)]>>4)-8;
                else value+=mix[samples[(((tv>>shift)&mask)<<bits)+((tu>>shift)&mask)]];
              }
              uint16_t col=lut[cap(value,0,15)];
              if(ceiling)col=uint16_t((col>>1)&0x7bef);
              if(*dst&0x8000){
                col=outline?add(col,trim):uint16_t(((col>>1)&0x7bef)+((col>>2)&0x39e7));
                if(outline){stripGlow[dst-stripColor]=uint8_t(energy);markGlow(width-int(stop-dst),y);}
              }
              *dst=col;
              ++dst;++depth;column+=1.f;
            }while(dst<stop && *depth && (*dst&0x7fff)==id);
            x=width-int(stop-dst);j=int(dst-stripColor);
            continue;
          }
        }
        skin::Footprint coverage(invF,def&&!spansFast?std::abs(origin[axis]-(g.planeAxis&63)):1.f,
                                def?def->repeat:1);
        if(spansFast && def){
          // Repetition halves the scale and slope by an exact power of two.
          coverage.slope=slopes[baseIndex[axis]+(g.planeAxis&63)]*(def->repeat==2?.5f:1.f);
        }
        int lastZ=-1,level=0,d=0;
        float distance=0;
        if constexpr(tuned){
          if(def){
            const uint8_t* tile=skin::tiles[def->tile];
            const int repeat=def->repeat,contrast=def->contrast;
            const bool ceiling=(g.mat&16)&&axis==1;
            do{
              const int z=stripDepth[j];
              if(z!=lastZ){
                lastZ=z;distance=z<4096?distances.values[z]:Scale/z;
                d=13-int(distance*.39f);
                level=skin::lod(coverage.at(distance));
              }
              int value=d;
              if(level<32){
                const float across=x+.5f-center;
                const int tu=int((originU+(rayU+stepU*across)*distance)*64);
                const int tv=int((originV+(rayV+stepV*across)*distance)*64);
                value+=spansFast&&!level?nearRelief(tile,tu,tv,repeat,contrast):
                                         relief(tile,tu,tv,repeat,contrast,level);
              }
              uint16_t col=lut[cap(value,0,15)];
              if(ceiling)col=uint16_t((col>>1)&0x7bef);
              if(stripColor[j]&0x8000){
                col=outline?add(col,trim):uint16_t(((col>>1)&0x7bef)+((col>>2)&0x39e7));
                if(outline){stripGlow[j]=uint8_t(energy);markGlow(x,y);}
              }
              stripColor[j]=col;
              ++x;++j;
            }while(x<width && stripDepth[j] && (stripColor[j]&0x7fff)==id);
            continue;
          }
        }
        do{
          const int z=stripDepth[j];
          const bool edge=stripColor[j]&0x8000;
          uint16_t col;
          if(neon){
            col=lut[std::min(15,z>>7)];
            if(edge)col=outline?trim:add(col,0x10a3);
          }else{
            if(z!=lastZ){
              lastZ=z;distance=tuned&&z<4096?distances.values[z]:Scale/z;
              d=(def?13:15)-int(distance*(signal?.32f:.39f));
              if(def)level=skin::lod(coverage.at(distance));
            }
            col=lut[cap(d,0,15)];
            if((def&&level<32)||(signal&&z>660*div)||(!def&&!signal)){
              const float across=x+.5f-center;
              const int tu=int((originU+(rayU+stepU*across)*distance)*64);
              const int tv=int((originV+(rayV+stepV*across)*distance)*64);
              if(def){
                const int relief=skin::biasAt(skin::tiles[def->tile],tu,tv,def->repeat,def->contrast,level);
                col=lut[cap(d+relief,0,15)];
              }else if(signal){
                const int gx=tu&63,gy=tv&63;
                const bool slot=mat==Power?gy>=29&&gy<35:(gy&15)<4;
                if(gx<6||gx>=58||gy<7||gy>=57||slot)col=m.lut[Rib][axis][6];
                else col=add(col,mat==Power?0x3248:0x61a0);
              }else{
                const unsigned hash=(unsigned(tu>>2)*2971u)^(unsigned(tv>>1)*863u);
                const bool mortar=((tv&63)<2||((tu+(axis==1?0:((tv&64)>>1)))&63)<2);
                col=lut[cap(d-int((hash>>3)&1u)-(((tu>>6)^(tv>>6))&1),0,15)];
                if((g.mat&16)&&axis==1)col=uint16_t((col>>1)&0x7bef);
                if(!edge&&mortar&&z>780)col=uint16_t(((col>>1)&0x7bef)+((col>>2)&0x39e7));
                if(mat==Brass&&((tv&63)==5||(tv&63)==58))col=add(col,0x3141);
                if(mat==Rock&&((hash&7u)==0))col=add(col,0x0821);
              }
            }
            if(def&&(g.mat&16)&&axis==1)col=uint16_t((col>>1)&0x7bef);
            if(edge)col=outline?add(col,trim):uint16_t(((col>>1)&0x7bef)+((col>>2)&0x39e7));
          }
          stripColor[j]=col;
          if(edge&&outline){stripGlow[j]=uint8_t(energy);markGlow(x,y);}
          ++x;++j;
        }while(x<width && stripDepth[j] && (stripColor[j]&0x7fff)==id);
      }
    }
  }
  // Guard rows overlap by four source lines. Short strips have room
  // to carry their fully composited values to the next strip.
  // Save pre-bloom output so the filter never runs twice on a pixel.
  void guards(){
    const int n=4*width,slot=Band*Span-n;
    if(exchange){
      if(first){
        first-=4;
        m.color-=n;
        m.glow=m.glowBase;
      }
      // Preserve colours before bloom directly in the other prefix.
      // Its worker only writes the suffix, starting at hullColor.
      if(end<height)std::memcpy(partner->hullColor-n,m.color+(end-first-4)*width,n*sizeof(uint16_t));
      return;
    }
    if(firstNew>first){
      if(nativeGarden&&a.nativeFinish)std::memcpy(m.glowPairs,m.glowPairs+20,sizeof m.glowPairs[0]*4);
      else if(sparse)std::copy_n(m.savedGlow,4,m.liveGlow);
      std::memcpy(m.color,m.color+slot,n*sizeof(uint16_t));
      std::memcpy(m.glow,m.glow+slot,n);
    }
    if(end<height){
      if(nativeGarden&&a.nativeFinish)std::memcpy(m.glowPairs+20,m.glowPairs+(end-first-4),sizeof m.glowPairs[0]*4);
      else if(sparse)std::copy_n(m.liveGlow+(end-first-4),4,m.savedGlow);
      const int tail=(end-first)*width-n;
      std::memcpy(m.color+slot,m.color+tail,n*sizeof(uint16_t));
      std::memcpy(m.glow+slot,m.glow+tail,n);
    }
  }
#endif
  // Convex steel plates use the same near plane, reciprocal depth and
  // scanline convention as the voxel faces, including the bloom guard rows.
  // The facets are flat shaded. Their seams follow the actual arch profile.
  void plate(Vec A,Vec B,Vec C,Vec D,uint16_t color,bool flange=false){
    Point p[]={camera(A),camera(B),camera(C),camera(D)},poly[6];
    int n=0;
    float top=float(height),bottom=0;
    for(int i=0;i<4;i++){
      const Point s=p[i],t=p[(i+1)&3];
      if(s.q>=Near)poly[n++]=project(s);
      if((s.q>=Near)!=(t.q>=Near))poly[n++]=project(cut(s,t));
    }
    for(int i=0;i<n;i++){
      top=std::min(top,poly[i].y);bottom=std::max(bottom,poly[i].y);
    }
#if defined(ATLAS_HANDHELD)
    if(earlySteel){
      bool left=true,right=true;
      for(int i=0;i<n;i++){
        left&=poly[i].x<-.5f;
        right&=poly[i].x>float(width);
      }
      if(left||right)return;
    }
    if(steelCache){
      const int lo=std::max(0,int(std::ceil(top))),hi=std::min(height,int(std::ceil(bottom)));
      if(lo>=hi)return;
      if(hi>end){
        Plate s{};
        s.lo=uint16_t(lo);s.hi=uint16_t(hi);s.color=color;s.n=uint8_t(n);
        s.flange=flange;s.underside=A.z!=D.z;s.seam=B.x;
        std::copy_n(poly,n,s.poly);
        std::memcpy(steelCache+PlateWords*plateCount++,&s,sizeof s);
      }
    }
#endif
    cover(poly,n,int(std::ceil(top)),int(std::ceil(bottom)),B.x,flange,A.z!=D.z,color);
  }
  void cover(const Point* poly,int n,int lo,int hi,float seam,bool flange,bool underside,uint16_t color){
#if defined(ATLAS_HANDHELD)
    const int y0=std::max(earlySteel?firstNew:first,lo),y1=std::min(end,hi);
#else
    const int y0=std::max(first,lo),y1=std::min(end,hi);
#endif
    if(y0>=y1)return;
    const auto* rib=flange?nullptr:surface(Rib);
    const float invF=1.f/f;
    for(int y=y0;y<y1;y++){
      float l=1e8f,r=-1e8f,ql=0,qr=0;
      for(int i=0;i<n;i++){
        const Point s=poly[i],t=poly[(i+1==n)?0:i+1];
        if((y<s.y)==(y<t.y))continue;
        const float u=(y-s.y)/(t.y-s.y),x=s.x+u*(t.x-s.x),q=s.q+u*(t.q-s.q);
        if(x<l){l=x;ql=q;}if(x>r){r=x;qr=q;}
      }
      const int x0=std::max(0,int(std::ceil(l))),x1=std::min(width,int(std::ceil(r)));
      if(x0>=x1)continue;
#if defined(ATLAS_HANDHELD)
      const bool flat=earlySteel && qr==ql;
      const float dq=flat?0.f:(qr-ql)/(r-l);
      const float fixed=flat&&rib&&ql>600*div?Scale/ql:0.f;
#else
      const float dq=(qr-ql)/(r-l);
#endif
      float q=ql+(x0-l)*dq;
      const float up=(cy-y-.5f)*invF,forward=cp-up*sp;
      int k=(y-first)*width+x0;
      for(int x=x0;x<x1;x++,k++,q+=dq){
        if(int(q)<=m.depth[k])continue;
        uint16_t ink=color;
        if(rib && q>600*div){
          // Continue the steel finish over the fascia and around the
          // underside, with a narrow seam between neighbouring plates.
#if defined(ATLAS_HANDHELD)
          const float t=fixed?fixed:Scale/q,right=(x+.5f-cx)*invF;
#else
          const float t=Scale/q,right=(x+.5f-cx)*invF;
#endif
          const float wx=eye.x+t*(sh*forward+ch*right);
          const float v=underside?eye.z+t*(ch*forward-sh*right):eye.y+t*(sp+up*cp);
          const int bias=skin::bias(skin::tiles[rib->tile],int(64*wx),int(64*v),
                                    rib->repeat,rib->contrast,32*invF*t);
          if(bias<0)ink=uint16_t(((ink>>1)&0x7bef)+((ink>>2)&0x39e7));
          else if(bias>0)ink=add(ink,0x0841);
          if(std::abs(wx-seam)<.027f)ink=uint16_t((ink>>1)&0x7bef);
        }
        m.depth[k]=uint16_t(q);
#if defined(ATLAS_HANDHELD)
        if(earlySteel){m.color[k]=uint16_t(ink|0x4000);m.glow[k]=uint8_t(ink>>8);}
        else
#endif
        {m.color[k]=ink;m.glow[k]=0;}
      }
    }
  }
  // One extruded steel arch. A six-cell opening curves up to the deck,
  // with a two-cell bearing shoe under each of the existing stepped ribs.
  // The lowest lip stays above the street body envelope (5 + 1.65).
  void arch(float center,float front,float back){
    struct Station {float offset,soffit;};
    static constexpr Station profile[]={
      {0,7.78f},{.78f,7.75f},{1.5f,7.65f},{2.12f,7.49f},
      {2.60f,7.28f},{2.90f,7.03f},{3,6.76f},{5,6.76f}
    };
    constexpr int sections=int(sizeof(profile)/sizeof(profile[0]))-1;
#if defined(ATLAS_HANDHELD)
    static_assert(2*2*sections*3<=MaxPlates,"two spans, two sides, three plates per section");
    const int bound=steelCache?height:end;
#else
    const int bound=end;
#endif
    // Reject the entire span against this strip's five frustum planes
    // before clipping any individual plates. No division at the near plane.
    unsigned outside=31;
    for(int i=0;i<8;i++){
      const Point p=camera({center+((i&1)?5.f:-5.f),(i&2)?8.f:6.76f,(i&4)?back:front});
      const float x=f*p.x+(cx-.5f)*p.q,y=(cy-.5f)*p.q-f*p.y;
      outside&=(p.q<Near?1:0)|(x<0?2:0)|(x>=width*p.q?4:0)|
               (y<first*p.q?8:0)|(y>=bound*p.q?16:0);
      if(!outside)break;
    }
    if(outside)return;
    const float z=eye.z<front?front:back;
    const bool neon=a.style==Neon;
    for(int side:{-1,1})for(int i=0;i<sections;i++){
      const float x=center+side*profile[i].offset,X=center+side*profile[i+1].offset;
      const float y=profile[i].soffit,Y=profile[i+1].soffit;
      const bool shoe=i==sections-1;
      const int k=shoe?0:4*i;
      if(eye.z<front||eye.z>back){
        const float capY=shoe?7.f:8.f;
        const float low=y+.115f,high=Y+.115f;
        const uint16_t steel=neon?rgb(32,47,59):rgb(49+k,76+k,88+k);
        const uint16_t lip=neon?rgb(120,99,67):rgb(196-k,139-k,74-k);
        plate({x,capY,z},{X,capY,z},{X,high,z},{x,low,z},steel);
        plate({x,low,z},{X,high,z},{X,Y,z},{x,y,z},lip,true);
      }
      const uint16_t underside=neon?rgb(19,28,41):rgb(24+k,40+k,56+k);
      plate({x,y,front},{X,Y,front},{X,Y,back},{x,y,back},underside);
    }
  }
  void backdrop(){
    tide::Skyline skyline(eye);
    const float invF=1.f/f;
    for(int y=first;y<end;y++){
      const float up=(cy-y-.5f)*invF,forward=cp-up*sp;
      const float dx=sh*forward,dy=sp+up*cp,dz=ch*forward;
      int j=(y-first)*width;
      for(int x=0;x<width;x++,j++){
        if(m.depth[j])continue;
        const float offset=(x+.5f-cx)*invF;
        const int dither=2*((x^y)&1)+(y&1);
        m.color[j]=skyline.sample(dx+ch*offset,dy,dz-sh*offset,dither);
      }
    }
  }
  void ATLAS_HOT bloom(int from=0,int until=Band+4){
#if !defined(ATLAS_HANDHELD)
    (void)from;(void)until;
#endif
    if(a.style==Stone)return;
    // Work on the same band as the depth buffer. Four neighbours add a small
    // diffuse fringe without a full extra copy of the framebuffer.
    uint16_t fringe[64];
    for(int i=0;i<64;i++)fringe[i]=light(cool,i*3);
#if defined(ATLAS_HANDHELD)
    if(fast){
      // A 32-bit occupancy mask can use narrower groups in motion.
      // Inspect all bloom sources, including the overlapping guard rows.
      uint32_t rows[36]{}; // 32 rows plus two implicit black rows per side
      const int h=end-first;
      const int shift=sparse?glowShift:width>256?4:3,block=1<<shift;
      // The two shading jobs mark disjoint rows. Lines finish before
      // either core reads the masks. Keep the old scan as a control.
      if(sparse){if(!(nativeGarden&&a.nativeFinish))std::copy_n(m.liveGlow,h,rows+2);}
      else for(int y=std::max(0,from-2);y<std::min(h,until+2);y++){
        const uint8_t* p=m.glow+width*y;
        for(int x=0;x<width;x+=block){
          uint32_t bits=1;
          if(x+block<=width){
            uint32_t words[2];
            std::memcpy(words,p+x,8);
            bits=words[0]|words[1];
            if(block==16){
              std::memcpy(words,p+x+8,8);
              bits|=words[0]|words[1];
            }
          }
          if(bits)rows[y+2]|=1u<<(x>>shift);
        }
      }
      // Only rows sent to the display need the result. No kernel reads
      // a neighbour's colour, and guards() saved the unfiltered colours.
      static constexpr uint8_t black[Span]{};
      const int lastRow=std::min(until,h-(end<height?2:0));
      for(int y=std::max(first?2:0,from);y<lastRow;y++){
        const uint32_t current=rows[y+2];
        unsigned active=rows[y]|rows[y+1]|current|(current<<1)|(current>>1)|rows[y+3]|rows[y+4];
        const uint8_t* p=m.glow+y*width;
        const auto* above=y?p-width:black;
        const auto* below=y+1<h?p+width:black;
        const auto* high=y>1?p-2*width:black;
        const auto* low=y+2<h?p+2*width:black;
        if(nativeGarden&&a.nativeFinish){
          // The cross kernel reaches one pair on each side and two rows
          // vertically. Keep the original eight taps and odd-sum floor.
          static_assert(Span==320&&NativeRows==16);
          const auto* row=m.glowPairs[y];
          auto* const dst=m.color+y*Span;
          for(int j=0;j<5;++j){
            const uint32_t mid=row[j];
            uint32_t mask=mid|(mid<<1)|(mid>>1);
            if(j)mask|=row[j-1]>>31;
            if(j!=4)mask|=row[j+1]<<31;
            if(y>0)mask|=m.glowPairs[y-1][j];
            if(y>1)mask|=m.glowPairs[y-2][j];
            if(y+1<h)mask|=m.glowPairs[y+1][j];
            if(y+2<h)mask|=m.glowPairs[y+2][j];
            if(!j)mask&=~1u;
            if(j==4)mask&=0x7fffffffu;
            while(mask){
#if defined(__GNUC__)
              const unsigned bit=__builtin_ctz(mask);
#else
              unsigned bit=0;
              while(!(mask&(1u<<bit)))++bit;
#endif
              mask&=mask-1;
              const int start=j*64+int(bit)*2;
              for(int x=start;x<start+2;++x){
                int k=p[x-1]+p[x+1]+above[x]+below[x];
                k+=(p[x-2]+p[x+2]+high[x]+low[x])/2;
                if(k>=32)dst[x]=addGlow(dst[x],fringe[k>>5]);
              }
            }
          }
          continue;
        }
        for(int base=0;active && base<width;base+=block,active>>=1){
          if(!(active&1))continue;
          const int last=std::min(base+block,width-2);
          for(int x=std::max(base,2);x<last;x++){
            const int i=y*width+x;
            int k=p[x-1]+p[x+1]+above[x]+below[x];
            k+=(p[x-2]+p[x+2]+high[x]+low[x])/2;
            if(k>=32)m.color[i]=addGlow(m.color[i],fringe[k>>5]);
          }
        }
      }
      return;
    }
#endif
    for(int y=first;y<end;y++)for(int x=2;x<width-2;x++){
      int i=(y-first)*width+x;
      int k=m.glow[i-1]+m.glow[i+1]+(y>first?m.glow[i-width]:0)+(y+1<end?m.glow[i+width]:0);
      k+=(m.glow[i-2]+m.glow[i+2]+(y>first+1?m.glow[i-width*2]:0)+(y+2<end?m.glow[i+width*2]:0))/2;
      if(k>=32)m.color[i]=addGlow(m.color[i],fringe[k>>5]);
    }
  }
  #include "derelict_light.inc"
  #include "field_light.inc"
  #include "fittings.inc"
#if defined(ATLAS_HANDHELD)
  // The worker owns the lower rows of this strip. Keep the same global
  // row origin. Lighting needs a pair boundary, facets can split anywhere.
  // A replay needs the whole generator, so take the ordinary path then.
  void waitForRows(){crew->join([this]{service();});}
  // No glow is written by hull visibility. Stage deck lines there before
  // clearing the first strip, and reuse the classification buffer for costs.
  static constexpr int TailLines=sizeof(Memory::glowBase)/sizeof(Line);
  void machinery(){
    tail=true;used=TailStart;
    Trim d{w,w.shipActive(),2-(div-1),this,emit,submitFront,sphere};
    choosePlants(d);
    // Monsoon's fern shelves are a self-contained suffix of the
    // fittings. Submit them while the worker projects the kapoks,
    // then reuse the same ordered page merge as the Grow Ladder rig.
    if(w.wing==7){
      monsoonBanks(d);
      tail=false;
      return;
    }
    Trim plants=d;
    if(a.stableGrowth)plants.detail=2;
    plants.extended=a.stableGrowth&&a.extendedGrowth;
    growDeck(d,plants,effects()|(a.fxMask&16),float((w.tick/5)%16)/16,a.tuning&64);service();
    salvage::header(d,-1);service();
    salvage::header(d,1);service();
    salvage::turbine(d);service();
    salvage::wreck(d);
    tail=false;
  }
  void combineRig(){
    const int last=used,lines=count;
    const bool retry=replayFrom>=0||partner->replayFrom>=0||lines>TailLines;
    splitRig=false;
    used=partner->used;count=partner->count;replayFrom=partner->replayFrom;
    auto serial=[&]{
      // A dense or memory-constrained view must retain the same prefix,
      // generator IDs and ordered replay as the single-producer path.
      stamps.collectTail();
      used=count=0;replayFrom=-1;a.stats.overflow=0;
      rig(false);
    };
    if(retry){serial();return;}
    // Close the page gap first. The source now starts at base and
    // cannot be overtaken by the destination, even on a partial page.
    // No allocation or extra scratch is required to append the tail.
    const int base=stamps.allocated*PerPage;
    stamps.collectTail();
    for(int i=TailStart;i<last;++i){
      const int src=base+(i-TailStart);
      auto& dst=stamps[used];
      if(used!=src)std::memcpy(&dst,&stamps[src],sizeof dst);
      ++used;
      if(nativeMasks)indexNative(dst.low,dst.high);
      else indexFacet(dst.low,dst.high,m.out[SpanBase+i-TailStart]);
    }
    const int room=std::min(lines,MaxLines-count);
    std::memcpy(m.lines+count*Memory::LineWords,m.glow,room*sizeof(Line));
    count+=room;a.stats.overflow+=lines-room;
    if(facetRows)balanceFacets();
  }
  bool stageHull(int step){
    if(a.faceMode<6||(div==1&&!nativeGarden)||!overlap||!bins||replayFrom>=0)return false;
    // Submission is complete. No more lines can be appended until
    // the next frame, and the projection cache lives in the depth tail.
    // Skip all four carried rows in the Native lookahead. The next
    // source row starts at index zero in both scratch arrays.
    const int words=(nativeGarden?step:step+4)*width;
    if(words>NextStrip::Capacity||(!a.bandDepth&&stamps.constrained)||(MaxLines-count)*Memory::LineWords<words)return false;
    if(!a.bandDepth&&!stamps.ahead){
      stamps.ahead=new(std::nothrow) NextStrip;
      if(!stamps.ahead)stamps.constrained=true;
    }
    if(!a.bandDepth&&!stamps.ahead)return false;
    partner->hullDepth=a.bandDepth?a.bandDepth:stamps.ahead->depth;
    partner->hullColor=m.lines+count*Memory::LineWords;
    // A lookahead has 16 fresh depth rows, while the colour buffer
    // also needs a prefix for bloom. Reserve it only if the line tail
    // has room. Both the line pitch and a native row are word-aligned.
    static_assert(offsetof(Memory,lines)%4==0&&Memory::LineWords%2==0);
    exchange=partner->exchange=nativeGarden&&a.exchangeHull&&a.nativeFinish&&a.bandDepth&&
      (MaxLines-count)*Memory::LineWords>=words+4*width;
    if(exchange)partner->hullColor+=4*width;
    partner->bins=bins;partner->stride=stride;partner->projections=projections;
    partner->cached=cached;partner->overlap=overlap;partner->hidden=hidden;
    partner->aheadStep=step;
    return true;
  }
  void exchangeRows(){
    // Joined on the preceding strip. Both producers draw into the
    // completed lookahead. The worker's next hull owns the other pair.
    // Rebase fresh rows to zero so we never need to index before the
    // 16-row depth allocation. guards() restores the colour prefix.
    std::swap(m.depth,partner->hullDepth);
    auto* next=m.color+4*width;
    m.color=partner->hullColor;
    partner->hullColor=next;
    m.glow=m.glowBase+4*width;
    first=firstNew;
  }
  void nextHull(){
    hullStart=clockUs();
    const int base=aheadBand*aheadStep;
    firstNew=base+2;first=nativeGarden?firstNew:base-2;
    end=std::min(height,base+aheadStep+2);
    std::fill_n(hullDepth,(end-first)*width,uint16_t(0));
    visibility(aheadBand,aheadStep);
    hullDone=clockUs();
  }
  void startHull(int band){
    partner->aheadBand=band;
    crew->begin([](void* p){static_cast<Renderer*>(p)->nextHull();},partner);
  }
  // GCC puts template specializations in flash. Concrete IRAM entry
  // points keep the common facet and color kernels resident on both cores.
  // Four rows of m.out remain free after hull classification and lighting.
  // Native compositing reuses them after band 13. Scan band 14 directly.
  static constexpr int IndexedBands=14, StrokeWords=90;
  static_assert(4*Span+IndexedBands*StrokeWords<=8*Span);
  uint16_t* strokeList(int band){return m.out+4*Span+band*StrokeWords;}
  void ATLAS_HOT indexStrokes(){
    for(int j=0;j<IndexedBands;++j)strokeList(j)[0]=0;
    for(int i=0;i<count;++i){
      const auto* p=m.lines+i*Memory::LineWords;
      const int lo=int16_t(p[1]),hi=int16_t(p[3]);
      // Later bands start at base+2. Include secondary strokes from
      // the preceding row in their original draw order.
      int start=std::max(0,(std::min(lo,hi)-2)/NativeRows);
      int stop=std::min(IndexedBands-1,std::max(0,(std::max(lo,hi)-1)/NativeRows));
      for(int j=start;j<=stop;++j){
        auto* list=strokeList(j);
        if(list[0]<StrokeWords-1){++list[0];list[list[0]]=uint16_t(i);}
      }
    }
  }
  void ATLAS_HOT frontFacet(const Stamp& s){facet<true>(s);}
  // Monsoon's tall, fluted trunks and the far bank put many narrow
  // plates behind the opaque hull. Test each projected stamp once per
  // job against the farthest hull sample in each four-column block.
  // The two jobs own disjoint rows, even during a chained hull exchange.
  // Depth zero (a gap) always keeps the drawing path alive.
  static constexpr int CrownGroups=Span/4;
  void ATLAS_HOT crownBounds(uint16_t* floor)const{
    std::fill_n(floor,width/4,uint16_t(65535));
    for(int y=firstNew;y<end;++y){
      const auto* z=m.depth+(y-first)*width;
      for(int i=0;i<width/4;++i,z+=4)
        floor[i]=std::min(floor[i],std::min(std::min(z[0],z[1]),std::min(z[2],z[3])));
    }
  }
  static bool ATLAS_HOT behindCrown(const Stamp& s,const uint16_t* floor,int groups){
    int lo,hi,nearestQ=std::max(s.q[0],s.q[1]);
    if(s.n==2){
      // The independent truncated centre and half-width each have less
      // than a subpixel of error. Include both sides and a guard.
      lo=(std::min(s.x[0]-s.q[2],s.x[1]-s.q[3])-4)>>5;
      hi=(std::max(s.x[0]+s.q[2],s.x[1]+s.q[3])+4)>>5;
    }else{
      if(s.n>4)return false; // clipped extra corners live in another page
      lo=std::min(std::min(s.x[0],s.x[1]),s.x[2]);
      hi=std::max(std::max(s.x[0],s.x[1]),s.x[2]);
      nearestQ=std::max(nearestQ,int(s.q[2]));
      if(s.n==4){
        lo=std::min(lo,int(s.x[3])); hi=std::max(hi,int(s.x[3]));
        nearestQ=std::max(nearestQ,int(s.q[3]));
      }
      // Include the group containing the right endpoint. Sixteen-bit
      // subpixel interpolation cannot round outward by a whole column.
      lo>>=s.shift+2;hi>>=s.shift+2;
    }
    // Vertex depth is <=62501. One binary32 addition rounds by at
    // most 1/512 in this range. Even 320 accumulated steps plus the
    // two endpoint interpolations fit well inside four depth units.
    hi=std::min(hi,groups-1);
    for(int i=std::max(0,lo);i<=hi;++i)if(floor[i]<nearestQ+4)return false;
    return true;
  }
  void ATLAS_HOT gardenFacets(){
    int start=0;
    const bool crown=w.wing==7&&directTrim&&a.fastHull&&used>=256;
    uint16_t floor[CrownGroups];
    if(crown)crownBounds(floor);
    auto renderStamp=[&](const Stamp& s){
      if(s.low<end&&s.high>firstNew&&(!crown||!behindCrown(s,floor,width/4)))frontFacet(s);
    };
    if(nativeMasks){
      const auto* words=nativeMasks+((first+2)/NativeRows)*MaskWords;
      for(int j=0;j<MaskWords && j*16<used;++j){
        if(!(j&7))service();
        unsigned bits=words[j];
        while(bits){
#if defined(__GNUC__)
          const int i=j*16+__builtin_ctz(bits);
#else
          int i=j*16;
          while(!(bits&(1u<<(i-j*16))))++i;
#endif
          bits&=bits-1;
          const auto& s=stamps[i];
          renderStamp(s);
        }
      }
      start=MaskWords*16;
    }
    if(facetRows){
      const auto* list=facetList((first+2)/facetStep());
      const int n=list[0];
      for(int j=0;j<n;++j){
        if(!(j&63))service();
        const auto& s=stamps[list[j+1]];
        renderStamp(s);
      }
      // A full list is still a sorted prefix. Scan only its omitted tail.
      if(n<ListWords-1)return;
      start=list[n]+1;
    }
    for(int i=start;i<used;++i){
      if(!(i&127))service();
      const auto& s=stamps[i];
      renderStamp(s);
    }
  }
  void ATLAS_HOT tunedShade(int band){shade<true>(band);}
  void gardenShade(){tunedShade(0);}
  // Facets, their winning surface colours and the local light depend on
  // at most two adjacent rows. One hand-off per strip keeps these rows
  // on the same core, without waiting between all three stages.
  int lendRows=0;
  uint32_t rowsDone=0,hullStart=0,hullDone=0;
  uint32_t facetsDone=0,shadeDone=0;
  void ATLAS_HOT gardenRows(){
    gardenFacets();
    facetsDone=clockUs();
    gardenShade();
    shadeDone=clockUs();
    // nextHull resets the worker bounds after mark() releases the rows.
    if(helper)end-=lendRows;
    lighting();
    rowsDone=clockUs();
    if(helper&&aheadBand){
      // Release just the finished rows. The main core can now draw lines,
      // bloom and send them. The worker moves to disjoint hull scratch
      // immediately, even if the main core is still finishing its rows.
      crew->mark();
      nextHull();
    }
  }
  template<void (Renderer::*pass)()> void both(int cut=-1){
    int last=end;
    int mid=cut<0?firstNew+((end-firstNew)/4)*2:cut;
    if(!partner||replayFrom>=0||mid<=firstNew||mid>=last){(this->*pass)();return;}
    partner->first=first;
    partner->firstNew=mid;
    partner->end=last;
    end=mid;
    crew->begin([](void* p){(static_cast<Renderer*>(p)->*pass)();},partner);
    (this->*pass)();
    waitForRows();
    end=last;
  }
#endif
  void draw(Sink sink,void* context){
#if defined(ATLAS_HANDHELD)
    uint32_t stamp=clockUs();
    auto elapsed=[&](uint32_t& phase){
      const uint32_t now=clockUs();
      phase+=now-stamp;stamp=now;
    };
#endif
    a.stats.overflow=0;
    if(!w.wing)stamps.clear();
#if defined(ATLAS_HANDHELD)
    else if(!partner||a.faceMode<9||(!facetRows&&!nativeMasks)||w.feet<4||stamps.constrained)stamps.collectTail();
#endif
    mesh();palette();
    const uint32_t saved=w.tick;w.tick=a.artTime;
    if(!w.wing)drawArt(w,div==1?2:div==2?1:0,a.style,emit,this);
#if defined(ATLAS_HANDHELD)
    bool pipeline=false;
    uint8_t lower[(MaxFaces+7)/8];
    prepareLampColumns();
    if(partner){
      if(a.faceMode>=9&&(facetRows||nativeMasks)&&w.feet>=4&&!a.bandDepth&&!stamps.ahead&&!stamps.constrained)
        stamps.ahead=new(std::nothrow) NextStrip;
      splitRig=partner->splitRig=(w.wing==1||(w.wing==7&&a.fastHull))&&a.faceMode>=9&&(facetRows||nativeMasks)&&w.feet>=4&&(a.bandDepth||stamps.ahead)&&stamps.reserveTail();
      // Fittings only read the world and write lines and paged stamps.
      // The foreground projects the hull while that work is under way.
      crew->begin([](void* p){
        auto& r=*static_cast<Renderer*>(p);
        const auto t=clockUs();
        r.basis();
        r.rig(false);
        r.rigTime=clockUs()-t;
      },partner);
    }else
#endif
    {
      if(w.city&&(w.wing||w.z>39))rig(false);
      w.tick=saved;
      a.stats.segments=count;
#if defined(ATLAS_HANDHELD)
      // Serial draws finish submitting here. The worker path records
      // the same counters below, after the first strip joins the worker.
      a.cachedFacets=used;a.replayed=replayFrom>=0;
#endif
    }
    a.stats.faces=m.faceCount;
    // Strips overlap for bloom, and the 3x tier crops the last repeated sample.
#if defined(ATLAS_HANDHELD)
    const int step=facetStep();
    prepare(step);
    elapsed(a.timing.setup);
#else
    const int step=div==2?28:24;
#endif
    for(int base=0,band=0;base<height;base+=step,++band){
#if defined(ATLAS_HANDHELD)
      if(exchange){
        // Bloom reads glow without modifying it. Carry directly from
        // the preceding tail once the display has consumed its colours.
        const int last=end-first-4;
        std::memcpy(m.glow,m.glow+last*width,4*width);
        std::memcpy(m.glowPairs,m.glowPairs+last,4*sizeof m.glowPairs[0]);
      }
#endif
      first=std::max(0,base-2);end=std::min(height,base+step+2);
      int size=width*(end-first);
      if(!w.city)std::fill_n(m.color,size,a.style==Neon?rgb(8,6,24):rgb(23,35,51));
#if defined(ATLAS_HANDHELD)
      const int skipGlow=exchange?4:0;
      if(!splitRig)std::fill(m.glow+skipGlow*width,m.glow+size,uint8_t(0));
#else
      std::fill_n(m.glow,size,uint8_t(0));
#endif
#if defined(ATLAS_HANDHELD)
      if(nativeGarden&&a.nativeFinish)std::memset(m.glowPairs+skipGlow,0,sizeof m.glowPairs[0]*(end-first-skipGlow));
      else if(sparse)std::fill_n(m.liveGlow,end-first,0u);
      if(!pipeline)
#endif
        std::fill_n(m.depth,size,uint16_t(0));
#if defined(ATLAS_HANDHELD)
      bool together=false,chained=false;
      if(fast){
        firstNew=first+(overlap&&band?4:0);
        if(!exchange&&firstNew!=first)std::fill_n(m.depth,4*width,uint16_t(65535));
        if(exchange)exchangeRows();
        else if(pipeline){
          // Lines, bloom and display submission for the preceding strip
          // finished before handing these rows back to the main core.
          const int skip=4*width;
          if(size>skip){
            const size_t bytes=(size-skip)*sizeof(uint16_t);
            const int source=nativeGarden?0:skip;
            const auto copy=clockUs();
            std::memcpy(m.depth+skip,partner->hullDepth+source,bytes);
            std::memcpy(m.color+skip,partner->hullColor+source,bytes);
            a.timing.copyUs+=clockUs()-copy;
          }
        }else visibility(band,step);
        service();
        elapsed(a.timing.visibility);
        if(partner&&!band){
          a.timing.firstHull=a.timing.visibility;
          if(splitRig)machinery();
          const auto wait=clockUs();
          a.timing.mainRig=wait-stamp;
          waitForRows();
          const auto joined=clockUs();
          a.timing.join=joined-wait;
          a.timing.rig=partner->rigTime;
          if(splitRig){
            combineRig();
            std::fill_n(m.glow,size,uint8_t(0));
            // Both cores scan beyond the last indexed ID if a strip's
            // list fills. The merged tail belongs to that scan too.
            partner->used=used;
          }
          else{count=partner->count;used=partner->used;replayFrom=partner->replayFrom;}
          a.timing.merge=clockUs()-joined;
          w.tick=saved;
          a.stats.segments=count;
          a.cachedFacets=used;a.replayed=replayFrom>=0;
          a.stagedHull=pipeline=stageHull(step);
          elapsed(a.timing.setup); // only the exposed part of fitting preparation
        }
        // If the very same ship view already reached the panel at Half or
        // Third, a new finger can also preempt the expensive idle refinement.
        // Its partial native visibility list must never be used as a cache.
        if((cached||refining) && pending && div==1 && a.quality==Auto){
          if(refining)m.resident=false;
          yielded=true;
          return;
        }
        if(earlySteel){
          if(!steelCache||!band){
            arch(16,20,21);arch(16,26,27);
          }else{
            for(int i=0;i<plateCount;++i){
              const auto* data=steelCache+i*PlateWords;
              if(data[0]>=end||data[1]<=firstNew)continue;
              Plate s;
              std::memcpy(&s,data,sizeof s);
              cover(s.poly,s.n,s.lo,s.hi,s.seam,s.flange,s.underside,s.color);
            }
          }
          service();
          elapsed(a.timing.arches);
        }
        if(earlyGarden){
          // Moving garden views can retain the complete geometric mask.
          // A stationary repeat then visits extra fully hidden quads,
          // without requiring a bitset write per covered fitting pixel.
          behindTrim=bins&&!cached&&!directTrim?bins+band*stride:nullptr;
          if(behindTrim)std::memset(behindTrim,0,stride);
          if(partner){
            partner->behindTrim=behindTrim?lower:nullptr;
            if(behindTrim)std::memset(lower,0,stride);
          }
          together=partner&&a.faceMode>=7&&replayFrom<0;
          if(together){
            // Use even splits to keep each 2x2 light anchor with its
            // neighbours. Limit the effect of foliage on shader balance.
            const int n=end-firstNew;
            int half=n/2;
            if(facetRows&&n>=12){
              const int weighted=facetRows[firstNew]-firstNew;
              if(weighted>0)half+=(weighted-half)/3;
            }
            const int cut=firstNew+(half&~1);
            chained=(a.tuning&1)&&pipeline&&base+step<height&&cut>firstNew&&cut<end;
            partner->aheadBand=chained?band+1:0;
            int lend=0;
            if(chained&&nativeGarden&&a.handoff&&end-cut>=4){
              lend=2;
              if(a.balance)lend=std::min(end-cut,2*(1+a.pairShift[band]));
              a.timing.pairs+=lend/2;
            }
            partner->lendRows=lend;
            partner->facetsDone=partner->shadeDone=stamp;
            both<&Renderer::gardenRows>(cut);
            // Report wall time between the two cores' last completions
            // at each stage. Unsigned deltas survive a micros() wrap.
            const auto trim=std::max(facetsDone-stamp,partner->facetsDone-stamp);
            const auto shaded=std::max(shadeDone-stamp,partner->shadeDone-stamp);
            a.timing.arches+=trim;a.timing.shade+=shaded-trim;
            stamp+=shaded;
            const int32_t lag=int32_t(partner->rowsDone-rowsDone);
            if(lag>0)a.timing.rowWait+=unsigned(lag);
            // mark() handed back the shaded tail with the finished strip.
            // Worker hull scratch is disjoint. Use only main-core bounds
            // and keep 2x2 anchors whole, including the worklight pass.
            if(lend){
              const int start=firstNew;
              firstNew=end-lend;
              lighting();
              firstNew=start;
            }
            elapsed(a.timing.sky);
          }else{
            both<&Renderer::gardenFacets>(facetRows?facetRows[firstNew]:-1);
            if(replayFrom>=0){w.tick=a.artTime;rig(true);w.tick=saved;}
            elapsed(a.timing.arches);
          }
        }
        if(partner){
          if(!together)both<&Renderer::gardenShade>();
          // Animated facets can uncover a different winner next frame.
          // Combine two private bitsets only after all writes have stopped.
          if(behindTrim)for(int j=0;j<stride;++j)behindTrim[j]|=lower[j];
        }else if(a.faceMode>=3)tunedShade(band);
        else shade<false>(band);
        elapsed(a.timing.shade);
      }else
#endif
      for(int i=0;i<m.faceCount;i++){
        Face& g=m.faces[i];
        if(band && ((g.bands>>4)>band || (g.bands&15)<band))continue;
        if(const auto* def=surface(g.mat&15))face<true>(g,band,step,def);
        else face<false>(g,band,step,nullptr);
      }
      if(w.city){
        if(w.wing){
#if defined(ATLAS_HANDHELD)
          if(!earlyGarden)
#endif
          {
            for(int i=0;i<used;++i)finalFacet(stamps[i]);
            if(replayFrom>=0){w.tick=a.artTime;rig(true);w.tick=saved;}
          }
        }
#if defined(ATLAS_HANDHELD)
        else if(!earlySteel)
#else
        else
#endif
        {arch(16,20,21);arch(16,26,27);}
#if defined(ATLAS_HANDHELD)
        service();
        if(fast){
          elapsed(a.timing.arches);
          a.timing.faces=a.timing.visibility+a.timing.shade+a.timing.arches;
        }else elapsed(a.timing.faces);
#endif
        if(w.wing){
#if defined(ATLAS_HANDHELD)
          if(earlyGarden){if(!together)both<&Renderer::lighting>();}
          else
#endif
          {
            for(int i=0;i<size;i++)if(!m.depth[i])m.color[i]=0x08a3;
            lighting();
          }
        }else backdrop();
      }
#if defined(ATLAS_HANDHELD)
      if(w.city)elapsed(a.timing.sky);
      else elapsed(a.timing.faces);
      // Band zero built all strip masks and projections. The next hull
      // reads those immutable entries, never this strip or the SPI buffer.
      const bool next=pipeline&&base+step<height;
      if(next&&!chained)startHull(band+1);
#endif
#if defined(ATLAS_HANDHELD)
      if(sparse){
        // Only unpack a line if it can reach this strip. The secondary
        // stroke can extend one row below its endpoints. Carried guard
        // rows already have their complete lines from the preceding pass.
        static_assert(offsetof(Line,y)==2&&offsetof(Line,Y)==6);
        int start=0;
        if(nativeGarden&&a.nativeFinish&&(a.perfMask&16)&&band<IndexedBands){
          if(!band)indexStrokes();
          const auto* list=strokeList(band);
          const int n=list[0];
          for(int j=1;j<=n;++j)segment(m.getLine(list[j]));
          // A full list covers a prefix. Scan only the remainder.
          start=n==StrokeWords-1?list[n]+1:count;
        }
        for(int i=start;i<count;i++){
          const auto* p=m.lines+i*Memory::LineWords;
          const int lo=int16_t(p[1]),hi=int16_t(p[3]);
          if(std::max(lo,hi)<firstNew-1||std::min(lo,hi)>=end)continue;
          segment(m.getLine(i));
        }
      }else
#endif
        for(int i=0;i<count;i++)segment(m.getLine(i));
#if defined(ATLAS_HANDHELD)
      if(overlap)guards();
      elapsed(a.timing.lines);
#endif
#if defined(ATLAS_HANDHELD)
      // Both halves read the same immutable glow guards, and write
      // disjoint colours. Restore the whole strip bounds for the kernel.
      if(!next&&partner&&end-first>=12&&a.style!=Stone){
        partner->first=first;partner->end=end;
        crew->begin([](void* arg){
          auto& row=*static_cast<Renderer*>(arg);
          row.bloom((row.end-row.first)/2);
        },partner);
        bloom(0,(end-first)/2);
        waitForRows();
      }else
#endif
      bloom();
#if defined(ATLAS_HANDHELD)
      elapsed(a.timing.glow);
#endif
      const int W=a.width(),last=std::min(a.height(),(base+step)*div);
      for(int y=base*div;y<last;y+=8){
        const int rows=std::min(8,last-y);
#if defined(ATLAS_HANDHELD)
        // The four-row colour prefix has already been saved. A prompt
        // can now write the finished rows in place before the panel sink.
        if(fast&&(w.wing==1||nativeGarden)&&div==1&&(a.perfMask&16)&&(exchange||y+rows<=a.height()-29)){
          auto* pixels=m.color+(y-first)*width;
          if(y+rows>a.height()-29)a.overlay(y,rows,pixels);
          sink(context,y,rows,pixels);
          continue;
        }
        // A sink that composites prompts in wire order can take every
        // row. Other scaled sinks still leave the final 29 rows here.
        if(fast&&a.faceMode>=6&&div>1&&a.submitScaled&&(a.scaledPrompt||y+rows<=a.height()-29)){
          a.submitScaled(context,y,rows,m.color+(y/div-first)*width,div);
          continue;
        }
#endif
        for(int k=0;k<rows;k++){
          const uint16_t* src=m.color+((y+k)/div-first)*width;
          uint16_t* dst=m.out+k*W;
          if(div==1)std::memcpy(dst,src,W*2);
          else if(k&&((y+k)%div))std::memcpy(dst,dst-W,W*2);
#if defined(ATLAS_HANDHELD)
          else if(fast && div==2){
            for(int x=0;x<W;x+=2)dst[x]=dst[x+1]=src[x>>1];
          }
          else if(fast && div==3){
            int x=0;
            for(;x+2<W;x+=3)dst[x]=dst[x+1]=dst[x+2]=*src++;
            for(;x<W;x++)dst[x]=*src;
          }
#endif
          else for(int x=0;x<W;x++)dst[x]=src[x/div];
        }
        a.overlay(y,rows,m.out);
        sink(context,y,rows,m.out);
      }
#if defined(ATLAS_HANDHELD)
      if(fast && a.flushBand)a.flushBand();
      elapsed(a.timing.submit);
      if(next){
        const uint32_t submitted=stamp;
        waitForRows();
        elapsed(a.timing.visibility); // just the exposed wait
        a.timing.hullWait+=stamp-submitted;
        a.timing.hullUs+=partner->hullDone-partner->hullStart;
        const int32_t skew=int32_t(partner->hullDone-submitted);
        if(skew<0)a.timing.earlyUs+=uint32_t(-skew);
        if(chained&&nativeGarden&&a.handoff&&a.balance){
          // The panel core may take every remaining pair, leaving the
          // worker free to start the next hull as soon as shading ends.
          // Never hand a pair back to a worker already late on lighting.
          // A pair shifts work in both directions, so retain a dead band.
          static_assert(NativeBands-1==sizeof a.pairShift);
          auto& adjust=a.pairShift[band];
          const int32_t lightLag=int32_t(partner->rowsDone-rowsDone);
          if(skew>260&&adjust<3)++adjust;
          else if(skew < -530&&adjust>-1&&lightLag<=0)--adjust;
        }
      }
#endif
    }
  }
};
}
#if defined(ATLAS_HANDHELD)
unsigned workerMargin(){return crew?crew->margin():0;}
// Verify the exact FP instruction path on the target as well as the final
// pixels. Exercise both signs and the edge endpoints, including zero.
bool checkProjectionMath(){
  uint32_t bits=17;
  for(unsigned i=0;i<65536;i++){
    bits=bits*1664525u+1013904223u;
    const int d=int(bits>>16)-32768;
    const float denominator=float(d?d:-1)/64.f;
    const float numerator=i%8==0?1.f:i%8==1?0.f:i%8==2?denominator:float(int(bits&65535)-32768)/256.f;
    volatile float expected=numerator/denominator;
    float test=Renderer::quotient(numerator,denominator),reference=expected;
    if(std::memcmp(&test,&reference,sizeof(float)))return false;
  }
  return true;
}
#endif
void releaseFittings(){Renderer::pool().clear();}
#if defined(ATLAS_SECTOR)
// A field visit is exclusive with a regular draw. Retire the cave view
// before lending the inactive depth strip to a local sector renderer.
uint16_t* sectorScratch(){
  if(surveyBuffer){
    surveyBuffer->~Frame();
    mem=new(static_cast<void*>(surveyBuffer)) Memory;
    surveyBuffer=nullptr;
  }
  static_assert(sizeof mem->depthBase>=8960*sizeof(uint16_t));
  mem->resident=false;
  return mem->depthBase;
}
#endif
bool initRenderer(){if(surveyBuffer)return true;if(!mem)mem=new(std::nothrow) Memory;return mem!=nullptr;}
size_t rendererBytes(){return sizeof(Memory);}
void App::render(Sink sink,void* context){
#if defined(ATLAS_HANDHELD)
  timing={};assisted=stagedHull=replayed=false;cachedFacets=0;
#if !defined(ARDUINO)
  cardCount=triangleCount=0;
  std::fill_n(cardHits,320,uint16_t(0));
#endif
#endif
  if(!sink||!initRenderer())return;
#if defined(ATLAS_HANDHELD)
  if(world.wing==1||world.wing>=4){
    static StripWorker worker;
    crew=&worker;
  }
#endif
  if(world.wing==4&&!menu&&!map&&!journal){
    if(!surveyBuffer){
      mem->~Memory();
      surveyBuffer=new(static_cast<void*>(mem)) deep::Frame;
      mem=nullptr;
    }
#if defined(ATLAS_HANDHELD)
    assisted=handheld&&crew->ready();
#endif
    stats.divisor=divisor();
    deep::View(*surveyBuffer,*this,stats.divisor).draw(sink,context);
    return;
  }
  if(surveyBuffer){
    surveyBuffer->~Frame();
    mem=new(static_cast<void*>(surveyBuffer)) Memory;
    surveyBuffer=nullptr;
  }
  if(menu||map||journal){
#if defined(ATLAS_HANDHELD)
    mem->resident=false;
    const uint32_t start=clockUs();
#endif
    stats.faces=stats.segments=stats.overflow=0;
    for(int y=0;y<height();y+=8){
      overlay(y,8,mem->out);
      sink(context,y,8,mem->out);
    }
#if defined(ATLAS_HANDHELD)
    timing.submit=clockUs()-start;
#endif
    stats.frames++;
    return;
  }
#if defined(ATLAS_HANDHELD)
  // The previous render could have yielded on either pair, and its
  // panel buffer need not exist any more.
  mem->depth=mem->depthBase;mem->color=mem->colorBase;mem->glow=mem->glowBase;
#endif
  const int d=divisor();
  stats.divisor=d;
  Renderer r(*this,d);
#if defined(ATLAS_HANDHELD)
  if(r.fast && faceMode>=5 && (world.wing==1||world.wing>=5)){
    assisted=crew->ready();
  }
  if(assisted){
    Renderer other(*this,d);
    other.helper=true;
    r.partner=&other;
    r.draw(sink,context);
  }else
#endif
  r.draw(sink,context);
#if defined(ATLAS_HANDHELD)
  if(r.yielded){++idleYields;return;}
#if !defined(ARDUINO)
  for(int i=0;i<cachedFacets;++i){
    const auto& item=r.stamps[i];
    if(item.n==2)++cardCount;
    else triangleCount+=item.n-2;
  }
#endif
#endif
  stats.frames++;
}
}
