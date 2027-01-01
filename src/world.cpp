// World compiler, character simulation and portable checkpoint records.
#include "atlas.h"
#include "tideworks.h"
#include "grow.h"
#include "annex.h"
#include "well.h"
#include "derelict.h"
#include "eva.h"
#include "field.h"
#include "monsoon.h"
#include "mangrove.h"
#include "heliograph.h"
#include "blackwater.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace atlas {
namespace {
constexpr float pi=3.14159265358979323846f, dt=1.f/60.f;
constexpr float radius=.22f, body=1.65f;

float sane(float v){return std::isfinite(v)?std::max(-1.f,std::min(1.f,v)):0;}
float approach(float a,float b,float d){return a<b?std::min(a+d,b):std::max(a-d,b);}
float d2(float x,float z,Vec p){return (x-p.x)*(x-p.x)+(z-p.z)*(z-p.z);}

constexpr const char* names[Areas]={
  "Resonance Hall","Undercroft","Neon Metropolis","The Crossing",
  "Topology Gardens","The Loom","Resonant Garden","The Convergence"
};

void notify(World& w,const char* text){
  size_t n=std::min(std::strlen(text),sizeof(w.message)-1);
  std::memcpy(w.message,text,n);
  w.message[n]=0;
  w.messageTicks=145;
}

// Geometry is built once per arrival or change to a mechanism. No per-frame
// generation, and no second map resident during transfers.
struct Builder {
  World& w;
  uint32_t state;
  uint32_t random(){
    state=1664525u*state+1013904223u;
    return state>>16;
  }
  void box(int x,int y,int z,int xx,int yy,int zz,int m){
    for(int j=y;j<=yy;j++)for(int k=z;k<=zz;k++)
      for(int i=x;i<=xx;i++)w.set(i,j,k,m);
  }
  void carve(int x,int y,int z,int xx,int yy,int zz){box(x,y,z,xx,yy,zz,Air);}
  void set(int x,int y,int z,int m){w.set(x,y,z,m);}
  void art(Object kind,float x,float y,float z,float scale,uint8_t v=0){
    w.features[w.featureCount++]={kind,{x,y,z},scale,v};
  }
  void at(Use kind,float x,float y,float z,int id){
    w.triggers[w.triggerCount++]={kind,{x,y,z},uint8_t(id)};
  }
  void portals(Vec before,Vec after){
    at(Exit,before.x,before.y,before.z,(w.area+Areas-1)%Areas);
    at(Exit,after.x,after.y,after.z,(w.area+1)%Areas);
  }

