#pragma once
#include <cstdint>
#include <cstddef>

namespace atlas {
constexpr int Areas=8, SaveSize=128;
enum Style : uint8_t { Stone, Neon, Hybrid };
enum Quality : uint8_t { Auto, Third, Half, Native };
enum Material : uint8_t { Air, Rock, Tile, Brass, Rib, Dormant, Power, Copper, Glass, Path, Dark, Moss };
enum Object : uint8_t { Torus, Organ, Loom, Bloom, Harp, Ribbon, Ziggurat, Crown, Rosette, Waves, Lotus, Tower, Spire, Gate, Bridge, Lamp, Orrery };
enum Use : uint8_t { None, Ladder, Switch, Exit, Archive, Blocked, Lift, Conduct, Hatch };
struct Vec {float x,y,z;};
struct Feature { Object kind; Vec pos; float scale; uint8_t variant; };
// Whole cells. x right, y up, z forward when yaw=0. Feet levels 1, 5 and 9.
struct Trigger { Use kind; Vec pos; uint8_t id; };
struct Input {
  float drive=0,turn=0,strafe=0,look=0; // [-1,1], positive forward, yaw right, right, pitch up
  bool action=false,recover=false;
};
struct World {
  bool city=false,cityPower=false;
  uint8_t cityNotes=0,wing=0,systems=0;
  bool driveOnline=false; // Last Watch is visit-local, outside the three saved systems.
  bool shipActive()const{return wing>=5?driveOnline:wing && (systems&(1u<<(wing-1)));}
  bool lastWatch();
  bool visitField(int sector);
  void cycleLock();
  bool berth(int sector,int door=0);
  int hatch()const;
  const char* destination()const;
  const char* deck()const;
  int extent(int axis)const{return axis==0?32:axis==1?(city?20:12):(city?56:32);}
  uint8_t cells[32*20*56/2]{};
  uint8_t cell(int px,int y,int pz)const {
    if(unsigned(px)>=32||unsigned(pz)>=unsigned(extent(2))||unsigned(y)>=unsigned(extent(1)))return Air;
    unsigned i=unsigned((y*extent(2)+pz)*32+px);
    return (cells[i/2]>>((i&1)*4))&15;
  }
  void set(int px,int y,int pz,int m) {
    if(unsigned(px)>=32||unsigned(pz)>=unsigned(extent(2))||unsigned(y)>=unsigned(extent(1)))return;
    unsigned i=unsigned((y*extent(2)+pz)*32+px),s=(i&1)*4;
    cells[i/2]=uint8_t((cells[i/2]&~(15u<<s))|((m&15)<<s));
  }
  Feature features[32]{}; int featureCount=0;
  Trigger triggers[24]{}; int triggerCount=0;
  float x=0,feet=1,z=0,yaw=0,pitch=0,speed=0; // radians, eye = feet + 1.43
  uint32_t tick=0,seed=1,revision=0,geometry=0; // revision requests save, geometry invalidates mesh
  uint8_t area=0,restored[Areas]{},discovered[Areas]{},visited=0;
  bool climbing=false,finale=false;
  uint8_t seen[4][224]{}; // current area's per-floor fog, bit (z*32+x)
  struct Expedition {
    Vec position,safe;
    float yaw,pitch,safeYaw,safePitch;
    uint8_t seen[3][128];
  } expedition{};
  bool blackwater();
  bool cityTrip(); // toggle the optional unsaved district
  bool lockedLift()const;
  char message[48]{}; uint32_t messageTicks=0;
  // world.cpp implements these. init resets campaign, jump preserves progress.
  void init(uint32_t newSeed=1);
  void jump(int destination);
  void step(Input input);
  Use nearby()const;
  bool attuned(int district)const;
  int harmonies()const;
  void save(uint8_t out[SaveSize])const;
  bool load(const uint8_t in[SaveSize]);
  // WORLD_EXTRA
  bool stand(float px,float py,float pz,bool support=true)const;
  void rebuild(); // materialize the current area from seed and progress
  void checkpoint();
  Vec safe{};
  float safeYaw=0,safePitch=0,climbTo=0;
  uint16_t contacts=0;
};
const char* areaName(int area);
enum Ink : uint8_t { Aqua, Amber, Pink, Violet, Ice, Lime, Red, Gold };
using LineFn=void(*)(void*,Vec,Vec,Ink,uint8_t energy,uint8_t width);
// energy 1..15, width 1..3 native pixels, detail 0..2 (aim 300/650/1100 lines).
void drawArt(const World&,int detail,Style mode,LineFn,void*);

struct Stats { uint32_t faces=0,segments=0,overflow=0,dropped=0,frames=0; int divisor=0; };
#if defined(ATLAS_HANDHELD)
unsigned workerMargin();
bool checkProjectionMath();
struct NativeTables;
namespace botany { struct Raster; }
const botany::Raster* prepareWeavePlants(void* alignedStorage);
const NativeTables* prepareNativeTables(void* alignedStorage);
struct HandheldTiming {
  uint32_t setup,faces,sky,lines,glow,submit,visibility,shade,arches;
  // Overlapping diagnostics. Never add these to the phase totals.
  uint32_t firstHull,rig,mainRig,join,merge,wireWait,wireDrain;
  uint32_t copyUs,hullUs,hullWait,rowWait,earlyUs,pairs;
};
#endif
bool initRenderer();
void releaseFittings();
size_t rendererBytes();
using Sink=void(*)(void*,int y,int rows,const uint16_t* pixels); // host-endian RGB565, full-width, synchronous
struct App {
#if defined(ATLAS_HANDHELD)
  bool handheld=true;
  bool stableGrowth=true; // same plant groups in motion and at rest
  bool extendedGrowth=true; // separate distance comparison with the first sampling build
  // Each path has a same-binary control for motion traces. This mask
  // belongs to the renderer and is never serialized with the expedition.
  // 1 leaf bounds, 2 Auto lights, 4 span edges, 8 visibility marks,
  // 16 display staging, 32 nearest-level Oxide texture fetch.
  static constexpr uint8_t PerfDefault=63;
  uint8_t perfMask=PerfDefault;
  // 1 chained worker, 2 lighting, 4 shading, 8 fittings,
  // 16 experimental 44-row transfers, 32 hull visibility,
  // 64 spillway on the worker, 128 clip long strokes to the strip.
  static constexpr uint8_t TuneDefault=239;
  uint8_t tuning=TuneDefault;
  // Session-only: overlap final Weave transfer, direct light, packed
  // lighting blocks, optional split Weave transfer.
  static constexpr uint16_t PipelineDefault=32767;
  bool exchangeHull=(PipelineDefault&2048)!=0,fastHull=(PipelineDefault&4096)!=0;
  bool fastLamp=(PipelineDefault&8192)!=0,balance=(PipelineDefault&16384)!=0;
  // Adjustment in pairs relative to lending one to the panel core.
  // Only used by the chained landscape Native garden, never saved.
  int8_t pairShift[14]{};
  bool tableCache=(PipelineDefault&1024)!=0;
  // Landscape Native only. These 40 lines fit between outgoing pixels
  // and the worker's depth strip. Null on smaller displays or buffers.
  static constexpr int TableWords=40*320;
  const NativeTables* nativeTables=nullptr;
  // Half Weave can use the last 16 spare rows for just the cutouts.
  static constexpr int PlantWords=16*320;
  const botany::Raster* weavePlants=nullptr;
  bool nativeLight=(PipelineDefault&64)!=0,nativeTrim=(PipelineDefault&128)!=0;
  bool nativeSurface=(PipelineDefault&256)!=0,nativeFinish=(PipelineDefault&512)!=0;
  bool handoff=(PipelineDefault&32)!=0; // finish the last Native light pair on the panel core
  bool runTuned=(PipelineDefault&16)!=0; // hoist shared depth terms at Native
  bool lightTuned=(PipelineDefault&2)!=0,blockTuned=(PipelineDefault&4)!=0;
  bool overlapLCD=(PipelineDefault&1)!=0,splitLCD=(PipelineDefault&8)!=0;
  void pipeline(uint16_t v){
    overlapLCD=v&1;lightTuned=v&2;blockTuned=v&4;splitLCD=v&8;runTuned=v&16;handoff=v&32;
    nativeLight=v&64;nativeTrim=v&128;nativeSurface=v&256;nativeFinish=v&512;tableCache=v&1024;
    exchangeHull=v&2048;fastHull=v&4096;fastLamp=v&8192;balance=v&16384;
  }
  unsigned pipeline()const{
    return overlapLCD+2*lightTuned+4*blockTuned+8*splitLCD+16*runTuned+32*handoff
          +64*nativeLight+128*nativeTrim+256*nativeSurface+512*nativeFinish+1024*tableCache
          +2048*exchangeHull+4096*fastHull+8192*fastLamp+16384*balance;
  }
  uint8_t flora=3; // Full, Broad, Sprig, Thicket
#if !defined(ARDUINO)
  // Host-only diagnostics: count winners before lighting and HUD. Threads
  // own disjoint sample rows. No counters or memory on the CYD.
  int cardCount=0,triangleCount=0;
  uint16_t cardHits[320]{};
#endif
  uint8_t sampling=0; // Half reconstruction in Grow Ladder
  struct RippleMask* ripple=nullptr;
  uint8_t samplePhase=0;
  bool adaptiveTurns=true; // controlled motion runs can retain the original tier schedule
  uint16_t motionRemainder=0; // microseconds between touch samples, modulo one millisecond
  uint8_t faceMode=15; // 12 even bands, 13 Native staging, 14 tint lookup, 15 panel scratch
  static constexpr int DepthWords=32*160;
  uint16_t* bandDepth=nullptr; // optional disjoint tail of the panel buffer, valid during render only
  bool assisted=false,stagedHull=false; // actual path on the last draw
  int cachedFacets=0;
  bool replayed=false;
  HandheldTiming timing{};
  bool (*service)()=nullptr; // queue samples only, return true if input is waiting
  void (*flushBand)()=nullptr; // completed band may transfer during the next draw
  bool scaledPrompt=false; // scaled sink composites the footer itself
  void (*submitScaled)(void* context,int y,int rows,const uint16_t* src,int div)=nullptr;
  uint32_t idleYields=0;
#endif
#if defined(ATLAS_SECTOR)
  bool localWalk=false;
#endif
  World world;
  Style style=Hybrid;
  Quality quality=Auto;
  uint8_t fx=1,fxMask=63; // lamps, spray, containment, optics, flowers, pollen
  uint8_t pack=0; // Classic 008, automatic by area, then the generated packs
  bool landscape=true,menu=false,map=false,journal=false,paused=false,animation=true;
  float sensitivity=1;
  Stats stats;
  int divisor()const{
    return quality==Third?3:quality==Half?2:quality==Native?1:
           (turnIdle<90?3:idle<220||held?2:1);
  }
  int width()const{return landscape?320:240;}
  int height()const{return landscape?240:320;}
  void init(Style mode=Hybrid,uint32_t seed=1);
  void pointer(bool down,int x,int y); // logical panel coordinates
  void sample(uint32_t& clockUs,uint32_t atUs,bool down,int x,int y);
  void advance(uint32_t elapsedUs,Input keys={});
  void rotate();
  int page=-1; // -2 for field visits, -1 for the district index, 0..7 for individual journal pages
  void read(int district);
  const char* hint(int district)const;
  void render(Sink,void* context);
  void overlay(int y,int rows,uint16_t* pixels,bool wirePrompt=false)const;
  void stop();
  uint32_t phase=0,idle=0,turnIdle=0,contactMs=0,artTime=0;
  bool held=false,drag=false,lookPad=false,brake=false;
  int startX=0,startY=0,lastX=0,lastY=0;
  Input finger{};
};
}
