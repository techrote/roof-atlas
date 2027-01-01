#include "atlas.h"
#include "city_motion.h"
#include "textures.h"
#include "transfer.h"
#include "sampling/stream.h"
#include "sampling/temporal.h"
#include "../tools/sampling/history.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace atlas;
namespace {
unsigned polls=0;
bool sample(){++polls;return false;}
bool waiting(){return true;}

struct Frame {
  std::array<uint16_t,320*240> pixels{};
  int width,row,scaledRows;
  const App* paired;
  unsigned first;
  static void put(void* context,int y,int n,const uint16_t* src){
    auto& f=*static_cast<Frame*>(context);
    assert(f.row==y && n>0 && n<=8 && (y+n)*f.width<=int(f.pixels.size()));
    if(!y)f.first=polls;
    std::copy_n(src,n*f.width,f.pixels.data()+y*f.width);
    f.row+=n;
  }
  static void scaled(void* context,int y,int n,const uint16_t* src,int div){
    auto& f=*static_cast<Frame*>(context);
    assert((div==2||div==3) && n>0 && n<=8 && y==f.scaledRows);
    uint16_t wire[320*8];
    if(f.paired){
      directWire(wire,f.width,y,n,src,div);
      f.paired->overlay(y,n,wire,true);
    }else expandWire(wire,f.width,y,n,src,div);
    for(int i=0;i<n*f.width;++i)
      wire[i]=uint16_t((wire[i]>>8)|(wire[i]<<8));
    put(context,y,n,wire);
    f.scaledRows+=n;
  }
  void draw(App& app,bool optimized,bool direct=true){
    polls=0;scaledRows=row=0;width=app.width();
    app.scaledPrompt=app.faceMode>=10&&direct;
    paired=app.scaledPrompt?&app:nullptr;
    app.handheld=optimized;
    app.submitScaled=direct?scaled:nullptr;
    app.timing={~0u,~0u,~0u,~0u,~0u,~0u,~0u,~0u,~0u};
    app.render(put,this);
    assert(row==app.height() && app.stats.overflow==0);
    const bool expect=direct&&optimized&&app.world.city&&app.faceMode>=6&&
                      app.stats.divisor>1&&!app.menu&&!app.map&&!app.journal;
    assert(scaledRows==(expect?(paired?app.height():(app.height()-29)/8*8):0));
    if(optimized && app.world.city && !app.menu)
      assert(first>=(app.stats.faces+127)/128 && polls>first);
    else assert(!polls);
    auto t=app.timing;
    assert(t.setup!=~0u && t.faces!=~0u && t.sky!=~0u &&
           t.lines!=~0u && t.glow!=~0u && t.submit!=~0u);
    if(optimized && app.world.city)assert(t.faces==t.visibility+t.shade+t.arches);
  }
};

// flushBand has no context argument on the device. Track exactly how many
// rows the sink received when each completed band is handed to the panel.
Frame* panel=nullptr;
int flushes=0,bandRows=0;
void flushed(){
  const int height=int(panel->pixels.size())/panel->width;
  assert(flushes*bandRows<height);
  ++flushes;
  assert(panel->row==std::min(flushes*bandRows,height));
}
bool pressAfterBand(){++polls;return flushes>0;}

void bandPreemption(Frame& live,Frame& reference){
  App a;a.init(Hybrid);a.pack=1;a.faceMode=15;
  assert(a.world.cityTrip());
  panel=&live;
  auto full=[&](Quality quality,int rows){
    a.quality=quality;bandRows=rows;flushes=0;
    auto before=a.stats.frames;
    live.draw(a,true);
    assert(a.stats.frames==before+1);
    assert(flushes==(a.height()+rows-1)/rows);
  };
  for(int wing:{0,1})for(bool landscape:{true,false}){
    if(wing!=a.world.wing)assert(a.world.berth(wing));
    a.landscape=landscape;
    a.flushBand=flushed;
    a.service=sample;
    const int nativeRows=wing&&landscape?16:24;
    full(Native,nativeRows);
    full(Half,wing&&landscape?40:56);
    if(wing&&landscape){
      // Switch band schedules at the same pose. Cached hull masks must
      // not cross the new boundaries, even with no intervening movement.
      const auto original=live.pixels;
      std::array<uint16_t,App::DepthWords+2> scratch{};
      scratch.front()=scratch.back()=0xfab2;
      a.bandDepth=scratch.data()+1;
      for(int mask:{63,0,1,16,17,63,47,111,239,255}){
        a.tuning=uint8_t(mask);
        full(Half,(mask&16)?44:40);
        assert(live.pixels==original&&a.stagedHull);
        assert(scratch.front()==0xfab2&&scratch.back()==0xfab2);
      }
      a.bandDepth=nullptr;
      full(Half,40);
      assert(live.pixels==original);
    }
    full(Third,wing&&landscape?48:72);
    full(Auto,nativeRows);

    // Only a repeated native Auto refresh may yield. A new style or
    // material pack must finish even with a press waiting after the first band.
    a.service=pressAfterBand;
    a.style=landscape?Stone:Hybrid;
    full(Auto,nativeRows);
    a.pack=landscape?0:1;
    full(Auto,nativeRows);
    const auto before=a.stats.frames,yields=a.idleYields;
    a.artTime+=11;
    flushes=live.row=0;
    a.render(Frame::put,&live);
    assert(flushes==1&&live.row==nativeRows);
    assert(a.stats.frames==before&&a.idleYields==yields+1);

    // Once input has been serviced the next refresh starts at row zero.
    a.service=sample;
    a.artTime+=7;
    full(Auto,nativeRows);
    assert(a.idleYields==yields+1);
    a.flushBand=nullptr;
    reference.draw(a,false);
    assert(live.pixels==reference.pixels);
  }
  panel=nullptr;
}

struct View {float x,y,z,yaw,pitch;};
constexpr View views[]={
  {15.5f,5,4.5f,0,.13f}, {13,5,17,.19f,.31f}, {16,5,20.95f,.71f,.75f},
  {15.4f,1,28.4f,.17f,.04f}, {15.5f,9,23.5f,.36f,.22f},
  {16.5f,13,35.5f,3.141f,.06f}, {16.5f,13,35.5f,-1.83f,-.75f}
};

// Compare the same camera and tick at either side of an Auto change.
// At these distances the old Half/Third cutoffs removed hanging leaves.
void plantContinuity(Frame& live,Frame& reference){
  constexpr View poses[]={{16.60f,5,7.61f,-.86f,.12f},{15.52f,5,3.80f,.03f,.12f}};
  App a;a.init(Hybrid);a.pack=1;a.service=sample;
  assert(motionStart(a,5)&&a.stableGrowth&&a.extendedGrowth);
  a.extendedGrowth=false; // isolate the earlier Auto detail switch from range changes
  auto& w=a.world;
  for(const auto& p:poses)for(int fx:{0,1,2}){
    assert(w.stand(p.x,p.y,p.z));
    w.x=p.x;w.feet=p.y;w.z=p.z;w.yaw=p.yaw;w.pitch=p.pitch;
    a.fx=uint8_t(fx);a.quality=Auto;a.idle=a.turnIdle=500;
    for(int div:{1,2,3}){
      if(div==2)a.idle=0;
      if(div==3)a.turnIdle=0;
      a.quality=Auto;a.stableGrowth=false;reference.draw(a,true);
      const int coarse=a.cachedFacets;
      a.stableGrowth=true;live.draw(a,true);
      assert(a.stats.divisor==div&&!a.replayed);
      if(div==1)assert(live.pixels==reference.pixels);
      else assert(a.cachedFacets>coarse&&live.pixels!=reference.pixels);
      a.quality=div==1?Native:div==2?Half:Third;
      reference.draw(a,false);
      assert(live.pixels==reference.pixels);
    }
  }
  // Before the falls come into close range, both hanging banks should
  // already have silhouettes. Preserve exact occlusion on the worker.
  w.x=15.5f;w.feet=5;w.z=4.7f;w.yaw=0;w.pitch=.12f;
  a.fx=1;a.quality=Half;
  a.extendedGrowth=false;reference.draw(a,true);
  a.extendedGrowth=true;live.draw(a,true);
  assert(reference.pixels!=live.pixels && !a.replayed);
  reference.draw(a,false);
  assert(live.pixels==reference.pixels);
  // The optional foliage methods share the same path and depth ordering.
  // Compare the foreground/worker merge with serial submission after each
  // change, including the immediate switch back to full detail.
  for(bool wide:{true,false}){
    a.landscape=wide;
    for(Quality quality:{Half,Native,Third}){
      a.quality=quality;
      int stamps=0,sprigTriangles=0,sprigCards=0;
      for(int variant:{0,1,2,3,0}){
        a.flora=uint8_t(variant);
        live.draw(a,true);
        assert(!a.replayed);
        if(!variant)stamps=a.cachedFacets;
        else assert(a.cachedFacets*10<stamps*9);
        if(variant==2){sprigTriangles=a.triangleCount;sprigCards=a.cardCount;}
        if(variant==3&&wide&&quality==Native){
          assert(a.triangleCount*4<sprigTriangles*3);
          assert(a.cardCount*2>sprigCards*3&&a.cardCount>100);
        }
        ++w.geometry;
        reference.draw(a,false);
        assert(live.pixels==reference.pixels);
      }
    }
  }
  // The previous allocation hit a replay on the sixteenth pan frame.
  App pan;pan.init(Hybrid);pan.pack=1;pan.service=sample;
  assert(motionStart(pan,6));
  pan.quality=Native;
  for(int i=0;i<24;i++){
    motionFrame(pan,6,i);live.draw(pan,true);
    assert(!pan.replayed && pan.cachedFacets<=24*64);
  }
}

// Preserve the original camera and simulation. Only the sampled tier may
// differ. Test both real finger displacement and fixed-tick control input.
void adaptiveMotion(Frame& live){
  App a;a.init(Hybrid);a.pack=1;a.service=sample;
  assert(a.adaptiveTurns && motionStart(a,5));
  auto tier=[&](int divisor){
    live.draw(a,true);
    assert(a.stats.divisor==divisor && !a.stats.dropped);
  };
  auto steer=[&](float turn,unsigned us=100000,float look=0.f){
    Input in;in.turn=turn;in.look=look;a.advance(us,in);
  };
  tier(1);
  a.pointer(true,120,120);
  a.pointer(true,139,120);a.advance(100000);tier(2); // 0.44 rad/s
  a.pointer(true,145,120);a.advance(100000);tier(2); // below entry
  a.pointer(true,146,120);a.advance(100000);tier(3); // just above entry
  a.pointer(true,140,120);a.advance(100000);tier(3); // still above exit
  a.pointer(true,139,120);a.advance(89000);tier(3);
  a.advance(1000);tier(2);
  a.pointer(false,139,120);
  a.advance(219000);tier(2);a.advance(1000);tier(1);
  a.world.yaw=3.14f;steer(.25f);assert(a.world.yaw<0);tier(2);
  a.world.yaw=-3.14f;steer(-.7f);assert(a.world.yaw>0);tier(3);
  steer(-.31f);tier(3);steer(-.20f);tier(2);
  a.sensitivity=.65f;steer(.55f);tier(2);
  a.sensitivity=1.5f;steer(.30f);tier(3);a.sensitivity=1;
  a.world.pitch=.75f;steer(0,100000,1);tier(2); // pitch stop
  steer(0,100000,-1);tier(3);
  steer(0,250000);tier(1);
  steer(.32f,100000,.65f);tier(3); // diagonal motion
  // A replayed sample without a simulation tick cannot reset the latch.
  for(int i=0;i<180;++i)steer(.1f,500);
  tier(2);
  for(int i=0;i<440;++i)steer(0,500);
  tier(1);
  for(Quality fixed:{Native,Half,Third}){
    a.quality=fixed;
    const int d=fixed==Native?1:fixed==Half?2:3;
    steer(.8f);tier(d);steer(.1f);tier(d);steer(0,250000);tier(d);
  }
  a.quality=Auto;
  a.adaptiveTurns=false;steer(.1f);tier(3);
  a.adaptiveTurns=true;steer(.1f);tier(2);
  a.handheld=false;steer(.1f);live.draw(a,false);assert(a.stats.divisor==3);
}

void motionSampling(Frame& live,Frame& reference){
  MotionOptions m;
  assert(m.parse("motion 0")&&!m.adaptive&&m.mode==-1);
  assert(m.parse("motion 11 12")&&m.route==11&&m.mode==12&&!m.adaptive);
  assert(m.parse("motion 1 14 auto")&&m.adaptive&&!m.rates);
  assert(m.parse("motion 11 14 native")&&m.quality==Native);
  assert(m.parse("motion 11 14 half")&&m.quality==Half);
  assert(m.parse("motion 11 14 third")&&m.quality==Third);
  for(const char* invalid:{"motion ","motion 11 16","motion 1 0 rates","motion 12",
                           "motion 11 02","motion 1x","motion 2 2 auto!"})assert(!m.parse(invalid));
  assert(m.parse("motion 11 14 rates")&&m.adaptive&&m.rates);
  assert(m.parse("motion 11 15 p63 native")&&m.proof&&m.tuning==63);
  assert(m.parse("motion 13 15 t0 weave")&&!m.proof&&!m.tuning&&m.sampling==2);
  assert(m.parse("motion 11 15 third")&&!m.proof&&m.quality==Third);
  assert(m.parse("motion 13 15 p255 native")&&m.proof&&m.tuning==255);
  assert(m.parse("motion 11 15 t239 weave")&&!m.proof&&m.tuning==239);
  assert(!m.parse("motion 13 15 p256 native")&&!m.parse("motion 11 15 t00 weave"));
  assert(!m.parse("motion 11 15 +64 weave")&&!m.parse("motion 11 15 t1000 native"));
  assert(!m.parse("motion 11 15 p+1 half")&&!m.parse("motion 11 15 p12"));
  assert(m.parse("motion 11 15 m0 weave")&&!m.pipeline&&!m.proof&&m.tuning==239);
  assert(m.parse("motion 13 15 k15 native")&&m.pipeline==15&&m.proof);
  assert(m.parse("motion 11 15 m7 weave")&&m.pipeline==7&&!m.proof);
  assert(m.parse("motion 11 15 m63 stride")&&m.stride&&m.pipeline==63&&m.quality==Half&&m.sampling==2);
  assert(m.parse("motion 11 15 stride1")&&m.stride&&m.quality==Native&&!m.sampling);
  assert(!m.parse("motion 11 15 k63 stride")&&!m.parse("motion 13 15 stride1"));
  assert(!m.parse("motion 11 15 m32768 native")&&!m.parse("motion 11 15 k01 weave"));
  assert(m.parse("motion 11 15 m2047 stride1")&&m.pipeline==2047);
  assert(m.parse("motion 11 15 m1023 stride1")&&m.pipeline==1023);
  assert(m.parse("motion 11 15 k32767 native")&&m.pipeline==32767&&m.proof);
  assert(!m.parse("motion 11 15 k65535 native")&&!m.parse("motion 11 15 k100000 native"));
  assert(m.parse("motion 11 15 k575 native")&&m.pipeline==575&&m.proof);
  assert(!m.parse("motion 11 15 k65536 native")&&!m.parse("motion 11 15 m0100 native"));
  assert(m.parse("motion 11 15 t239 native")&&!m.pipeline&&!m.stride);
  assert(m.parse("motion 23 15 m32767 stride1")&&m.stride&&m.quality==Native);
  assert(m.parse("motion 23 15 stride")&&m.stride&&m.sampling==2);
  assert(!m.parse("motion 25 15 stride1")&&!m.parse("motion 27 15 stride"));
  for(int route:{5,11}){
    App a;a.init(Hybrid);assert(motionStart(a,route));
    const auto start=a.world;
    for(int i=0;i<240;++i)strideFrame(a,i);
    assert(!a.world.contacts&&a.world.tick==1440);
    assert(std::abs(a.world.x-start.x)<.01f&&std::abs(a.world.z-start.z)<.01f);
  }
  assert(m.parse("motion 11 15 native")&&m.pipeline==App::PipelineDefault);
  assert(m.parse("motion 11 15 +0 native")&&m.perfMask==0&&!m.tuning);
  assert(m.parse("motion 13 15 +16 weave")&&m.perfMask==16&&m.sampling==2);
  assert(!m.parse("motion 1 15 +0 native")&&!m.parse("motion 11 15 +64 native"));
  assert(!m.parse("motion 11 15 +")&&!m.parse("motion 11 15 +1"));
  assert(m.parse("motion 11 15 native")&&m.mode==15&&m.perfMask==App::PerfDefault);
  std::array<uint16_t,App::DepthWords+2> scratch{};
  scratch.front()=scratch.back()=0xa59e;
  for(bool rates:{true,false}){
    App a;a.init(Hybrid);a.pack=1;a.service=sample;
    assert(motionStart(a,5));
    a.bandDepth=scratch.data()+1;
    for(int i=0;i<24;i++){
      if(rates)turnSample(a,i);
      else {a.quality=Native;motionFrame(a,5,i);}
      live.draw(a,true);
      const int expected=rates?(i<6?2:i<12?3:i<20?2:1):1;
      assert(a.stats.divisor==expected&&!a.stats.dropped&&!a.world.contacts);
      if(!rates)assert(a.stagedHull&&!a.replayed);
      assert(scratch.front()==0xa59e&&scratch.back()==0xa59e);
      App control=a;
      control.bandDepth=nullptr;
      control.quality=expected==1?Native:expected==2?Half:Third;
      control.faceMode=12;
      reference.draw(control,true);
      assert(live.pixels==reference.pixels);
    }
  }
}

// Full-frame oracle for the two-row panel stream. The live path may
// keep only the final two source rows across a delayed strip boundary.
void sampledStrips(Frame& live,Frame& reference){
  MotionOptions options;
  assert(options.parse("motion 13 15 temporal")&&options.quality==Half&&options.sampling==4);
  assert(options.parse("motion 11 15 edge")&&options.sampling==1);
  assert(options.parse("motion 11 15 contour")&&options.sampling==5);
  assert(options.parse("motion 13 15 current")&&options.sampling==6);
  assert(options.parse("motion 15 15 native")&&options.quality==Native&&options.route==15);
  assert(options.parse("motion 15 15 weave")&&options.sampling==2);
  assert(!options.parse("motion 14 15 weave"));
  assert(options.parse("motion 11 15 ripple")&&options.sampling==7);
  assert(!options.parse("motion 1 15 weave"));
  // A moving glint must conserve each RGB565 channel over the pair.
  // Even a wet neighbouring pixel cannot move an unmarked column.
  for(int w:{120,160}){
    RippleMask wet;
    uint16_t line[160],base[640],out[640];
    for(int x=0;x<w;x++)line[x]=uint16_t(x*25457u);
    wet.draw(base,line,w,33,0);
    std::fill_n(wet.beginRow(33),w/8,0x55);
    int edits=0;
    for(int phase=0;phase<16;phase++){
      wet.draw(out,line,w,33,phase);
      for(int x=0;x<2*w;x++){
        if(x&2)assert(out[x]==base[x]&&out[2*w+x]==base[2*w+x]);
        edits+=out[x]!=base[x];
        for(unsigned mask:{31u,2016u,63488u})
          assert((out[x]&mask)+(out[2*w+x]&mask)==(base[x]&mask)+(base[2*w+x]&mask));
      }
    }
    assert(edits);
  }
  // Cover every adjacent value in the largest channel plus simultaneous
  // red/blue carries, both panel orientations and the single-pixel case.
  for(int width:{1,120,160}){
    uint16_t wire[640],in[160],expected[320];
    for(unsigned i=0;i<4096;++i){
      for(int x=0;x<width;++x){
        const int c=(x&1)?i>>6:i&63;
        in[x]=uint16_t((c<<5)|((c&31)<<11)|(31-(c&31)));
      }
      weaveWire(wire,in,width);
      for(int k=0;k<2;++k){
        weaveRow(expected,nullptr,in,nullptr,width,k,0);
        for(int x=0;x<2*width;++x){
          const auto v=expected[x];
          assert(wire[2*k*width+x]==uint16_t((v>>8)|(v<<8)));
        }
      }
    }
  }
  static HalfStream stream;
  static Temporal bounded;
  static History oracle;
  static uint16_t src[160*120];
  static uint16_t dma[320*72];
  constexpr int first=320*72-Temporal::Words;
  std::fill_n(dma,first,0x8765);
  App a;a.init(Hybrid);a.pack=1;a.service=sample;
  assert(motionStart(a,6)&&bounded.reserve());
  for(int i=0;i<6;++i){
    if(i==2||i==4){
      // Transition from paged memory to a fenced panel tail and back.
      assert(bounded.reserve(i==2?dma+first:nullptr));
      oracle.ready=false;
    }
    assert(bounded.usingTail()==(i==2||i==3));
    motionFrame(a,6,i);a.quality=Half;
    const int phase=bounded.begin(a.world,true);
    assert(phase==(i&1));
    a.sampling=4;a.samplePhase=uint8_t(phase);
    live.draw(a,true);
    for(int y=0;y<120;++y)for(int x=0;x<160;++x)
      src[160*y+x]=live.pixels[640*y+2*x];
    for(int mode=1;mode<=7;++mode){
      int expected=0;
      for(int y=0;y<240;y+=8)
        stream.push(y,8,src+80*y,320,240,mode,phase,[&](int py,uint16_t* pair,const uint16_t* row){
          assert(expected==py&&row[0]==src[py*80]);
          for(int k=0;k<2;++k){
            int j=expected++;
            const uint16_t* p=src+160*(j/2);
            const auto* up=j<2?p:p-160;
            const auto* down=j>=238?p:p+160;
            uint16_t full[320]{};
            if(mode==1)edgeRow(full,up,p,down,160,j&1);
            if(mode==2||mode==7)weaveRow(full,up,p,down,160,j&1,j);
            if(mode==5)contourRow(full,up,p,down,160,j);
            if(mode==6)currentRow(full,up,p,down,160,j,phase);
            if(mode==3||mode==4)staggerRow(full,up,p,down,160,j,240,phase);
            if(mode==4){
              oracle.resolve(a.world,full,p,phase,j);
              bounded.resolve(pair+k*320,row,j);
            }
            assert(std::equal(full,full+320,pair+k*320));
          }
        });
      assert(expected==240);
    }
    oracle.record(a.world,src);
    // Cached winners must never cross the two lattice phases.
    a.samplePhase^=1;live.draw(a,true);
    ++a.world.geometry;reference.draw(a,true);
    assert(live.pixels==reference.pixels);
    --a.world.geometry;
  }
  bounded.release();
  for(int i=0;i<first;++i)assert(dma[i]==0x8765);
  a.quality=Auto;a.turnIdle=500;a.idle=0;
  live.draw(a,true);
  a.service=waiting;a.idle=500;
  const auto before=a.idleYields;
  live.row=0;a.render(Frame::put,&live);
  assert(a.idleYields==before+1&&live.row==0);
  releaseFittings();
}

void motionRoutes(Frame& reference){
  constexpr View ends[]={
    {16.236f,5,21.094f,.594f,.13f},    // through the street arch
    {15.495f,9,20.999f,2.957f,-.10f},  // viaduct looking south
    {22.361f,13,35.662f,-1.569f,-.10f} // rooftop facing the gantry
  };
  // Keep the handheld renderer warm for a complete route. Alternating
  // players after each draw would invalidate its visibility history.
  std::vector<Frame> captured(24);
  for(uint8_t mode=0;mode<=15;mode++)for(int route=0;route<3;++route){
    App fast,base;
    for(App* a:{&fast,&base}){
      const bool optimized=a==&fast;
      a->init(Hybrid);a->pack=1;a->service=sample;a->handheld=optimized;a->faceMode=mode;
      a->adaptiveTurns=false; // lock the historical workload on both renderers
      assert(motionStart(*a,route));
      const World& w=a->world;
      assert(a->handheld==optimized&&w.city&&w.cityPower==(route!=0));
      assert(w.stand(w.x,w.feet,w.z));
      for(int i=0;i<24;++i){
        const float x=w.x,z=w.z,yaw=w.yaw;
        motionFrame(*a,route,i);
        assert(w.tick==unsigned(6*(i+1))&&a->artTime==w.tick&&!a->stats.dropped);
        assert(!w.contacts&&!w.climbing&&w.stand(w.x,w.feet,w.z));
        assert(std::hypot(w.x-x,w.z-z)>.03f&&(w.yaw==yaw)==(i<12));
        Frame& frame=optimized?captured[i]:reference;
        frame.draw(*a,optimized);
        assert(a->quality==Auto&&a->stats.divisor==(i<12?2:3));
        if(!optimized)assert(frame.pixels==captured[i].pixels);
      }
    }
    const auto& a=fast.world;
    const auto& b=base.world;
    assert(a.x==b.x&&a.feet==b.feet&&a.z==b.z&&a.yaw==b.yaw&&a.pitch==b.pitch);
    const auto& end=ends[route];
    assert(std::abs(a.x-end.x)<.01f&&std::abs(a.z-end.z)<.01f&&a.feet==end.y);
    assert(std::abs(a.yaw-end.yaw)<.01f&&a.pitch==end.pitch);
  }
}

void transitions(Frame& reference){
  std::vector<Frame> captured(24);
  for(int route:{3,4,5})for(int mode:{2,3,4,5,6,7,8,9,10,11,12,13,14,15}){
    App fast,base;
    for(App* a:{&fast,&base}){
      const bool optimized=a==&fast;
      a->init(Hybrid);a->pack=1;a->service=sample;a->faceMode=uint8_t(mode);
      a->adaptiveTurns=false; // lock the historical workload on both renderers
      assert(motionStart(*a,route));
      const World& w=a->world;
      const auto geometry=w.geometry;
      for(int i=0;i<24;++i){
        motionFrame(*a,route,i);
        assert(w.tick==a->artTime && !a->stats.dropped && !w.contacts);
        assert(w.stand(w.x,w.feet,w.z,!w.climbing));
        if(route==3){
          assert(w.geometry==geometry && !w.wing && w.climbing==(i<23));
          assert(w.x==6.5f && w.z==13.5f);
        }else if(route==5){
          assert(!w.climbing && w.wing==1 && w.geometry==geometry);
          assert(w.z>4.7f && w.z<10 && (i<12?w.yaw==0:w.yaw<0));
        }else{
          assert(!w.climbing && w.wing==int(i>=12) && w.geometry==geometry+unsigned(i>=12));
          if(i==11)assert(w.hatch()==1);
          if(i==12)assert(w.hatch()==0);
        }
        Frame& frame=optimized?captured[i]:reference;
        frame.draw(*a,optimized);
        assert(a->assisted==(optimized&&mode>=5&&w.wing==1));
        // The same visible garden needs stamp pages with or without
        // a worker. A serial fallback must not silently report zero.
        if(route==5)assert(a->cachedFacets>0 && !a->replayed);
        assert(a->stagedHull==(optimized&&mode>=6&&w.wing==1&&a->stats.divisor>1));
        if(route==5)assert(a->stats.divisor==(i<12?2:3));
        if(!optimized)assert(frame.pixels==captured[i].pixels);
      }
      if(route==3)assert(w.tick==152 && w.feet==1);
      else if(route==4)assert(w.tick==144 && w.feet==5 && std::abs(w.z-4.6875f)<.01f);
    }
  }
}
}