  void undercroft(){
    // Preserve the packed material field from techrote/CYD-WANDERER b46048e,
    // experiments/voxel-frontiers-003/cavern/cavern.cpp (Crown Return path).
    constexpr float Ladders[3][2]={{8.5f,7.5f},{25.5f,11.5f},{25.5f,23.5f}};
    constexpr float Sites[3][3]={{27.5f,5,8.5f},{21.5f,1,12.5f},{27.5f,1,25.5f}};
    constexpr float Archives[2][3]={{4.5f,1,25.5f},{22.5f,5,25.5f}};
    const unsigned restored=w.restored[1],discoveries=w.discovered[1];
    std::memset(w.cells,0x11,sizeof(w.cells));
    for(int z=0;z<32;++z)for(int x=0;x<32;++x)set(x,0,z,2);
    carve(2,1,2,10,4,10);carve(10,1,5,19,2,7);
    // A low mint-lit field camp has a framed east doorway and copper roof beams.
    for(int z:{3,8})for(int x=2;x<=10;++x)set(x,4,z,4);
    for(int z:{4,8})for(int y=1;y<=3;++y)set(9,y,z,3);
    for(int z=5;z<=7;++z)set(9,3,z,3);
    set(4,4,4,6);
    carve(18,1,3,29,8,14);carve(25,1,13,27,3,21);
    // The nave rises to a stepped vault; four actual piers frame the suspended
    // bridge without occupying either legal lower approach or upper deck.
    for(int x=20;x<=27;++x)carve(x,9,3,x,(x>=22&&x<=25)?10:9,14);
    for(int x:{19,28})for(int z:{4,13})for(int y=1;y<=8;++y)set(x,y,z,y==3||y==7?3:4);
    for(int x=18;x<=29;++x)for(int z:{3,14})set(x,8,z,4);
    carve(20,1,19,29,3,29);carve(3,1,23,22,3,27);carve(3,1,9,5,2,24);
    // A copper transmission beam and a recessed pump wall distinguish the east
    // chamber. The loft above retains a continuous solid floor and its own roof.
    for(int x=21;x<=28;++x)set(x,3,21,7);
    for(int y=1;y<=3;++y)for(int z=24;z<=27;++z)set(29,y,z,(restored&4)?6:7);
    for(int x=26;x<=28;++x)for(int z=24;z<=27;++z)set(x,0,z,7);
    // First real upper chamber, a roofed bridge, and balcony above the nave.
    carve(7,5,6,12,7,10);carve(10,5,7,24,7,9);carve(23,5,6,29,7,13);
    for(int z=6;z<=10;++z)for(int x=7;x<=12;++x)set(x,4,z,4);
    for(int z=7;z<=9;++z)for(int x=10;x<=24;++x)set(x,4,z,4);
    for(int z=6;z<=13;++z)for(int x=23;x<=29;++x){set(x,4,z,4);set(x,8,z,1);}
    // Third ladder reaches a separate roofed loft over the eastern pump chamber.
    carve(21,5,21,29,7,28);
    // Crown Return connects that loft back to the west upper room. Its balcony
    // and the old lower return share horizontal space but have independent floors.
    // The central rainwell is a real vertical void through the balcony slab.
    carve(10,5,9,12,7,26);carve(12,5,24,22,7,26);
    carve(9,1,14,16,3,21);carve(9,5,14,16,8,21);
    carve(5,1,19,10,2,21);carve(13,4,16,14,7,19);
    // A solid rail makes the open shaft legible and prevents walking into an
    // unsupported edge; the west balcony remains a continuous two-cell route.
    for(int z=16;z<=19;++z)set(12,5,z,4);
    for(int x=13;x<=14;++x){set(x,5,15,4);set(x,5,20,4);}
    for(int z=15;z<=20;++z){set(9,7,z,3);set(16,7,z,3);}
    for(int x=10;x<=15;++x)set(x,8,18,4);
    // The existing pump restoration opens actual occupied shutter cells, making
    // a new high return possible without adding a mechanism bit or journal byte.
    for(int y=5;y<=7;++y)for(int z=24;z<=26;++z)set(18,y,z,(restored&4)?0:7);
    for(int x=13;x<=21;++x)set(x,4,25,(restored&4)?6:7);
    set(17,7,25,(restored&4)?6:5);
    for(const auto& l:Ladders){const int x=int(l[0]),z=int(l[1]);carve(x,1,z,x,7,z);
     for(int y=1;y<=7;++y){set(x-1,y,z,6);set(x-1,y,z+1,6);}}
    // Mineral buttress and a perforated high slab: occupied surfaces with air on
    // both sides, visible from below and from the bridge, never a heightfield.
    for(int y=1;y<=7;++y)set(20,y,5,3);
    for(int z=4;z<=6;++z)for(int x=21;x<=23;++x)set(x,6,z,4);
    for(int y=1;y<=2;++y)for(int x=3;x<=5;++x)set(x,y,17,(restored&1)?0:7);
    for(unsigned i=0;i<3;++i){const int x=int(Sites[i][0]),y=int(Sites[i][1]),z=int(Sites[i][2]);set(x,y,z,(restored&(1u<<i))?6:5);}
    for(unsigned i=0;i<2;++i)set(int(Archives[i][0]),int(Archives[i][1])-1,int(Archives[i][2]),(discoveries&(1u<<i))?6:3);
    // Restrained strata mark genuinely different chambers. Only existing rock
    // changes material: no hidden collision is introduced by surface decoration.
    for(int y=1;y<9;++y)for(int z=2;z<30;++z)for(int x=2;x<30;++x){
     if(w.cell(x,y,z)!=1)continue;
     const bool exposed=!w.cell(x-1,y,z)||!w.cell(x+1,y,z)||!w.cell(x,y-1,z)||!w.cell(x,y+1,z)||!w.cell(x,y,z-1)||!w.cell(x,y,z+1);
     if(!exposed)continue;
     if(z>=19&&x>=20&&(y==2||y==6))set(x,y,z,7);
     else if(x>=18&&z<15&&(y==3||y==7)&&((x+z)%4!=0))set(x,y,z,3);
     else if(x<7&&z>17&&y==2)set(x,y,z,4);
    }
    // Camp and lower-corridor route marks have physical coordinates and stable ink.
    for(int x=3;x<=5;++x)for(int z=3;z<=5;++z)set(x,0,z,6);
    for(int x=11;x<18;x+=2)set(x,0,6,3);
    for(int i=0;i<3;++i){
      at(Ladder,Ladders[i][0],1,Ladders[i][1],i);
      at(Switch,Sites[i][0],Sites[i][1],Sites[i][2],i);
    }
    for(int i=0;i<2;++i)at(Archive,Archives[i][0],Archives[i][1],Archives[i][2],i);
    portals({3.5f,1,8.5f},{23.5f,1,27.5f});
    art(Crown,14,4.5f,18,.9f);
  }

  // The two service wings each contain three chambers. Each seed picks a
  // pair to connect directly and a third to reach by the outer footpath.
  // Keep the back lane clear, since the low archive can appear here.
  void wings(){
    for(int side:{0,1}){
      int x=side?27:1;
      const int passage=11+int(random()%2)*7;
      const int remote=passage==11?24:10;
      for(int z:{10,17,24}){
        int h=3+int(random()%5);
        box(x,1,z-2,x+3,h,z+2,Rock);
        carve(x+1,1,z-1,x+2,h-1,z+1);
        int m=side?x:x+3;
        if(z!=remote){
          carve(m,1,z,m,2,z);
          set(m,3,z,Dormant);
          if(random()&1)carve(m,1,z+1,m,2,z+1);
        }else{
          int end=z==10?z-2:z+2;
          carve(x+1,1,end,x+2,2,end);
          box(x+1,0,end,x+2,0,end,Power);
        }
        box(x+1,h,z-1,x+2,h,z+1,Rib);
        const int variant=int(random()%3);
        if(variant==0)art(Lamp,x+2.f,2.6f,z+.5f,.38f);
        if(variant==1)set(x+1,0,z,Power);
        if(variant==2)set(x+2,0,z,Copper);
      }
      box(x,1,passage+2,x+3,3,passage+3,Rib);
      int lane=x+1+int(random()%2);
      carve(lane,1,passage+1,lane,2,passage+4);
      box(lane,0,passage+1,lane,0,passage+4,Path);
      // These ring marks identify the remote chamber's hidden entrance.
      set(x+1,1,remote==10?9:25,Brass);
      set(x+2,3,remote==10?8:26,Power);
    }
  }

