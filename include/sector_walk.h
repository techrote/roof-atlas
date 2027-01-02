#pragma once
// Private sector build only. The importer generates sector_data.h beside
// the local map. There are no sector coordinates in the shared firmware.
#include "sector_data.h"
#if __has_include("sector_sprites.h")
#include "sector_sprites.h"
#define ATLAS_SECTOR_PROPS 1
#endif
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace atlas::sector {
struct State {
  // Map-space XY. The renderer adds the 41-unit eye offset to smoothed z.
  float x=SpawnX,y=SpawnY,z=SpawnZ,yaw=SpawnYaw,pitch=0;
  float ceils[SectorCount]{},floors[SectorCount]{};
  int sector=SpawnSector;
  int secrets=0;
  uint8_t keysMask=0;
  bool complete=false;
#if defined(ATLAS_SECTOR_PROPS)
  static_assert(MapNumber==SpriteMap,"Generate art for the selected map");
  uint8_t taken[(PropCount+7)/8]{};
  int items=0;
  bool absent(int i)const{
    const Prop& obj=props[i];
    if(obj.flags&1)return keysMask&(obj.type==13?1:2);
    return taken[i>>3]&(1u<<(i&7));
  }
  void collectItems(){
    // Use the current sector for pickups. A closed door or the paper-thin
    // wall next to a crate must never award it from the adjacent corridor.
    for(int i=0;i<PropCount;++i){
      const auto& item=props[i];
      if(item.sector!=sector||!(item.flags&2)||(item.flags&1)||absent(i))continue;
      if(std::abs(x-item.x)<26&&std::abs(y-item.y)<26&&z-floors[sector]<48){
        taken[i>>3]|=uint8_t(1u<<(i&7));++items;
      }
    }
  }
#endif

  void reset(){
    x=SpawnX;y=SpawnY;z=SpawnZ;yaw=SpawnYaw;pitch=0;
    sector=SpawnSector;complete=false;secrets=0;keysMask=0;
#if defined(ATLAS_SECTOR_PROPS)
    items=0;std::fill_n(taken,sizeof taken,uint8_t(0));
#endif
    feetZ=z;vx=vy=vz=freeze=0;
    std::fill_n(used,sizeof used,uint8_t(0));
    for(int i=0;i<SectorCount;++i){
      ceils[i]=sectors[i].ceil;floors[i]=sectors[i].floor;
      door[i]=Shut;seen[i]=false;lift[i]=Idle;wait[i]=0;
    }
    refresh();
  }
  bool switched(int i)const{
    return unsigned(i)<LineCount&&(used[i>>3]&(1u<<(i&7)));
  }
  bool picked(int i)const{
#if defined(ATLAS_HAS_KEY_DATA)
    return unsigned(i)<KeyCount&&(keysMask&(keys[i].type==13?1:2));
#else
    (void)i;return false;
#endif
  }
  // A locked grille is still a target. The HUD can show the missing card.
  int locked(int i)const{
    if(unsigned(i)>=LineCount)return 0;
    const int key=lines[i].special==135?1:lines[i].special==32?2:0;
    return keysMask&key?0:key;
  }
  // Hand use traces a short horizontal sightline. A closed nearer wall
  // masks a farther control. Walk-over triggers never become use prompts.
  int target()const{
    const float dx=std::cos(yaw),dy=std::sin(yaw);
    int hit=-1;
    float dist=72;
    const bool scan=!local()||count<0;
    for(int j=0;j<(scan?LineCount:count);++j){
      const int i=scan?j:nearby[j];
      const auto& l=lines[i];
      if(outside(l,x,y,72))continue;
      const float t=intersect(l,dx,dy);
      if(t>=dist)continue;
      const int k=l.special;
      if(k&&k!=2&&k!=97&&k!=109&&(!switched(i)||k==62||k==114||k==117)){
        hit=i;dist=t;
      }else if(l.back<0||std::min(ceils[l.front],ceils[l.back])<=floors[sector]){
        hit=-1;dist=t;
      }
    }
    return hit;
  }
  bool use(){
    const int i=target();
    if(i<0||locked(i))return false;
    activate(i);return true;
  }
  void step(float dt,float forward,float right,float turn,float look,bool run=false){
    if(!(dt>0))return;
    // Map angles grow counterclockwise from east, screen input turns right.
    yaw-=turn*1.65f*dt;
    constexpr float pi=3.14159265f;
    if(yaw>pi||yaw<-pi)yaw=std::remainder(yaw,2*pi);
    pitch=std::clamp(pitch+look*.7f*dt,-.75f,.75f);
    for(int i=0;i<SectorCount;++i){
      if(door[i]==Closing){
        // Re-open a timed door if it would clip the player.
        if(nearDoor(i))door[i]=Raising;
        else{
          ceils[i]=std::max(floors[i],ceils[i]-280*dt);
          if(ceils[i]==floors[i])door[i]=Shut;
        }
      }else if(door[i]==Waiting){
        wait[i]-=dt;
        if(wait[i]<=0)door[i]=Closing;
      }else if(door[i]!=Shut){
        ceils[i]=std::min(float(sectors[i].target),ceils[i]+(door[i]==Opening?90:280)*dt);
        if(ceils[i]==sectors[i].target){
          if(door[i]==Raising){door[i]=Waiting;wait[i]=150.f/35;}
          else door[i]=Shut;
        }
      }
      if(lift[i]==Idle)continue;
      if(wait[i]>0){wait[i]-=dt;continue;}
      const float goal=lift[i]==Return?sectors[i].floor:sectors[i].floorTarget;
      const float delta=goal-floors[i];
      if(std::abs(delta)>120*dt)floors[i]+=delta>0?120*dt:-120*dt;
      else{
        floors[i]=goal;
        if(lift[i]==Call){lift[i]=Return;wait[i]=4;}
        else lift[i]=Idle;
      }
    }
    if(freeze>0){freeze-=dt;return;}
#if defined(ATLAS_HAS_KEY_DATA)
    if(MapNumber==2){
      // A run off a ledge must retain horizontal momentum. Integrate in
      // short sweeps even on a slow panel. Walking on a deck remains direct.
      const float s=std::sin(yaw),c=std::cos(yaw);
      const float speed=(run?560.f:160.f)/std::max(1.f,std::sqrt(forward*forward+right*right));
      const float dx=(c*forward+s*right)*speed,dy=(s*forward-c*right)*speed;
      const int n=std::max(1,int(std::ceil(dt*200)));
      const float h=dt/n,accel=run?1-std::exp(-16*h):1,air=1-std::exp(-2*h);
      for(int i=0;i<n;++i){
        const float blend=feetZ<=floors[sector]+.001f?accel:air;
        vx+=(dx-vx)*blend;vy+=(dy-vy)*blend;
        if((vx&&move(vx*h,0))||(vy&&move(0,vy*h)))break;
        vz-=1225*h;feetZ+=vz*h;
        if(feetZ<=floors[sector]){feetZ=floors[sector];vz=0;}
      }
#if defined(ATLAS_SECTOR_PROPS)
      collectItems();
#endif
      z=std::min(ceils[sector]-49,z+(feetZ-z)*(1-std::exp(-16*dt)));
      return;
    }
#else
    (void)run;
#endif
    if(forward||right){
      const float s=std::sin(yaw),c=std::cos(yaw);
      // Split long frames into small axis sweeps, also at diagonal speed.
      const int n=std::max(1,int(std::ceil(dt*160/3)));
      const float norm=std::max(1.f,std::sqrt(forward*forward+right*right));
      const float scale=dt*160/(n*norm);
      const float dx=(c*forward+s*right)*scale,dy=(s*forward-c*right)*scale;
      for(int i=0;i<n;++i){
        if((dx&&move(dx,0))||(dy&&move(0,dy)))break;
      }
    }
#if defined(ATLAS_SECTOR_PROPS)
    collectItems();
#endif
    z=std::min(ceils[sector]-49,z+(floors[sector]-z)*(1-std::exp(-16*dt)));
  }

private:
  enum Motion:uint8_t { Idle, Once, Call, Return };
  enum Door:uint8_t { Shut, Opening, Blaze, Raising, Waiting, Closing };
  float feetZ=SpawnZ,vx=0,vy=0,vz=0,freeze=0;
  Motion lift[SectorCount]{};
  float wait[SectorCount]{};
  Door door[SectorCount]{};
  bool seen[SectorCount]{};
  uint8_t used[(LineCount+7)/8]{};

  // Cache the static candidate indices, never the varying clearance.
  // 96 covers the 72-unit ray plus 16 units of travel and one substep.
  // A dense region falls back to the ordered full list, never a partial one.
  static constexpr int Capacity=64;
  int16_t nearby[Capacity]{};
  int count=-1;
  float anchorX=0,anchorY=0;
  bool local()const{return std::abs(x-anchorX)<=16&&std::abs(y-anchorY)<=16;}
  static bool outside(const Line& l,float x,float y,float r){
    return (x<l.x1-r&&x<l.x2-r)||(x>l.x1+r&&x>l.x2+r)||
           (y<l.y1-r&&y<l.y2-r)||(y>l.y1+r&&y>l.y2+r);
  }
  void refresh(){
    anchorX=x;anchorY=y;count=0;
    for(int i=0;i<LineCount;++i)if(!outside(lines[i],x,y,96)){
      if(count==Capacity){count=-1;return;}
      nearby[count++]=int16_t(i);
    }
  }
  static int index(int e){return e<0?~e:e;}
  // Even-odd containment handles islands and holes, including pillars.
  // Return 2 on a shared boundary so the first sector wins a tie.
  static int inside(int id,float px,float py){
    const auto& s=sectors[id];
    bool odd=false;
    for(int j=s.first;j<s.first+s.count;++j){
      const auto& l=lines[index(edges[j])];
      if((py<l.y1&&py<l.y2)||(py>l.y1&&py>l.y2))continue;
      const float cross=(l.x2-l.x1)*(py-l.y1)-(l.y2-l.y1)*(px-l.x1);
      if(!cross&&!outside(l,px,py,0))return 2;
      if((py<l.y1)!=(py<l.y2)&&(cross>0)==(l.y2>l.y1))odd=!odd;
    }
    return odd?1:0;
  }
  int locate(float px,float py)const{
    if(inside(sector,px,py)==1)return sector;
    for(int i=0;i<SectorCount;++i)if(inside(i,px,py))return i;
    return -1;
  }
  static float closest(const Line& l,float px,float py){
    const float a=px-l.x1,b=py-l.y1,u=l.x2-l.x1,v=l.y2-l.y1;
    const float d=u*u+v*v;
    const float t=d?std::clamp((a*u+b*v)/d,0.f,1.f):0;
    const float dx=a-t*u,dy=b-t*v;
    return dx*dx+dy*dy;
  }
  float intersect(const Line& l,float dx,float dy)const{
    const float u=l.x2-l.x1,v=l.y2-l.y1,a=l.x1-x,b=l.y1-y;
    const float det=dx*v-dy*u;
    if(!det)return 1e9f;
    const float t=(a*v-b*u)/det,k=(a*dy-b*dx)/det;
    return k>=0&&k<=1&&t>=0?t:1e9f;
  }
  bool blocks(const Line& l,float feet)const{
    if((l.flags&1)||l.back<0)return true;
    const float floor=std::max(floors[l.front],floors[l.back]);
    return floor>feet+24||std::min(ceils[l.front],ceils[l.back])<std::max(floor,feet)+56;
  }
  bool nearDoor(int id)const{
    if(sector==id)return true;
    const auto& s=sectors[id];
    for(int j=s.first;j<s.first+s.count;++j)
      if(closest(lines[index(edges[j])],x,y)<14*14)return true;
    return false;
  }
  void activate(int i){
    const auto& l=lines[i];
    used[i>>3]|=uint8_t(1u<<(i&7));
    if(l.special==11){complete=true;return;}
    if(l.special==1||l.special==31||l.special==32||l.special==117){
      if(l.back>=0)door[l.back]=l.special==117?Raising:Opening;
      return;
    }
    for(int k=0;k<SectorCount;++k)if(l.tag&&sectors[k].tag==l.tag){
      if(l.special==2||l.special==103)door[k]=Opening;
      if(l.special==109||l.special==135)door[k]=Blaze;
      if(l.special==114)door[k]=Raising;
      if((l.special==62||l.special==102)&&lift[k]==Idle)
        lift[k]=l.special==62?Call:Once;
    }
  }
  // True on a teleport. Discard the rest of this frame's sweep so the
  // destination never inherits motion along the old camera direction.
  bool move(float dx,float dy){
    if(!local())refresh();
    const float px=x+dx,py=y+dy;
    float feet=floors[sector];
#if defined(ATLAS_HAS_KEY_DATA)
    if(MapNumber==2)feet=std::max(feet,feetZ);
#endif
    for(int j=0;j<(count<0?LineCount:count);++j){
      const auto& l=lines[count<0?j:nearby[j]];
      if(outside(l,px,py,14)||!blocks(l,feet))continue;
      const float d=closest(l,px,py);
      if(d<14*14&&d<closest(l,x,y)-1e-6f)return false;
    }
    const int next=locate(px,py);
    if(next<0||floors[next]>feet+24||ceils[next]-floors[next]<56)return false;
    if(next!=sector){
      const auto& s=sectors[sector];
      for(int j=s.first;j<s.first+s.count;++j){
        const int i=index(edges[j]);
        const auto& l=lines[i];
        if(!l.special||intersect(l,dx,dy)>1)continue;
        if((l.special==2||l.special==109)&&!switched(i))activate(i);
#if defined(ATLAS_HAS_KEY_DATA)
        if(l.special==97&&l.front==sector&&l.back==next){
          for(int n=0;n<WarpCount;++n){
            const auto& w=warps[n];
            if(sectors[w.sector].tag!=l.tag)continue;
            sector=w.sector;x=w.x;y=w.y;z=feetZ=floors[sector];yaw=w.yaw;
            vx=vy=vz=pitch=0;freeze=.45f;
            refresh();return true;
          }
        }
#endif
      }
    }
    x=px;y=py;sector=next;
#if defined(ATLAS_HAS_KEY_DATA)
    for(int i=0;i<KeyCount;++i){
      const auto& k=keys[i];
      const float level=floors[k.sector]-floors[sector];
      if(!picked(i)&&std::abs(x-k.x)<32&&std::abs(y-k.y)<32&&level>=-8&&level<=56)
        keysMask|=uint8_t(k.type==13?1:2);
    }
#endif
    if(sectors[next].special==9&&!seen[next]){seen[next]=true;++secrets;}
    return false;
  }
};
}