int main(){
  App a;a.init();a.service=sample;a.faceMode=15;
  static Frame reference,live;
  assert(checkProjectionMath());
  alignas(4) static unsigned char band[320*72*2];
  constexpr int begin=320*16*2,last=begin+2*App::TableWords;
  std::fill_n(band,sizeof band,0x5a);
  assert(!prepareNativeTables(nullptr)&&!prepareNativeTables(band+1));
  const auto* resident=prepareNativeTables(band+begin);
  assert(resident&&band[begin-1]==0x5a&&band[last]==0x5a);
  assert(last+2*App::DepthWords==sizeof band);
  alignas(4) static unsigned char weave[320*72*2];
  std::fill_n(weave,sizeof weave,0x96);
  constexpr int tileOffset=2*320*40;
  static_assert(tileOffset+2*App::PlantWords==last);
  assert(!prepareWeavePlants(nullptr)&&!prepareWeavePlants(weave+1));
  const auto* leaves=prepareWeavePlants(weave+tileOffset);
  assert(leaves&&weave[tileOffset-1]==0x96&&weave[last]==0x96);
  // The irrigated pan crosses depth edges and nearly level surfaces.
  // Exercise the direct ray and paired RGB565 paths separately too.
  for(auto quality:{Half,Native}){
    App view;view.init(Hybrid);view.pack=1;view.fx=1;
    assert(motionStart(view,6));
    view.quality=quality;view.service=sample;
    view.sampling=quality==Half?2:0;
    alignas(4) std::array<uint16_t,App::DepthWords+4> scratch{};
    scratch[1]=scratch[App::DepthWords+2]=0xd1ce;
    for(int i=0;i<24;++i){
      motionFrame(view,6,i);
      view.pipeline(0);view.nativeTables=nullptr;view.weavePlants=nullptr;view.bandDepth=nullptr;
      reference.draw(view,true);
      for(int mask:{2,4,7,15,31,63,127,191,319,575,1023,2047,4095,6143,10239,18431,32767}){
        view.pipeline(uint16_t(mask));
        view.nativeTables=view.tableCache&&quality==Native?resident:nullptr;
        view.weavePlants=view.tableCache&&quality==Half?leaves:nullptr;
        assert(view.pipeline()==unsigned(mask));
        // Force every split even where host scheduling is much faster.
        view.bandDepth=scratch.data()+2;
        for(auto& shift:view.pairShift)shift=int8_t(i%5-1);
        live.draw(view,true);
        assert(scratch[1]==0xd1ce&&scratch[App::DepthWords+2]==0xd1ce);
        assert(live.pixels==reference.pixels);
        if(quality==Native&&view.balance&&view.handoff){
          assert(view.stagedHull&&view.timing.pairs==14u*unsigned(i%5));
          if(view.exchangeHull&&live.width==320&&view.stats.segments<=650)
            assert(view.timing.copyUs==0);
        }
      }
    }
  }
  unsigned compared=0;
  auto compare=[&](){
    // Optimized first, including the transition from the previous pose.
    // A stationary repeat must work with only the prior depth winners.
    live.draw(a,true);
    reference.draw(a,true,false); // same renderer, standard full-width sink
    assert(live.pixels==reference.pixels);
    reference.draw(a,false);
    assert(live.pixels==reference.pixels);
    live.draw(a,true);
    assert(live.pixels==reference.pixels);
    ++compared;
  };
  // On the ship the same row offers a long hold for the art comparison.
  for(bool landscape:{true,false}){
    App menu;menu.init(Hybrid);menu.landscape=landscape;menu.menu=true;
    assert(menu.world.cityTrip()&&menu.world.berth(1));
    const int x=menu.width()*3/4,y=menu.height()-15;
    auto tap=[&](unsigned us){
      menu.pointer(true,x,y);menu.advance(us);menu.pointer(false,x,y);
    };
    tap(650000);assert(menu.fx==1&&menu.fxMask==15);
    tap(650000);assert(menu.fx==1&&menu.fxMask==63);
    tap(90000);assert(menu.fx==2&&menu.fxMask==63);
  }
  auto& w=a.world;
  compare();
  assert(w.cityTrip());
  for(bool power:{false,true}){
    w.cityPower=power;w.rebuild();
    for(const auto& v:views){
      assert(w.stand(v.x,v.y,v.z));
      w.x=v.x;w.z=v.z;w.feet=v.y;w.yaw=v.yaw;w.pitch=v.pitch;
      for(bool landscape:{true,false})for(Style style:{Stone,Neon,Hybrid})
        for(Quality q:{Auto,Third,Half,Native}){
          a.style=style;a.landscape=landscape;a.quality=q;
          a.pack=q==Auto?0:1;
          a.artTime+=117;
          compare();
        }
    }
  }
  a.quality=Half;a.landscape=true;
  for(unsigned pack=0;pack<=skin::PackCount+1;pack++){a.pack=uint8_t(pack);compare();}
  a.menu=true;compare();
  assert(!a.timing.setup && !a.timing.faces && !a.timing.sky && !a.timing.lines && !a.timing.glow);
  a.menu=false;
  // First draw after an overlay must finish. Only the repeated native
  // Auto refresh may hand control back with a touch waiting.
  a.quality=Auto;
  a.service=waiting;
  auto before=a.stats.frames;
  live.row=0;
  a.render(Frame::put,&live);
  assert(a.stats.frames==before+1 && live.row==240 && !a.idleYields);
  live.row=0;
  a.render(Frame::put,&live);
  assert(a.stats.frames==before+1 && live.row==0 && a.idleYields==1);
  a.quality=Native;
  a.render(Frame::put,&live);
  assert(a.stats.frames==before+2 && live.row==240 && a.idleYields==1);
  a.service=sample;
  compare();
  assert(w.cityTrip());
  compare();
  assert(w.cityTrip());
  for(int wing:{1,2,3}){
    assert(w.berth(wing));
    for(bool landscape:{true,false})for(Quality q:{Third,Half,Native}){
      a.quality=q;a.landscape=landscape;a.style=Hybrid;a.pack=1;
      a.artTime+=53;
      compare();
    }
  }
  // Hold the camera as machinery turns, then evict the stamp pages.
  // An opaque vane must not discard the depth winner underneath it.
  for(int wing:{1,2,3}){
    assert(w.berth(wing));
    w.systems=7;w.rebuild();
    w.x=15.5f;w.z=wing==1?8.2f:wing==2?18.f:13.5f;
    w.feet=5;w.pitch=.20f;w.yaw=0;
    assert(w.stand(w.x,w.feet,w.z));
    for(auto q:{Half,Native,Third}){
      a.landscape=true;a.quality=q;
      for(auto fx:{1,2}){
        a.fx=fx;
        live.draw(a,true);a.artTime+=173;
        compare();releaseFittings();
        compare();
      }
    }
  }
  // Pin the dense Sprig fixture. Thicket deliberately falls below the
  // overflow threshold here. Keep exercising the original tail merge.
  a.flora=2;
  // A turned view through the torn feed fills one list of 599 facet IDs.
  // Machinery added after the first join extends into the worker's rows.
  // Losing the end of the list left 243 stale pixels in this pose.
  assert(w.berth(1));
  w.systems=7;w.rebuild();w.x=20.70739937f;w.feet=5;w.z=7.08629465f;
  w.yaw=-.18170157f;w.pitch=.50879574f;w.tick=a.artTime=133;
  assert(w.stand(w.x,w.feet,w.z));
  a.landscape=true;a.quality=Third;a.fx=1;a.fxMask=63;a.style=Hybrid;a.pack=1;
  a.faceMode=8;reference.draw(a,true);
  const int stamps=a.cachedFacets;
  a.faceMode=15;live.draw(a,true);
  assert(stamps>599 && a.assisted && !a.replayed && a.cachedFacets==stamps);
  assert(live.pixels==reference.pixels);
  compare();releaseFittings();
  compare();
  // A fresh touch during the stationary Half -> Native refinement must
  // reach the simulation ahead of an expensive full-detail idle frame.
  a.quality=Half;a.service=sample;live.draw(a,true);
  a.quality=Auto;a.idle=500;a.turnIdle=500;a.service=waiting;
  auto yields=a.idleYields;
  live.row=0;a.render(Frame::put,&live);
  assert(a.idleYields==yields+1 && live.row==0);
  a.service=sample;compare();
  sampledStrips(live,reference);
  plantContinuity(live,reference);
  adaptiveMotion(live);
  motionSampling(live,reference);
  motionRoutes(reference);
  transitions(reference);
  bandPreemption(live,reference);
  std::printf("%u handheld frame groups identical, %zu workspace bytes\n",compared,rendererBytes());
  std::puts("72 motion frames identical in modes 0 to 15, 72 lift/hatch/garden frames in modes 2 to 15");
}