  void shell(){
    std::memset(w.cells,0,sizeof(w.cells));
    box(0,0,0,31,0,31,Tile);
    box(0,1,0,0,8,31,Rock);
    box(31,1,0,31,8,31,Rock);
    box(1,1,0,30,8,0,Rock);
    box(1,1,31,30,8,31,Rock);
    wings();
    // Return passage. A direct central door opens from the upper switch.
    box(9,1,6,23,4,6,Rib);
    box(8,4,5,24,4,7,Rock);
    box(15,1,6,17,3,6,w.restored[w.area]?Air:Copper);
    box(15,4,6,17,4,6,w.restored[w.area]?Power:Dormant);
    for(int x:{7,25}){
      box(x-1,0,2,x+1,0,4,Power);
      box(x-2,1,2,x-2,4,2,Brass);
      box(x+2,1,2,x+2,4,2,Brass);
      box(x-1,4,2,x+1,4,2,Power);
      box(x,0,5,x,0,9,Path);
    }
    portals({7.5f,1,3.5f},{25.5f,1,3.5f});
    // Two inlays frame the plinth. The thin trails follow walkable ground.
    for(int x:{10,22})for(int z=12;z<=24;z++)
      if(w.cell(x,0,z)==Tile)set(x,0,z,Path);
    box(10,0,24,22,0,24,Path);
    for(int x:{13,19})box(x,0,12,x,0,22,Brass);
  }

  void arcade(int span,int height,int z){
    for(int s:{-1,1}){
      int x=16+s*span;
      box(x,1,z,x,height,z,Rib);
      set(x,1,z,Brass);
      set(x,3,z,Power);
      set(x,height-1,z,Brass);
      for(int i=1;i<=2;++i)
        box(x-s*i,height+i-2,z,x-s*i,height,z,Rib);
    }
    box(17-span,height,z,15+span,height,z,Brass);
    set(16,height,z,Dormant);
  }

  void hall(){
    box(1,10,1,30,10,30,Rock);
    for(int z:{8,13,22,27})arcade(4,9,z);
    for(int x:{6,26}){
      for(int z=3;z<=28;z+=4){
        box(x,1,z,x,9,z,Rib);
        box(x,2,z,x,3,z,Dormant);
        box(x,6,z,x,7,z,Power);
      }
      box(x,9,1,x,9,30,Brass);
    }
    for(int x:{14,18})box(x,9,8,x,9,27,Brass);
    art(Organ,22.5f,6.8f,12.5f,1.15f);
  }

  // The Hall's ribs part above the gallery. Keep every edit above head
  // height on floor 5 so a returning 007 player always has a safe landing.
  void orrery(){
    carve(6,8,6,26,11,29);
    // An octagonal observation walk surrounds an open light well. Walking
    // round it brings the instrument into profile above the older torus.
    for(int z=9;z<=29;z++)for(int x=6;x<=26;x++){
      const int dx=std::abs(x-16),dz=std::abs(z-19);
      const int outer=std::max(std::max(dx,dz),(2*(dx+dz)+2)/3);
      if(outer>10)continue;
      if(outer<=4&&!w.finale)continue;
      const auto trim=w.finale?Power:Brass;
      set(x,8,z,outer==10||outer==5?trim:
          outer<=4?Glass:dx==0||dz==0?Path:Dark);
    }
    // Raised central spindle, two split galleries and the entry ramp.
    box(15,8,18,17,8,20,Brass);
    box(15,9,18,17,9,20,w.finale?Power:Rib);
    box(14,8,8,23,8,10,Rib);
    box(16,8,9,22,8,9,Power);
    for(int x:{10,22}){
      box(x,8,26,x,8,28,Rib);
      box(x-1,8,28,x+1,8,29,Glass);
      box(x-1,9,29,x-1,11,29,Brass);
      box(x+1,9,29,x+1,11,29,Brass);
      box(x,11,29,x,11,29,Power);
    }
    for(int x:{6,26})for(int z:{15,23}){
      box(x,9,z,x,11,z,Rib);
      set(x,10,z,Power);
    }

    // One physical resonator per district, clockwise from due north.
    // An attuned district changes both the stone and the suspended art.
    constexpr int posts[Areas][2]={
      {16,27},{21,25},{24,19},{21,13},{16,11},{11,13},{8,19},{11,25}
    };
    for(int i=0;i<Areas;i++){
      const int x=posts[i][0],z=posts[i][1];
      const bool lit=w.attuned(i);
      set(x,9,z,lit?Power:Dormant);
      set(x,8,z,lit?Brass:Rib);
      for(int k:{-1,1}){
        set(x+k,8,z,lit?Glass:Copper);
        set(x,8,z+k,lit?Glass:Copper);
      }
    }
    set(16,9,14,w.finale?Glass:w.harmonies()==Areas?Power:Dormant);
    at(Conduct,16.5f,9,14.5f,0);
    art(Orrery,16.5f,12.1f,19.5f,3.2f);
    // A lift occupies the aperture at the southern edge of the organ deck.
    // Support for this single cell is provided by the platform, like a ladder.
    set(22,4,9,Power);
    set(22,8,9,Air);
    at(Lift,22.5f,5,9.5f,0);
  }

