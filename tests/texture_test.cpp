#include "atlas.h"
#include "preview.h"
#include "textures.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>

namespace {
using namespace atlas;

void sampler(){
  using namespace skin;
  uint8_t samples[680]{};
  constexpr int offsets[]={0,512,640,672};
  for(int level=0;level<4;++level){
    const int size=32>>level, start=offsets[level];
    samples[start]=0xda;
    samples[start+size/2]=0x71;
    samples[start+size*size/2-1]=0xf0;
    for(int repeat:{1,2}){
      const int period=64*repeat, stride=period/size;
      assert(texel(samples,0,0,level,repeat)==10);
      assert(texel(samples,stride-1,0,level,repeat)==10);
      assert(texel(samples,stride,0,level,repeat)==13);
      assert(texel(samples,period,stride,level,repeat)==1);
      assert(texel(samples,period+stride,period+stride,level,repeat)==7);
      assert(texel(samples,period-1,period-1,level,repeat)==15);
      assert(texel(samples,-1,-1,level,repeat)==15);
    }
  }
  // Synthetic levels from dark to bright. Sampling at an exact boundary
  // must match the new level. Halfway between levels, both contribute.
  samples[0]=0; samples[512]=4; samples[640]=8; samples[672]=15;
  assert(bias(samples,0,0,1,8,0.f)==-8);
  assert(bias(samples,0,0,1,4,.5f)==-4);
  assert(bias(samples,0,0,1,8,1.5f)==-6);
  assert(bias(samples,0,0,1,8,2.f)==-4);
  assert(bias(samples,0,0,1,8,3.f)==-2);
  assert(bias(samples,0,0,1,8,4.f)==0);
  assert(bias(samples,0,0,1,8,8.f)==7);
  assert(bias(samples,0,0,1,8,16.f)==0);
  assert(bias(samples,0,0,1,0,1.f)==0);
  // Cross-check the fast octave/offset path against scalar addressing.
  for(int i=0;i<680;++i)samples[i]=uint8_t(71*i+137);
  for(int repeat:{1,2})for(int f=0;f<=257;++f)for(int k=0;k<64;++k){
    const int u=k*19-117,v=k*83-415;
    const int level=f<32?0:f<64?1:f<128?2:3;
    const int blend=std::max(0,(f>>(level+1))-8);
    const int a=texel(samples,u,v,level,repeat)-8;
    const int b=level==3?0:texel(samples,u,v,level+1,repeat)-8;
    const int strength=k%9, value=(a*(8-blend)+b*blend)*strength;
    assert(bias(samples,u,v,repeat,strength,f/16.f)==(value+(value<0?-32:32))/64);
  }
  const Footprint normal(1.f/183,4,1);
  assert(normal.at(4)<1.f);
  assert(Footprint(3.f/183,4,1).at(4)>2.f);
  assert(Footprint(1.f/183,.5f,1).at(4)>4.f);
  assert(Footprint(1.f/183,4,2).at(4)==normal.at(4)*.5f);
  for(auto district:districts)assert(district<PackCount);
  for(const Pack& pack:packs){
    assert(pack.name && pack.name[0]);
    for(int m=Rock;m<=Moss;++m){
      if(m==Power||m==Dormant)continue;
      const auto& def=pack.materials[m];
      assert(def.tile<TileCount && (def.repeat==1 || def.repeat==2) && def.contrast<=8);
    }
  }
}

struct Frame {
  std::array<uint16_t,320*240> pixels{};
  int next=0,width=0;
  static void put(void* context,int y,int rows,const uint16_t* pixels){
    auto& f=*static_cast<Frame*>(context);
    assert(f.next==y && rows>0 && rows<=8 && (y+rows)*f.width<=320*240);
    std::copy_n(pixels,f.width*rows,f.pixels.data()+y*f.width);
    f.next+=rows;
  }
  void render(App& a,int pack){
    width=a.width();
    next=0;
    a.pack=uint8_t(pack);
    a.render(put,this);
    assert(a.height()==next && !a.stats.overflow);
  }
};
Frame classic,automatic,current;

void comparisons(App& a){
  a.init();
  assert(a.pack==0 && skin::resolve(a)==-1);
  auto& w=a.world;
  for(int i=0;i<=Areas;++i){
    if(i<Areas)w.jump(i);
    else { const bool entered=previewOrrery(a,8); assert(entered); }
    w.messageTicks=0;
    a.artTime=133;
    const auto tick=w.tick, geometry=w.geometry, revision=w.revision;
    uint8_t before[SaveSize],after[SaveSize];
    w.save(before);
    for(auto style:{Stone,Neon,Hybrid})for(auto q:{Third,Half,Native})
    for(bool landscape:{true,false}){
      a.landscape=landscape;
      a.style=style;
      a.quality=q;
      classic.render(a,0);
      const Stats reference=a.stats;
      automatic.render(a,1);
      assert(skin::resolve(a)==skin::districts[i]);
      assert((automatic.pixels==classic.pixels)==(style==Neon));
      for(int p=0;p<skin::PackCount;++p){
        current.render(a,p+2);
        assert(skin::resolve(a)==p);
        if(skin::districts[i]==p)assert(current.pixels==automatic.pixels);
        assert((current.pixels==classic.pixels)==(style==Neon));
        assert(a.stats.faces==reference.faces && a.stats.segments==reference.segments &&
               a.stats.divisor==reference.divisor);
      }
      current.render(a,255);
      assert(skin::resolve(a)==-1 && current.pixels==classic.pixels);
    }
    w.save(after);
    assert(!std::memcmp(before,after,SaveSize));
    assert(w.tick==tick && w.geometry==geometry && w.revision==revision && a.artTime==133);
  }
}

void shipFinishes(App& a){
  a.init();
  const bool entered=a.world.cityTrip();
  assert(entered && skin::Rootbound==7 && skin::Oxide==8);
  for(int wing=1;wing<=3;wing++){
    const bool boarded=a.world.berth(wing);
    assert(boarded);
    a.world.messageTicks=0;
    const int selection=wing==1?10:8;
    for(bool landscape:{true,false})for(auto tier:{Native,Half,Third}){
      a.landscape=landscape;
      a.quality=tier;
      automatic.render(a,1);
      assert(skin::resolve(a)+2==selection);
      current.render(a,selection);
      assert(automatic.pixels==current.pixels);
      for(int other:{8,9,10})if(other!=selection){
        current.render(a,other);
        assert(automatic.pixels!=current.pixels);
      }
    }
  }
}

void menu(App& a){
  for(bool landscape:{false,true}){
    a.init();
    a.landscape=landscape;
    a.menu=true;
    const auto tick=a.world.tick,rev=a.world.revision;
    for(int i=0;i<skin::PackCount+2;++i){
      // Both edges of the 30-pixel tap zone. Drags must not change packs.
      const int x=i%2?a.width()-1:0, y=i%2?0:29;
      a.pointer(true,x,y);a.pointer(true,x,52);a.pointer(false,x,y);
      assert(a.menu && a.pack==i);
      a.pointer(true,x,y);a.pointer(false,x,y);
      assert(a.menu && a.pack==(i+1)%(skin::PackCount+2));
    }
    a.pointer(true,16,30);a.pointer(false,16,30);
    assert(!a.menu && !a.pack && a.world.tick==tick && a.world.revision==rev);
  }
}

void stationary(App& a){
  a.init();
  a.animation=false;
  automatic.render(a,1);
  a.advance(100000);
  assert(a.world.tick==6 && !a.artTime);
  current.render(a,1);
  assert(current.pixels==automatic.pixels);
  a.rotate();
  current.render(a,1);
  a.rotate();
  current.render(a,1);
  assert(current.pixels==automatic.pixels);
}

void signalsAndOcclusion(App& a){
  a.init();
  auto& w=a.world;
  std::memset(w.cells,0,sizeof w.cells);
  w.featureCount=w.triggerCount=w.messageTicks=0;
  w.x=16.5f; w.z=5.f; w.feet=1.f; w.yaw=w.pitch=0.f;
  // An opaque wall covers the entire viewport. The signal materials must
  // keep the original pixels, even with a bright sculpture hidden behind it.
  for(auto material:{Power,Dormant,Rock}){
    for(int x=0;x<32;++x)for(int y=0;y<12;++y)w.set(x,y,8,material);
    ++w.geometry;
    for(auto style:{Stone,Hybrid})for(bool landscape:{true,false}){
      a.landscape=landscape;
      a.style=style;
      w.featureCount=0;
      classic.render(a,0);
      for(int p=1;p<=skin::PackCount+1;++p){
        w.featureCount=0;
        current.render(a,p);
        assert((classic.pixels==current.pixels)==(material!=Rock));
        w.features[w.featureCount++]={Torus,{16.5f,3.f,16.f},1.3f,0};
        automatic.render(a,p);
        assert(a.stats.segments>0 && current.pixels==automatic.pixels);
      }
    }
  }
}

// Optional host-only timing. Each block sees the same poses, animation phase,
// orientations and quality settings. Exclude mesh generation and file I/O.
void profile(App& a){
  using Clock=std::chrono::steady_clock;
  for(auto style:{Stone,Hybrid,Neon}){
    double ns[2]{};
    int n=0;
    a.init(style);
    for(int i=0;i<Areas;++i){
      a.world.jump(i);
      a.world.messageTicks=0;
      for(bool landscape:{true,false})for(auto q:{Native,Half,Third}){
        a.landscape=landscape;
        a.quality=q;
        const float start=a.world.yaw;
        for(float yaw:{start,start+.86f}){
          a.world.yaw=yaw;
          a.artTime=177;
          current.render(a,0);
          for(int p:{0,1,1,0}){
            auto t=Clock::now();
            current.render(a,p);
            ns[p]+=std::chrono::duration<double,std::nano>(Clock::now()-t).count();
            if(!p)++n;
          }
        }
        a.world.yaw=start;
      }
    }
    std::printf("%s %d frames each, Classic %.3f ms, Auto %.3f ms (%+.1f%%)\n",
                style==Stone?"Stone":style==Hybrid?"Hybrid":"Neon",n,ns[0]/1e6,ns[1]/1e6,
                100*(ns[1]/ns[0]-1));
  }
}
}

int main(int argc,char** argv){
  App a;
  sampler();
  comparisons(a);
  shipFinishes(a);
  menu(a);
  stationary(a);
  signalsAndOcclusion(a);
  std::printf("Texture checks passed, renderer %zu bytes\n",rendererBytes());
  if(argc==2 && !std::strcmp(argv[1],"--profile"))profile(a);
}