  void metropolis(){
    // The city blocks remain outside the ladder and gallery landing.
    for(int z:{8,13,19,26})for(int x:{6,24}){
      int h=5+int(random()%7);
      box(x,1,z,x+1,h,z+1,Dark);
      for(int y=2;y<h;y+=2)box(x,y,z,x+1,y,z+1,Glass);
      set(x,h,z,Power);
    }
    for(int z:{15,22})for(int x:{12,20}){
      box(x,1,z,x,6,z,Dark);
      for(int y:{2,5})set(x,y,z,Glass);
    }
    box(9,4,22,23,4,23,Rib);
    box(21,4,11,23,4,22,Rib);
    art(Spire,23.5f,6.4f,28.5f,1.9f);
  }

  void crossing(){
    // Canal with two shallow causeways and an elevated bypass.
    for(int z:{14,22})for(int x:{12,20}){
      box(x,1,z,x,8,z,Rock);
      for(int y:{2,5,8})set(x,y,z,Power);
    }
    for(int x:{7,14,21}){
      box(x,0,16,x+4,0,20,Air);
      box(x,1,16,x+4,1,16,Brass);
      box(x,1,20,x+4,1,20,Brass);
      box(x+1,0,17,x+3,0,19,Glass);
    }
    box(21,4,10,23,4,24,Rib);
    art(Bridge,22.5f,5,18,5,1);
  }

  void topology(){
    // Clipped quadrants and a second open ring in the upper floor.
    for(int z:{14,22})for(int x:{12,20}){
      box(x,1,z,x,6,z,Moss);
      box(x,6,z-1,x,6,z+1,Moss);
      set(x,2,z,Brass);
    }
    for(int i=0;i<=3;++i)for(int s:{-1,1})
      set(16+s*(4-i),1,26+i,Rib);
    box(21,4,10,23,4,26,Brass);
    box(9,4,25,23,4,26,Brass);
    art(Rosette,22.5f,6.8f,26.5f,1.6f);
  }

  void loom(){
    for(int z=14;z<=24;z+=2){
      for(int x:{12,20}){
        box(x,1,z,x,9,z,Dark);
        set(x,3,z,z%4?Power:Dormant);
        set(x,7,z,z%4?Dormant:Power);
      }
      box(12,9,z,20,9,z,z%4?Copper:Rib);
    }
    box(11,4,24,20,4,25,Brass);
    art(Waves,7.f,5.2f,24.5f,1.65f);
  }

  void garden(){
    for(int x:{7,13,19,25})for(int z:{14,23,28}){
      int h=2+int(random()%3);
      box(x,1,z,x,h,z,Moss);
      set(x,h,z,Dormant);
      if(z==28)box(x-1,h-1,z,x+1,h-1,z,Moss);
    }
    for(int z:{16,18,20})box(12,0,z,20,0,z,Moss);
    art(Harp,23,2.7f,18.5f,1.55f);
    art(Lotus,22.f,4.7f,26.5f,1.6f);
  }

  void convergence(){
    for(int z:{8,14,22,28})arcade(4,9,z);
    for(int x:{7,25})box(x,9,5,x,9,28,Power);
    box(9,4,25,23,4,27,Glass);
    box(21,4,9,23,4,25,Rib);
    art(Crown,9.5f,7.4f,26.5f,1.7f);
    art(Torus,7.5f,5,17,1.75f);
    art(Torus,25.5f,5,17,1.75f,1);
  }

  void shaft(int x,int z,int id=0){
    box(x-1,1,z,x-1,7,z,Power);
    carve(x,1,z,x,7,z);
    set(x,0,z,Power);
    at(Ladder,x+.5f,1,z+.5f,id);
  }

  void upperRoute(){
    box(9,4,9,11,4,25,Rib);
    box(21,4,9,23,4,13,Rib);
    int sx=22,sz=12;
    int bridgeZ=w.area==2?22:w.area==3?25:10;
    if(bridgeZ==10)box(9,4,9,23,4,11,Brass);
    if(w.area==3)box(9,4,24,23,4,26,Brass);
    box(10,4,bridgeZ,22,4,bridgeZ,Path);
    art(Bridge,16.5f,5,bridgeZ+.5f,5);
    switch(w.area){
      case 2:shaft(10,14);break; // rear skyway
      case 3:shaft(22,23);sx=10;break; // suspended canal crossing
      case 4:shaft(22,10);sx=16;sz=25;break; // choose either side of the ring
      case 5:shaft(16,25);sx=12;sz=10;break; // dog-leg over the loom
      case 6:
        box(9,4,25,22,4,26,Moss);
        shaft(10,24);shaft(21,26,1);break;
      case 7:shaft(10,24);shaft(22,17,1);sx=10;sz=10;break;
      default:shaft(10,24);break;
    }
    set(sx,5,sz,w.restored[w.area]?Power:Dormant);
    at(Switch,sx+.5f,5,sz+.5f,0);
    at(Archive,16.5f,5,bridgeZ+.5f,0);
    if(w.area==0)at(Archive,16.5f,1,24.5f,1);
    else at(Archive,random()&1?3.5f:29.5f,1,random()&1?10.5f:24.5f,1);
  }

  void build(){
    if(w.area==1){undercroft();return;}
    constexpr Object hero[]={Torus,Crown,Tower,Ziggurat,Ribbon,Loom,Waves,Bloom};
    art(hero[w.area],16.5f,4.9f,18.5f,2.4f);
    shell();
    switch(w.area){
      case 0:hall();break;
      case 2:metropolis();break;
      case 3:crossing();break;
      case 4:topology();break;
      case 5:loom();break;
      case 6:garden();break;
      case 7:convergence();break;
    }
    // Stepped plinth. The light field is decorative, the stone has mass.
    constexpr Material bases[]={Rock,Rock,Dark,Brass,Moss,Rib,Moss,Glass};
    box(14,1,16,18,1,20,bases[w.area]);
    if(w.area==4||w.area==6)
      for(int x:{14,18})for(int z:{16,20})set(x,1,z,Air);
    if(w.area==3||w.area==7)box(15,1,17,17,1,19,Copper);
    box(15,1,18,17,1,18,w.restored[w.area]?Power:Brass);
    upperRoute();
    if(w.restored[w.area])box(16,0,3,16,0,12,Power);
    if(w.area==0&&w.attuned(0))orrery();
  }
};

const Trigger* nearest(const World& w) {
  const Trigger* result=nullptr;
  float best=100;
  for(int i=0;i<w.triggerCount;i++){
    const auto& t=w.triggers[i];
    if(t.kind==Archive||(t.kind==Conduct&&w.finale))continue;
    if(t.kind==Switch&&(w.city?(w.wing?w.shipActive():w.cityPower):bool(w.restored[w.area]&(1u<<t.id))))continue;
    const bool vertical=t.kind==Ladder||t.kind==Lift;
    if(vertical){
      if(w.feet<t.pos.y||w.feet>t.pos.y+4)continue;
    }else if(std::abs(w.feet-t.pos.y)>.01f)continue;
    float d=d2(w.x,w.z,t.pos);
    const float reach=vertical?1.1f:t.kind==Switch||t.kind==Conduct?1.65f:1.25f;
    if(d<best&&d<reach*reach){
      const int x=int((w.x+t.pos.x)*.5f),z=int((w.z+t.pos.z)*.5f);
      if((x!=int(t.pos.x)||z!=int(t.pos.z))&&w.cell(x,int(w.feet),z))continue;
      best=d;
      result=&t;
    }
  }
  return result;
}

void survey(World& w){
  // Reveal the near floor and blocking walls. An unseen corridor behind a
  // wall stays hidden even if the other side lies inside the search radius.
  if(w.climbing||w.wing==4)return;
  int cx=int(w.x),cz=int(w.z),level=int(w.feet);
  auto* bits=w.seen[(level-1)/4];
  for(int j=-4;j<=4;j++)for(int i=-4;i<=4;i++){
    int x=cx+i,z=cz+j;
    if(unsigned(x)>=32||unsigned(z)>=unsigned(w.extent(2))||i*i+j*j>16)continue;
    int bit=z*32+x;
    if(bits[bit/8]&(1u<<(bit%8)))continue;
    int n=std::max(std::abs(i),std::abs(j));
    bool visible=true;
    for(int k=1;k<n;k++){
      int xx=(cx*n+i*k+n/2)/n,zz=(cz*n+j*k+n/2)/n;
      if(w.cell(xx,level+1,zz)){visible=false;break;}
    }
    if(visible)bits[bit/8]|=uint8_t(1u<<(bit%8));
  }
}

void returnSafe(World& w){
  w.x=w.safe.x;w.feet=w.safe.y;w.z=w.safe.z;
  w.yaw=w.safeYaw;w.pitch=w.safePitch;
  w.speed=0;w.climbing=false;
  survey(w);
}

void arrive(World& w,int area,int from){
  w.city=false;w.wing=0;
  w.area=uint8_t(area);
  w.visited|=uint8_t(1u<<area);
  std::memset(w.seen,0,sizeof(w.seen));
  w.rebuild();
  w.feet=1;w.speed=0;w.climbing=false;
  if(area==1){w.x=4.5f;w.z=4.5f;w.yaw=pi*.5f;w.pitch=0;}
  else {w.x=16.5f;w.z=12.5f;w.yaw=0;w.pitch=.30f;}
  if(from>=0){
    for(int i=0;i<w.triggerCount;i++){
      const auto& t=w.triggers[i];
      if(t.kind!=Exit||t.id!=from)continue;
      w.x=t.pos.x;w.z=t.pos.z;w.pitch=0;
      w.yaw=area==1?(t.pos.x<8?-pi : pi*.5f):0;
    }
  }
  survey(w);
  w.checkpoint();
  notify(w,names[area]);
}

void interact(World& w,const Trigger& t){
  switch(t.kind){
    case Ladder:
    case Lift:
      if(w.city&&!w.wing&&t.id==3&&!w.cityPower){notify(w,"Start the buried pumps");return;}
      if(w.climbing){
        w.climbTo=w.climbTo==t.pos.y?t.pos.y+4:t.pos.y;
        break;
      }
      // The body must fit along the approach to the shaft center.
      for(int i=1;i<=4;++i){
        float x=w.x+(t.pos.x-w.x)*(.25f*i),z=w.z+(t.pos.z-w.z)*(.25f*i);
        if(!w.stand(x,w.feet,z)){notify(w,"Move closer");return;}
      }
      w.x=t.pos.x;w.z=t.pos.z;w.speed=0;
      w.climbTo=w.feet==t.pos.y?t.pos.y+4:t.pos.y;
      w.climbing=true;
      break;
    case Hatch:{
      if(w.wing>=5){w.cycleLock();break;}
      const int id=t.id;
      if(id==2 && !(w.systems&(w.wing%2?1:2))){
        notify(w,w.wing%2?"Restore irrigation":"Release containment");
        break;
      }
      w.berth(id==2?w.wing^2:(w.wing+(id?1:3))%4,id==2?2:1-id);
      break;
    }
    case Switch:
      if(w.wing>=FieldBase){
        w.driveOnline=true;w.rebuild();w.checkpoint();
        notify(w,field(w.wing).result);break;
      }
      if(w.wing==5){
        w.driveOnline=true;
        w.rebuild();w.checkpoint();
        notify(w,"Drive awake / bridge seals open");
        break;
      }
      if(w.wing){
        w.systems|=uint8_t(1u<<(w.wing-1));
        w.rebuild();w.checkpoint();
        notify(w,w.wing==1?"Orchard shutters lifted":w.wing==2?"Pressure equal / service door open":"Test lit / bridge extended");
        break;
      }
      if(w.city){
        w.cityPower=true;w.rebuild();w.checkpoint();
        notify(w,"Pumps running / roof lift online");
        break;
      }
      w.restored[w.area]|=uint8_t(1u<<t.id);
      w.rebuild();
      w.checkpoint();
      if(!w.area&&w.attuned(0))notify(w,"Orrery lift online");
      else if(w.area!=1)notify(w,"Return gate open");
      else if(w.restored[1]==7)notify(w,"Undercroft restored");
      else notify(w,"Relay active");
      break;
    case Conduct:
      if(w.harmonies()!=Areas){
        notify(w,"Attune all 8 districts");
        return;
      }
      w.finale=true;
      w.rebuild();
      w.checkpoint();
      notify(w,"Orrery aligned");
      break;
    case Exit:
      if(w.city){w.cityTrip();break;}
      arrive(w,t.id,w.area);
      break;
    default:break;
  }
}

uint32_t checksum(const uint8_t* bytes){
  uint32_t crc=~0u;
  for(int i=0;i<SaveSize-4;i++){
    crc^=bytes[i];
    for(int b=0;b<8;b++)crc=(crc>>1)^((crc&1u)?0xedb88320u:0u);
  }
  return ~crc;
}
// The board, WebAssembly, and supported desktop builds are little-endian.
template<class T> T read(const uint8_t* p){T v;std::memcpy(&v,p,sizeof(v));return v;}
template<class T> void write(uint8_t* p,T v){std::memcpy(p,&v,sizeof(v));}

} // namespace

const char* areaName(int area){return unsigned(area)<Areas?names[area]:"Unknown";}

bool World::attuned(int district)const{
  return unsigned(district)<Areas&&discovered[district]==3&&
         restored[district]==(district==1?7:1);
}

int World::harmonies()const{
  int total=0;
  for(int i=0;i<Areas;i++)total+=attuned(i);
  return total;
}

void World::rebuild(){
  featureCount=triggerCount=0;
  if(city){
    std::memset(cells,0,sizeof(cells));
    Ship b{*this,shipActive()};
    if(wing==1)grow(b);
    else if(wing==2)annex(b);
    else if(wing==3)well(b);
    else if(wing==5)derelict(b);
    else if(wing==6)outerHull(b);
    else if(wing==7)monsoon(b);
    else if(wing==8)mangrove(b);
    else if(wing==9)heliograph(b);
    else if(wing==4){} // continuous survey has no packed blocks
    else{
      buildTideworks(*this);
      // Original north ticket hall. Board from either side of the sign.
      b.at(Hatch,15,5,52,1);
      b.at(Hatch,20,5,52,0);
      b.at(Hatch,11,5,52,2);
    }
  }else Builder{*this,seed^(0x9e3779b9u*(uint32_t(area)+1))}.build();
  ++geometry;
}

void World::init(uint32_t newSeed){
  city=cityPower=false;cityNotes=wing=systems=0;
  tick=0;contacts=0;visited=0;seed=newSeed;finale=false;
  std::memset(restored,0,sizeof(restored));
  std::memset(discovered,0,sizeof(discovered));
  jump(0);
  messageTicks=0;
}

void World::jump(int destination){
  if(unsigned(destination)<Areas)arrive(*this,destination,-1);
}

void World::checkpoint(){
  if(climbing||!stand(x,feet,z))return;
  safe={x,feet,z};
  safeYaw=yaw;safePitch=pitch;
  if(!city)++revision;
}

bool World::cityTrip(){
  if(climbing)return false;
  auto& e=expedition;
  if(!city){
    e.position={x,feet,z};e.safe=safe;
    e.yaw=yaw;e.pitch=pitch;e.safeYaw=safeYaw;e.safePitch=safePitch;
    for(int i=0;i<3;++i)std::memcpy(e.seen[i],seen[i],128);
    city=true;rebuild();
    x=15.5f;feet=5;z=4.5f;yaw=0;pitch=.13f;
    std::memset(seen,0,sizeof seen);
    checkpoint();survey(*this);
  }else{
    city=false;wing=0;rebuild();
    x=e.position.x;feet=e.position.y;z=e.position.z;safe=e.safe;
    yaw=e.yaw;pitch=e.pitch;safeYaw=e.safeYaw;safePitch=e.safePitch;
    std::memset(seen,0,sizeof seen);
    for(int i=0;i<3;++i)std::memcpy(seen[i],e.seen[i],128);
  }
  speed=0;messageTicks=0;
  return true;
}

namespace {
const char* const decks[]={"TIDEWORKS","GROW LADDER","GREENGLASS","INSTRUMENT WELLS","BLACKWATER DEEP","LAST WATCH","HULL WALK"};
}
bool World::visitField(int sector){
  if(unsigned(sector-FieldBase)>=FieldCount||climbing||wing==sector||(!city&&!cityTrip()))return false;
  wing=uint8_t(sector);driveOnline=false;rebuild();
  const auto& site=field(wing);
  x=site.start.x;feet=site.start.y;z=site.start.z;pitch=site.pitch;yaw=speed=0;
  std::memset(seen,0,sizeof seen);
  checkpoint();survey(*this);notify(*this,deck());
  return true;
}
bool World::lastWatch(){
  if(climbing||wing==5||wing==6||(!city&&!cityTrip()))return false;
  wing=5;driveOnline=false;rebuild();
  // Stand outside the return pad so the first tap can open the menu.
  x=15.5f;feet=5;z=4.f;yaw=pitch=speed=0;
  std::memset(seen,0,sizeof seen);
  checkpoint();survey(*this);
  notify(*this,deck());
  return true;
}
void World::cycleLock(){
  if(climbing||wing<5||nearby()!=Hatch)return;
  const bool out=wing==5;
  wing=out?6:5;rebuild();
  x=out?26.5f:29.5f;z=out?18.5f:51.f;feet=9;
  yaw=out?0:pi;pitch=out?.12f:0;speed=0;
  std::memset(seen,0,sizeof seen);
  checkpoint();survey(*this);
  notify(*this,out?"EVA / MAG BOOTS ON":"Airlock pressurised");
}
bool World::blackwater(){
  if(climbing||wing==4||(!city&&!cityTrip()))return false;
  wing=4;rebuild();
  grotto::start(*this,2.5f);
  notify(*this,deck());
  return true;
}
const char* World::deck()const{return wing>=FieldBase?field(wing).name:decks[wing];}
int World::hatch()const{
  const auto* t=nearest(*this);
  return t&&t->kind==Hatch?t->id:-1;
}
const char* World::destination()const{
  const int h=hatch();
  if(h==3&&wing>=5)return wing==5?"SPACEWALK":"REPRESSURISE";
  if(h<0)return "";
  if(h==2 && !(systems&(wing%2?1:2)))return wing%2?"ORCHARD SEALED":"PRESSURE LOCK";
  return decks[h==2?wing^2:(wing+(h?1:3))%4];
}
bool World::berth(int sector,int door){
  if(!city||climbing||unsigned(sector)>3||unsigned(door)>2)return false;
  if(door==2&&!(systems&(sector%2?1:2)))return false;
  const auto from=wing;
  wing=uint8_t(sector);rebuild();
  for(int i=0;i<triggerCount;++i){
    const auto& t=triggers[i];
    if(t.kind!=Hatch||t.id!=door||!stand(t.pos.x,t.pos.y,t.pos.z))continue;
    x=t.pos.x;feet=t.pos.y;z=t.pos.z;speed=0;
    yaw=!wing?pi:door==2?(wing==2?pi*.5f:pi):door?pi:0;
    pitch=feet>10?-.15f:.12f;
    std::memset(seen,0,sizeof seen);
    checkpoint();survey(*this);notify(*this,deck());messageTicks=160;
    return true;
  }
  wing=from;rebuild();return false;
}

bool World::lockedLift()const{
  const auto* t=nearest(*this);
  return city&&!wing&&!cityPower&&t&&t->kind==Lift&&t->id==3;
}

Use World::nearby()const{
  if(wing==4)return z<2||z>grotto::Length-3?Exit:None;
  const Trigger* t=nearest(*this);
  return t?t->kind:None;
}

bool World::stand(float px,float py,float pz,bool support)const{
  if(wing==4)return grotto::inside(px,pz)&&std::abs(py-grotto::section(pz).y)<.01f;
  if(!std::isfinite(px)||!std::isfinite(py)||!std::isfinite(pz)||
     px<radius||pz<radius||px>=32-radius||pz>=extent(2)-radius||py<1||py+body>=extent(1))return false;
  // The exterior perimeter wall also tops out at nine. It cannot be reached
  // from the roof walk and must not become a loadable island.
  if(!city&&support&&py==9&&(area!=0||!attuned(0)||px<6||px>=27||pz<8||pz>=30))return false;
  for(int i:{-1,1})for(int j:{-1,1}){
    int cx=int(px+i*radius),cz=int(pz+j*radius);
    for(int y=int(py+.001f);y<=int(py+body-.001f);y++)if(cell(cx,y,cz))return false;
    if(support&&!cell(cx,int(py-.01f),cz)){
      bool ladder=false;
      for(int k=0;k<triggerCount;k++){
        const Trigger& t=triggers[k];
        if((t.kind==Ladder||t.kind==Lift)&&py==t.pos.y+4&&
           int(t.pos.x)==cx&&int(t.pos.z)==cz){ladder=true;break;}
      }
      if(!ladder)return false;
    }
  }
  return true;
}

void World::step(Input input){
  ++tick;
  if(messageTicks)--messageTicks;
  if(input.recover){returnSafe(*this);notify(*this,"Checkpoint");return;}
  if(input.action){
    if(wing==4&&nearby()==Exit){cityTrip();return;}
    const Trigger* t=nearest(*this);
    if(t){interact(*this,*t);return;}
  }
  yaw+=sane(input.turn)*1.65f*dt;
  if(yaw>pi)yaw-=2*pi;
  if(yaw<-pi)yaw+=2*pi;
  pitch=std::max(-.75f,std::min(.75f,pitch+sane(input.look)*.7f*dt));
  if(climbing){
    float next=approach(feet,climbTo,1.6f*dt);
    if(!stand(x,next,z,false)){
      returnSafe(*this);notify(*this,"Blocked ladder");return;
    }
    feet=next;
    if(feet==climbTo){
      climbing=false;
      if(city){yaw=x<16?pi*.5f:-pi*.5f;pitch=feet==13?-.08f:.04f;}
      else if(feet==9){yaw=-.54f;pitch=.13f;}
      checkpoint();survey(*this);
    }
    return;
  }

  const int oldX=int(x),oldZ=int(z);
  // Match 006's two half-steps, acceleration and heading convention.
  float drive=sane(input.drive),side=sane(input.strafe);
  const float mag2=drive*drive+side*side;
  if(mag2>1){const float gain=1/std::sqrt(mag2);drive*=gain;side*=gain;}
  speed=approach(speed,drive*(wing==4?3.25f:2.1f),7.f*dt);
  float s=std::sin(yaw),c=std::cos(yaw);
  float dx=(s*speed+c*side*2.1f)*dt*.5f,dz=(c*speed-s*side*2.1f)*dt*.5f;
  if(wing==4){
    if(dx||dz)grotto::walk(*this,2*dx,2*dz);
    if(int(z/60)!=oldZ/60){
      checkpoint();notify(*this,grotto::reach(z));
    }
    return;
  }
  bool hit=false;
  if(dx!=0||dz!=0){
    for(int i=0;i<2;i++){
      if(stand(x+dx,feet,z))x+=dx;else if(dx!=0)hit=true;
      if(stand(x,feet,z+dz))z+=dz;else if(dz!=0)hit=true;
    }
    if(hit){speed=0;if(contacts!=65535)++contacts;}
  }
  if(int(x)!=oldX||int(z)!=oldZ)survey(*this);
  for(int i=0;i<triggerCount;i++){
    const auto& t=triggers[i];
    if(t.kind!=Archive||((city?cityNotes:discovered[area])&(1u<<t.id))||feet!=t.pos.y)continue;
    if(d2(x,z,t.pos)<1.2f*1.2f){
      if(city){
        cityNotes|=uint8_t(1u<<t.id);
        notify(*this,cityNotes==7?"Tideworks / all logs found":"Freight log found / journal");
        continue;
      }
      discovered[area]|=uint8_t(1u<<t.id);
      rebuild();++revision;
      notify(*this,!area&&attuned(0)?"Orrery lift online":
             discovered[area]==3?"Archives complete":"Archive found");
    }
  }
}

void World::save(uint8_t out[SaveSize])const{
  std::memset(out,0,SaveSize);
  std::memcpy(out,"RAT7",4);
  out[4]=1;out[5]=area;out[6]=visited;
  write(out+8,seed);
  std::memcpy(out+12,restored,Areas);std::memcpy(out+20,discovered,Areas);
  const Vec saved=city?expedition.safe:safe;
  write(out+28,saved.x);write(out+32,saved.y);write(out+36,saved.z);
  write(out+40,city?expedition.safeYaw:safeYaw);write(out+44,city?expedition.safePitch:safePitch);
  out[48]=uint8_t(finale);
  write(out+SaveSize-4,checksum(out));
}

bool World::load(const uint8_t in[SaveSize]){
  if(std::memcmp(in,"RAT7",4)||in[4]!=1||in[5]>=Areas||!(in[6]&(1u<<in[5]))||
     in[7]||checksum(in)!=read<uint32_t>(in+SaveSize-4))return false;
  if(in[48]>1)return false;
  for(int i=49;i<SaveSize-4;i++)if(in[i])return false;
  for(int i=0;i<Areas;i++){
    if(in[12+i]>(i==1?7:1)||in[20+i]>3)return false;
    if(!(in[6]&(1u<<i))&&(in[12+i]||in[20+i]))return false;
  }
  Vec pose{read<float>(in+28),read<float>(in+32),read<float>(in+36)};
  float angle=read<float>(in+40),tilt=read<float>(in+44);
  if((pose.y!=1&&pose.y!=5&&pose.y!=9)||!(std::abs(angle)<=pi)||!(std::abs(tilt)<=.75f))return false;
  // Verify the collision volume before replacing the active session. Keep
  // just the recipe in reserve, never a second 6 KiB map on the stack.
  auto oldArea=area;auto oldSeed=seed;bool oldFinale=finale,oldCity=city;
  city=false;
  uint8_t oldFlags[2*Areas];
  std::memcpy(oldFlags,restored,Areas);std::memcpy(oldFlags+Areas,discovered,Areas);
  area=in[5];seed=read<uint32_t>(in+8);
  std::memcpy(restored,in+12,Areas);std::memcpy(discovered,in+20,Areas);
  finale=in[48]!=0;
  rebuild();
  if((pose.y==9&&(area!=0||!attuned(0)))||(finale&&harmonies()!=Areas)||
     !stand(pose.x,pose.y,pose.z)){
    area=oldArea;seed=oldSeed;finale=oldFinale;city=oldCity;
    std::memcpy(restored,oldFlags,Areas);std::memcpy(discovered,oldFlags+Areas,Areas);
    rebuild();return false;
  }
  wing=systems=cityNotes=0;cityPower=false;
  visited=in[6];safe=pose;safeYaw=angle;safePitch=tilt;
  std::memset(seen,0,sizeof(seen));tick=0;contacts=0;messageTicks=0;
  returnSafe(*this);
  ++revision;
  return true;
}
} // namespace atlas
